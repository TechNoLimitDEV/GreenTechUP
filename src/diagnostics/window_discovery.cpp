#include "window_discovery.hpp"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <utility>

namespace
{
    struct EnumerationContext
    {
        std::size_t count = 0;
    };

    BOOL CALLBACK EnumerateVisibleWindow(HWND window, LPARAM parameter)
    {
        auto* context = reinterpret_cast<EnumerationContext*>(parameter);
        if (context == nullptr || !IsWindowVisible(window))
        {
            return TRUE;
        }

        const int titleLength = GetWindowTextLengthW(window);
        if (titleLength <= 0)
        {
            return TRUE;
        }

        std::wstring title(static_cast<std::size_t>(titleLength) + 1, L'\0');
        const int copiedLength = GetWindowTextW(
            window,
            title.data(),
            static_cast<int>(title.size()));

        if (copiedLength <= 0)
        {
            return TRUE;
        }
        title.resize(static_cast<std::size_t>(copiedLength));

        DWORD processId = 0;
        GetWindowThreadProcessId(window, &processId);

        std::wstring executablePath = L"<access denied>";
        HANDLE process = OpenProcess(
            PROCESS_QUERY_LIMITED_INFORMATION,
            FALSE,
            processId);

        if (process != nullptr)
        {
            std::wstring pathBuffer(32768, L'\0');
            DWORD pathLength = static_cast<DWORD>(pathBuffer.size());

            if (QueryFullProcessImageNameW(process, 0, pathBuffer.data(), &pathLength))
            {
                pathBuffer.resize(pathLength);
                executablePath = std::move(pathBuffer);
            }

            CloseHandle(process);
        }

        const auto handleValue = reinterpret_cast<std::uintptr_t>(window);
        std::wcout
            << L"Window: " << title << L"\n"
            << L"  HWND: 0x" << std::hex << handleValue << std::dec << L"\n"
            << L"  PID:  " << processId << L"\n"
            << L"  EXE:  " << executablePath << L"\n\n";

        ++context->count;
        return TRUE;
    }
}

namespace greentechup
{
    int ListVisibleWindows()
    {
        EnumerationContext context{};

        if (!EnumWindows(
                EnumerateVisibleWindow,
                reinterpret_cast<LPARAM>(&context)))
        {
            const DWORD error = GetLastError();
            std::wcerr << L"EnumWindows failed with Win32 error " << error << L".\n";
            return 1;
        }

        std::wcout << L"Visible titled windows found: " << context.count << L"\n";
        return 0;
    }
}
