#include "diagnostics/window_discovery.hpp"
#include "graphics/d3d11on12_probe.hpp"

#include <iostream>
#include <string_view>

namespace
{
    void PrintUsage()
    {
        std::wcout
            << L"GreenTechUP " << GREENTECHUP_VERSION << L"\n"
            << L"Windows graphics capability diagnostics\n\n"
            << L"Usage:\n"
            << L"  GreenTechUP.exe                 Run the D3D11On12 capability probe\n"
            << L"  GreenTechUP.exe --list-windows  List visible windows and executable paths\n"
            << L"  GreenTechUP.exe --help          Show this help\n"
            << L"  GreenTechUP.exe --version       Show version\n\n"
            << L"Note: this diagnostic build does not attach to GreenTech or modify\n"
            << L"another process. Runtime integration is not enabled yet.\n";
    }
}

int wmain(int argc, wchar_t** argv)
{
    if (argc > 1)
    {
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

        std::wcerr << L"Unknown argument: " << argv[1] << L"\n\n";
        PrintUsage();
        return 2;
    }

    std::wcout
        << L"========================================\n"
        << L" GreenTechUP " << GREENTECHUP_VERSION << L"\n"
        << L" Graphics capability diagnostics\n"
        << L"========================================\n\n"
        << L"This build does not inject into or modify GreenTech.\n"
        << L"Checking available graphics adapters and D3D11On12 support...\n\n";

    return greentechup::RunD3D11On12Probe();
}
