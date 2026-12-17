#include "graphics/d3d9on12_probe.hpp"
#include "graphics/d3d9on12_api.hpp"

#include <dxgi1_4.h>
#include <wrl/client.h>

#include <iostream>

using Microsoft::WRL::ComPtr;

namespace
{
    LRESULT CALLBACK ProbeWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
    {
        return DefWindowProcW(window, message, wParam, lParam);
    }

    HWND CreateProbeWindow(HINSTANCE instance)
    {
        constexpr wchar_t className[] = L"GreenTechUP.D3D9On12.Probe";
        WNDCLASSEXW windowClass{};
        windowClass.cbSize = sizeof(windowClass);
        windowClass.lpfnWndProc = ProbeWindowProc;
        windowClass.hInstance = instance;
        windowClass.lpszClassName = className;

        if (!RegisterClassExW(&windowClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return nullptr;

        return CreateWindowExW(
            0, className, L"GreenTechUP D3D9On12 probe", WS_OVERLAPPED,
            0, 0, 96, 96, nullptr, nullptr, instance, nullptr);
    }

    void PrintAdapterName(ID3D12Device* device)
    {
        ComPtr<IDXGIFactory4> factory;
        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(factory.GetAddressOf()))))
        {
            std::wcout << L"DXGI adapter name: unavailable (factory creation failed)\n";
            return;
        }

        const LUID targetLuid = device->GetAdapterLuid();
        for (UINT index = 0;; ++index)
        {
            ComPtr<IDXGIAdapter1> adapter;
            if (factory->EnumAdapters1(index, adapter.GetAddressOf()) == DXGI_ERROR_NOT_FOUND)
                break;

            DXGI_ADAPTER_DESC1 description{};
            if (FAILED(adapter->GetDesc1(&description)))
                continue;

            if (description.AdapterLuid.LowPart == targetLuid.LowPart &&
                description.AdapterLuid.HighPart == targetLuid.HighPart)
            {
                std::wcout << L"Underlying D3D12 adapter: " << description.Description << L"\n";
                std::wcout << L"Dedicated video memory: "
                           << (description.DedicatedVideoMemory / (1024ull * 1024ull))
                           << L" MiB\n";
                return;
            }
        }

        std::wcout << L"DXGI adapter name: no matching LUID was enumerated\n";
    }
}

