#include "diagnostics/cuda_d3d11_probe.hpp"
#include "diagnostics/process_inspection.hpp"
#include "diagnostics/window_discovery.hpp"
#include "graphics/d3d11on12_probe.hpp"
#include "graphics/d3d9on12_probe.hpp"

#include <cerrno>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace
{
    void PrintUsage()
    {
        std::wcout
            << L"GreenTechUP " << GREENTECHUP_VERSION << L"\n"
            << L"GreenTech RolePlay graphics diagnostics\n\n"
            << L"Usage:\n"
            << L"  GreenTechUP-Diagnostics.exe --list-windows          List visible windows and PIDs\n"
            << L"  GreenTechUP-Diagnostics.exe --inspect-pid <PID>     Inspect process and graphics modules\n"
            << L"  GreenTechUP-Diagnostics.exe --boost-pid <PID>       Temporary ABOVE_NORMAL priority\n"
            << L"  GreenTechUP-Diagnostics.exe --d3d11on12-probe       Test D3D11On12 device availability\n"
            << L"  GreenTechUP-Diagnostics.exe --cuda-probe            Test optional CUDA/D3D11 interop\n"
            << L"  GreenTechUP-Diagnostics.exe --version               Show version\n"
            << L"  GreenTechUP-Diagnostics.exe --help                  Show this help\n\n"
            << L"CUDA note: --cuda-probe is available only in builds configured with\n"
            << L"-DGREENTECHUP_ENABLE_CUDA=ON and a compatible CUDA Toolkit.\n"
            << L"Safety: this diagnostic build does not inject into, patch, or modify\n"
            << L"the GreenTech process or its game files.\n";
    }

    bool ParseProcessId(const wchar_t* text, DWORD& processId)
    {
        if (text == nullptr || *text == L'\0')
        {
            return false;
        }

        errno = 0;
        wchar_t* end = nullptr;
        const unsigned long value = std::wcstoul(text, &end, 10);

        if (errno == ERANGE || end == text || *end != L'\0' ||
            value == 0 || value > MAXDWORD)
        {
            return false;
        }

        processId = static_cast<DWORD>(value);
        return true;
    }
}

int wmain(int argc, wchar_t** argv)
{
    if (argc <= 1)
    {
        PrintUsage();
        return 0;
    }

    const std::wstring_view argument{ argv[1] };

    if (argument == L"--help" || argument == L"-h" || argument == L"/?")
    {
        PrintUsage();
        return 0;
    }

    if (argument == L"--version")
    {
        std::wcout << L"GreenTechUP " << GREENTECHUP_VERSION << L"\n";
        return 0;
    }

    if (argument == L"--list-windows")
    {
        return greentechup::ListVisibleWindows();
    }

    if (argument == L"--inspect-pid" || argument == L"--boost-pid")
    {
        if (argc < 3)
        {
            std::wcerr << L"A process ID is required.\n\n";
            PrintUsage();
            return 2;
        }

        DWORD processId = 0;
        if (!ParseProcessId(argv[2], processId))
        {
            std::wcerr << L"Invalid process ID: " << argv[2] << L"\n";
            return 2;
        }

        return argument == L"--inspect-pid"
            ? greentechup::InspectProcess(processId)
            : greentechup::TemporarilyBoostProcessPriority(processId);
    }

    if (argument == L"--d3d11on12-probe")
    {
        return greentechup::RunD3D11On12Probe();
    }

    if (argument == L"--d3d9on12-probe")
    {
        return greentechup::RunD3D9On12Probe();
    }

    if (argument == L"--cuda-probe")
    {
#if defined(GREENTECHUP_HAS_CUDA)
        return greentechup::RunCudaD3D11Probe();
#else
        std::wcerr
            << L"This build does not include CUDA support.\n"
            << L"Configure with -DGREENTECHUP_ENABLE_CUDA=ON and install the CUDA Toolkit.\n";
        return 4;
#endif
    }

    std::wcerr << L"Unknown argument: " << argv[1] << L"\n\n";
    PrintUsage();
    return 2;
}
