#include "process_inspection.hpp"

#include <windows.h>
#include <tlhelp32.h>

#include <algorithm>
#include <cwctype>
#include <iostream>
#include <string>

namespace
{
    using IsWow64Process2Fn = BOOL(WINAPI*)(HANDLE, USHORT*, USHORT*);

    std::wstring MachineName(USHORT machine)
    {
        switch (machine)
        {
        case IMAGE_FILE_MACHINE_I386:
            return L"x86";
        case IMAGE_FILE_MACHINE_AMD64:
            return L"x64";
        case IMAGE_FILE_MACHINE_ARM64:
            return L"ARM64";
        case IMAGE_FILE_MACHINE_ARMNT:
            return L"ARM";
        case IMAGE_FILE_MACHINE_UNKNOWN:
            return L"native";
        default:
            return L"unknown";
        }
    }

    std::wstring GetProcessArchitecture(HANDLE process)
    {
        const HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
        const auto queryWow64 = kernel32
            ? reinterpret_cast<IsWow64Process2Fn>(GetProcAddress(kernel32, "IsWow64Process2"))
            : nullptr;

        if (queryWow64 != nullptr)
        {
            USHORT processMachine = IMAGE_FILE_MACHINE_UNKNOWN;
            USHORT nativeMachine = IMAGE_FILE_MACHINE_UNKNOWN;

            if (queryWow64(process, &processMachine, &nativeMachine))
            {
                return processMachine == IMAGE_FILE_MACHINE_UNKNOWN
                    ? MachineName(nativeMachine) + L" (native)"
                    : MachineName(processMachine) + L" (WOW)";
            }
        }

        BOOL isWow64 = FALSE;
        if (IsWow64Process(process, &isWow64))
        {
            if (isWow64)
            {
                return L"x86 (WOW64)";
            }

            SYSTEM_INFO systemInfo{};
            GetNativeSystemInfo(&systemInfo);

            if (systemInfo.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64)
            {
                return L"x64 (native)";
            }
            if (systemInfo.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_ARM64)
            {
                return L"ARM64 (native)";
            }
            return L"native (architecture not identified)";
        }

        return L"unknown (access denied)";
    }

    std::wstring GetProcessPath(HANDLE process)
    {
        std::wstring path(32768, L'\0');
        DWORD length = static_cast<DWORD>(path.size());

        if (!QueryFullProcessImageNameW(process, 0, path.data(), &length))
        {
            return L"<access denied>";
        }

        path.resize(length);
        return path;
    }

    std::wstring ToLower(std::wstring value)
    {
        std::transform(value.begin(), value.end(), value.begin(),
            [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); });
        return value;
    }

    bool IsGraphicsRelatedModule(const std::wstring& moduleName)
    {
        const std::wstring name = ToLower(moduleName);

        if (name == L"d3d9.dll" ||
            name == L"d3d11.dll" ||
            name == L"d3d12.dll" ||
            name == L"dxgi.dll" ||
            name == L"d3d11on12.dll" ||
            name == L"nvcuda.dll" ||
            name == L"sl.interposer.dll" ||
            name == L"sl.common.dll" ||
            name == L"sl.dlss_g.dll" ||
            name == L"nvngx_dlss.dll" ||
            name == L"nvngx_dlssg.dll" ||
            name == L"samp.dll" ||
            name == L"azmp.dll")
        {
            return true;
        }

        return name.rfind(L"d3dx9_", 0) == 0 ||
               name.rfind(L"cudart64_", 0) == 0 ||
               name.rfind(L"sl.", 0) == 0;
    }

    struct GraphicsModules
    {
        bool d3d9 = false;
        bool d3d11 = false;
        bool d3d12 = false;
        bool dxgi = false;
        bool d3d11On12 = false;
        bool cuda = false;
        bool streamline = false;
        bool dlss = false;
    };

    void RecordModule(GraphicsModules& state, const std::wstring& moduleName)
    {
        const std::wstring name = ToLower(moduleName);

        if (name == L"d3d9.dll") state.d3d9 = true;
        if (name == L"d3d11.dll") state.d3d11 = true;
        if (name == L"d3d12.dll") state.d3d12 = true;
        if (name == L"dxgi.dll") state.dxgi = true;
        if (name == L"d3d11on12.dll") state.d3d11On12 = true;
        if (name == L"nvcuda.dll" || name.rfind(L"cudart64_", 0) == 0) state.cuda = true;
        if (name.rfind(L"sl.", 0) == 0) state.streamline = true;
        if (name.rfind(L"nvngx_dlss", 0) == 0) state.dlss = true;
    }
}

