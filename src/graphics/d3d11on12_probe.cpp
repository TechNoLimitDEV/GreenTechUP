#include "d3d11on12_probe.hpp"

#include <windows.h>
#include <d3d11.h>
#include <d3d11on12.h>
#include <d3d12.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include <iomanip>
#include <iostream>

using Microsoft::WRL::ComPtr;

namespace
{
    void PrintHresult(const wchar_t* operation, HRESULT result)
    {
        std::wcout << L"    " << operation << L": failed (HRESULT=0x"
                   << std::hex << std::uppercase
                   << static_cast<unsigned long>(result)
                   << std::dec << L")\n";
    }

    bool ProbeAdapter(IDXGIAdapter1* adapter, UINT index, bool& d3d12Available, bool& d3d11On12Available)
    {
        DXGI_ADAPTER_DESC1 description{};
        const HRESULT descResult = adapter->GetDesc1(&description);

        std::wcout << L"[" << index << L"] ";
        if (SUCCEEDED(descResult))
        {
            std::wcout << description.Description;
        }
        else
        {
            std::wcout << L"Unknown adapter";
        }
        std::wcout << L"\n";

        if (SUCCEEDED(descResult) && (description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0)
        {
            std::wcout << L"    Software adapter; skipped.\n\n";
            return false;
        }

        ComPtr<ID3D12Device> d3d12Device;
        HRESULT result = D3D12CreateDevice(
            adapter,
            D3D_FEATURE_LEVEL_11_0,
            IID_PPV_ARGS(&d3d12Device));

        if (FAILED(result) || !d3d12Device)
        {
            PrintHresult(L"D3D12CreateDevice", result);
            std::wcout << L"    D3D12 is not available on this adapter.\n\n";
            return false;
        }

        d3d12Available = true;
        std::wcout << L"    D3D12 device: available\n";

        D3D12_COMMAND_QUEUE_DESC queueDescription{};
        queueDescription.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        queueDescription.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
        queueDescription.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
        queueDescription.NodeMask = 0;

        ComPtr<ID3D12CommandQueue> commandQueue;
        result = d3d12Device->CreateCommandQueue(
            &queueDescription,
            IID_PPV_ARGS(&commandQueue));

        if (FAILED(result) || !commandQueue)
        {
            PrintHresult(L"ID3D12Device::CreateCommandQueue", result);
            std::wcout << L"    D3D11On12 probe cannot continue for this adapter.\n\n";
            return false;
        }

        IUnknown* commandQueues[] = { commandQueue.Get() };
        const D3D_FEATURE_LEVEL requestedLevels[] = { D3D_FEATURE_LEVEL_11_0 };

        ComPtr<ID3D11Device> d3d11Device;
        ComPtr<ID3D11DeviceContext> immediateContext;
        D3D_FEATURE_LEVEL selectedLevel = D3D_FEATURE_LEVEL_9_1;

        result = D3D11On12CreateDevice(
            d3d12Device.Get(),
            D3D11_CREATE_DEVICE_BGRA_SUPPORT,
            requestedLevels,
            1,
            commandQueues,
            1,
            0,
            &d3d11Device,
            &immediateContext,
            &selectedLevel);

        if (FAILED(result) || !d3d11Device || !immediateContext)
        {
            PrintHresult(L"D3D11On12CreateDevice", result);
            std::wcout << L"    D3D11On12: unavailable on this adapter.\n\n";
            return false;
        }

        ComPtr<ID3D11On12Device> on12Interface;
        result = d3d11Device.As(&on12Interface);
        if (FAILED(result) || !on12Interface)
        {
            PrintHresult(L"QueryInterface(ID3D11On12Device)", result);
            std::wcout << L"    D3D11On12 interface verification failed.\n\n";
            return false;
        }

        d3d11On12Available = true;
        std::wcout << L"    D3D11On12 device: available\n"
                   << L"    D3D feature level: 11_0\n\n";
        return true;
    }
}

namespace greentechup
{
    int RunD3D11On12Probe()
    {
        ComPtr<IDXGIFactory1> factory;
        HRESULT result = CreateDXGIFactory1(IID_PPV_ARGS(&factory));

        if (FAILED(result) || !factory)
        {
            PrintHresult(L"CreateDXGIFactory1", result);
            return 1;
        }

        UINT adapterIndex = 0;
        bool foundAdapter = false;
        bool d3d12Available = false;
        bool d3d11On12Available = false;

        for (;;)
        {
            ComPtr<IDXGIAdapter1> adapter;
            result = factory->EnumAdapters1(adapterIndex, &adapter);

            if (result == DXGI_ERROR_NOT_FOUND)
            {
                break;
            }

            if (FAILED(result))
            {
                PrintHresult(L"IDXGIFactory1::EnumAdapters1", result);
                return 1;
            }

            foundAdapter = true;
            ProbeAdapter(adapter.Get(), adapterIndex, d3d12Available, d3d11On12Available);
            ++adapterIndex;
        }

        if (!foundAdapter)
        {
            std::wcout << L"No DXGI adapters were found.\n";
            return 1;
        }

        std::wcout << L"Summary\n"
                   << L"  D3D12 available: " << (d3d12Available ? L"yes" : L"no") << L"\n"
                   << L"  D3D11On12 available: " << (d3d11On12Available ? L"yes" : L"no") << L"\n\n"
                   << L"Important: this result only confirms API/device availability.\n"
                   << L"It does not prove that GreenTech can be transparently redirected\n"
                   << L"or that D3D11On12 will improve performance on this system.\n";

        return d3d11On12Available ? 0 : 3;
    }
}