namespace greentechup
{
    int RunD3D9On12Probe()
    {
        std::wcout << L"GreenTechUP D3D9On12 bridge probe\n";
        std::wcout << L"=================================\n";
        std::wcout << L"This creates a private hidden D3D9 test device. It does not attach to GreenTech.\n\n";

        HMODULE runtime = LoadLibraryExW(L"d3d9.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!runtime)
        {
            std::wcerr << L"Could not load the Windows system d3d9.dll. Win32 error: "
                       << GetLastError() << L"\n";
            return 2;
        }

        const auto create9On12 = reinterpret_cast<PFN_Direct3DCreate9On12>(
            GetProcAddress(runtime, "Direct3DCreate9On12"));
        if (!create9On12)
        {
            std::wcerr << L"Direct3DCreate9On12 is not exported by this Windows D3D9 runtime.\n";
            FreeLibrary(runtime);
            return 3;
        }

        D3D9ON12_ARGS_COMPAT arguments{};
        arguments.Enable9On12 = TRUE;

        ComPtr<IDirect3D9> direct3D;
        direct3D.Attach(create9On12(D3D_SDK_VERSION, &arguments, 1));
        if (!direct3D)
        {
            std::wcerr << L"Direct3DCreate9On12 returned nullptr. The OS/runtime or adapter may not support this path.\n";
            FreeLibrary(runtime);
            return 4;
        }

        HWND window = CreateProbeWindow(GetModuleHandleW(nullptr));
        if (!window)
        {
            std::wcerr << L"Could not create the hidden probe window. Win32 error: " << GetLastError() << L"\n";
            direct3D.Reset();
            FreeLibrary(runtime);
            return 5;
        }

        D3DPRESENT_PARAMETERS presentation{};
        presentation.BackBufferWidth = 96;
        presentation.BackBufferHeight = 96;
        presentation.BackBufferFormat = D3DFMT_UNKNOWN;
        presentation.BackBufferCount = 1;
        presentation.MultiSampleType = D3DMULTISAMPLE_NONE;
        presentation.SwapEffect = D3DSWAPEFFECT_DISCARD;
        presentation.hDeviceWindow = window;
        presentation.Windowed = TRUE;
        presentation.EnableAutoDepthStencil = FALSE;
        presentation.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

        ComPtr<IDirect3DDevice9> device;
        HRESULT createResult = direct3D->CreateDevice(
            D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, window,
            D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE,
            &presentation, device.GetAddressOf());

        if (FAILED(createResult))
        {
            createResult = direct3D->CreateDevice(
                D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, window,
                D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE,
                &presentation, device.GetAddressOf());
        }

        if (FAILED(createResult) || !device)
        {
            std::wcerr << L"D3D9On12 CreateDevice failed: 0x"
                       << std::hex << static_cast<unsigned long>(createResult) << std::dec << L"\n";
            device.Reset();
            direct3D.Reset();
            DestroyWindow(window);
            FreeLibrary(runtime);
            return 6;
        }

        ComPtr<IDirect3DDevice9On12> bridgeDevice;
        const HRESULT queryResult = device.As(&bridgeDevice);
        if (FAILED(queryResult) || !bridgeDevice)
        {
            std::wcerr << L"The created D3D9 device does not expose IDirect3DDevice9On12: 0x"
                       << std::hex << static_cast<unsigned long>(queryResult) << std::dec << L"\n";
            device.Reset();
            direct3D.Reset();
            DestroyWindow(window);
            FreeLibrary(runtime);
            return 7;
        }

        ComPtr<ID3D12Device> nativeDevice;
        const HRESULT nativeResult = bridgeDevice->GetD3D12Device(
            __uuidof(ID3D12Device),
            reinterpret_cast<void**>(nativeDevice.GetAddressOf()));

        if (FAILED(nativeResult) || !nativeDevice)
        {
            std::wcerr << L"IDirect3DDevice9On12::GetD3D12Device failed: 0x"
                       << std::hex << static_cast<unsigned long>(nativeResult) << std::dec << L"\n";
            bridgeDevice.Reset();
            device.Reset();
            direct3D.Reset();
            DestroyWindow(window);
            FreeLibrary(runtime);
            return 8;
        }

        std::wcout << L"[OK] D3D9 device was created through Direct3DCreate9On12.\n";
        std::wcout << L"[OK] IDirect3DDevice9On12 is available.\n";
        std::wcout << L"[OK] Native ID3D12Device was retrieved from the D3D9 device.\n";
        PrintAdapterName(nativeDevice.Get());

        const HRESULT clearResult = device->Clear(
            0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_XRGB(10, 22, 40), 1.0f, 0);

        struct ProbeVertex
        {
            float x;
            float y;
            float z;
            float rhw;
            D3DCOLOR color;
        };

        const ProbeVertex triangle[] =
        {
            { 48.0f, 10.0f, 0.5f, 1.0f, D3DCOLOR_XRGB(70, 160, 255) },
            { 88.0f, 82.0f, 0.5f, 1.0f, D3DCOLOR_XRGB(70, 160, 255) },
            { 8.0f, 82.0f, 0.5f, 1.0f, D3DCOLOR_XRGB(70, 160, 255) }
        };

        HRESULT drawResult = device->BeginScene();
        if (SUCCEEDED(drawResult))
        {
            drawResult = device->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
            if (SUCCEEDED(drawResult))
                drawResult = device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, triangle, sizeof(ProbeVertex));

            const HRESULT endResult = device->EndScene();
            if (SUCCEEDED(drawResult) && FAILED(endResult))
                drawResult = endResult;
        }

        const HRESULT presentResult = device->Present(nullptr, nullptr, nullptr, nullptr);
        std::wcout << L"D3D9 Clear: 0x" << std::hex << static_cast<unsigned long>(clearResult)
                   << L", Draw: 0x" << static_cast<unsigned long>(drawResult)
                   << L", Present: 0x" << static_cast<unsigned long>(presentResult)
                   << std::dec << L"\n";

        ComPtr<IDirect3DSurface9> backBuffer;
        if (SUCCEEDED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, backBuffer.GetAddressOf())))
        {
            D3D12_COMMAND_QUEUE_DESC queueDescription{};
            queueDescription.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;

            ComPtr<ID3D12CommandQueue> queue;
            if (SUCCEEDED(nativeDevice->CreateCommandQueue(
                    &queueDescription,
                    __uuidof(ID3D12CommandQueue),
                    reinterpret_cast<void**>(queue.GetAddressOf()))))
            {
                ComPtr<ID3D12Resource> nativeBackBuffer;
                const HRESULT unwrapResult = bridgeDevice->UnwrapUnderlyingResource(
                    backBuffer.Get(),
                    queue.Get(),
                    __uuidof(ID3D12Resource),
                    reinterpret_cast<void**>(nativeBackBuffer.GetAddressOf()));

                if (SUCCEEDED(unwrapResult) && nativeBackBuffer)
                {
                    const D3D12_RESOURCE_DESC description = nativeBackBuffer->GetDesc();
                    std::wcout << L"[OK] D3D9 back buffer unwraps to a native D3D12 resource: "
                               << description.Width << L"x" << description.Height
                               << L", DXGI format " << static_cast<unsigned>(description.Format) << L"\n";
                    nativeBackBuffer.Reset();

                    const HRESULT returnResult = bridgeDevice->ReturnUnderlyingResource(
                        backBuffer.Get(), 0, nullptr, nullptr);
                    if (FAILED(returnResult))
                    {
                        std::wcout << L"ReturnUnderlyingResource reported 0x"
                                   << std::hex << static_cast<unsigned long>(returnResult) << std::dec << L"\n";
                    }
                }
                else
                {
                    std::wcout << L"Back-buffer unwrap was not available: 0x"
                               << std::hex << static_cast<unsigned long>(unwrapResult) << std::dec << L"\n";
                }
            }
            else
            {
                std::wcout << L"Could not create a D3D12 queue for the resource interop sub-probe.\n";
            }
        }

        std::wcout << L"\nResult: Windows D3D9On12 device mapping is available on this machine.\n";
        std::wcout << L"This does not prove GreenTech compatibility or guarantee higher FPS.\n";

        backBuffer.Reset();
        nativeDevice.Reset();
        bridgeDevice.Reset();
        device.Reset();
        direct3D.Reset();
        DestroyWindow(window);
        FreeLibrary(runtime);

        return (SUCCEEDED(clearResult) && SUCCEEDED(drawResult) && SUCCEEDED(presentResult)) ? 0 : 9;
    }
}