namespace greentechup
{
    int InspectProcess(DWORD processId)
    {
        HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
        if (process == nullptr)
        {
            const DWORD error = GetLastError();
            std::wcerr << L"OpenProcess failed for PID " << processId
                       << L" (Win32 error " << error << L").\n";
            return 1;
        }

        const std::wstring path = GetProcessPath(process);
        const std::wstring architecture = GetProcessArchitecture(process);

        std::wcout
            << L"Process inspection (read-only)\n"
            << L"  PID:          " << processId << L"\n"
            << L"  Architecture: " << architecture << L"\n"
            << L"  Executable:   " << path << L"\n\n"
            << L"Graphics-related loaded modules:\n";

        CloseHandle(process);

        HANDLE snapshot = CreateToolhelp32Snapshot(
            TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32,
            processId);

        if (snapshot == INVALID_HANDLE_VALUE)
        {
            const DWORD error = GetLastError();
            std::wcerr
                << L"  Module enumeration unavailable (Win32 error "
                << error << L").\n"
                << L"  Try running GreenTechUP with the same privilege level as the game.\n";
            return 2;
        }

        GraphicsModules graphics{};
        MODULEENTRY32W module{};
        module.dwSize = sizeof(module);

        bool foundAny = false;
        if (Module32FirstW(snapshot, &module))
        {
            do
            {
                const std::wstring name = module.szModule;
                if (!IsGraphicsRelatedModule(name))
                {
                    continue;
                }

                foundAny = true;
                RecordModule(graphics, name);
                std::wcout << L"  " << name << L"\n";
            } while (Module32NextW(snapshot, &module));
        }

        CloseHandle(snapshot);

        if (!foundAny)
        {
            std::wcout << L"  No known graphics / multiplayer modules found.\n";
        }

        std::wcout
            << L"\nModule summary (presence only; not proof of the active renderer):\n"
            << L"  Direct3D 9:          " << (graphics.d3d9 ? L"yes" : L"no") << L"\n"
            << L"  Direct3D 11:         " << (graphics.d3d11 ? L"yes" : L"no") << L"\n"
            << L"  Direct3D 12:         " << (graphics.d3d12 ? L"yes" : L"no") << L"\n"
            << L"  DXGI:                " << (graphics.dxgi ? L"yes" : L"no") << L"\n"
            << L"  D3D11On12:           " << (graphics.d3d11On12 ? L"yes" : L"no") << L"\n"
            << L"  CUDA runtime/driver: " << (graphics.cuda ? L"yes" : L"no") << L"\n"
            << L"  NVIDIA Streamline:   " << (graphics.streamline ? L"yes" : L"no") << L"\n"
            << L"  NVIDIA DLSS:         " << (graphics.dlss ? L"yes" : L"no") << L"\n\n"
            << L"Important: a loaded DLL does not prove that the game renders through\n"
            << L"that API. Use this report together with a controlled graphics capture.\n";

        return 0;
    }

    int TemporarilyBoostProcessPriority(DWORD processId)
    {
        HANDLE process = OpenProcess(
            PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_SET_INFORMATION | SYNCHRONIZE,
            FALSE,
            processId);

        if (process == nullptr)
        {
            const DWORD error = GetLastError();
            std::wcerr << L"Cannot open PID " << processId
                       << L" for a temporary priority change (Win32 error "
                       << error << L").\n";
            return 1;
        }

        const DWORD originalPriority = GetPriorityClass(process);
        if (originalPriority == 0)
        {
            const DWORD error = GetLastError();
            std::wcerr << L"GetPriorityClass failed (Win32 error " << error << L").\n";
            CloseHandle(process);
            return 2;
        }

        if (originalPriority != ABOVE_NORMAL_PRIORITY_CLASS &&
            !SetPriorityClass(process, ABOVE_NORMAL_PRIORITY_CLASS))
        {
            const DWORD error = GetLastError();
            std::wcerr << L"SetPriorityClass failed (Win32 error " << error << L").\n";
            CloseHandle(process);
            return 3;
        }

        std::wcout
            << L"Temporary performance profile applied to PID " << processId << L".\n"
            << L"Priority: ABOVE_NORMAL (original value will be restored on Enter).\n"
            << L"This is a scheduling hint only; it does not change the renderer and\n"
            << L"does not guarantee higher FPS. Do not use HIGH or REALTIME priority.\n\n"
            << L"Press ENTER to restore the original process priority...\n";

        std::wstring ignored;
        std::getline(std::wcin, ignored);

        if (WaitForSingleObject(process, 0) == WAIT_OBJECT_0)
        {
            std::wcout << L"The game process has already exited; no restoration is needed.\n";
            CloseHandle(process);
            return 0;
        }

        if (originalPriority != ABOVE_NORMAL_PRIORITY_CLASS &&
            !SetPriorityClass(process, originalPriority))
        {
            const DWORD error = GetLastError();
            std::wcerr << L"Could not restore the original priority (Win32 error "
                       << error << L"). The game will return to normal priority when it exits.\n";
            CloseHandle(process);
            return 4;
        }

        std::wcout << L"Original process priority restored.\n";
        CloseHandle(process);
        return 0;
    }
}
