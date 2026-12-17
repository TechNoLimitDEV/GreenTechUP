#include "cuda_d3d11_probe.hpp"

#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <cuda_runtime.h>
#include <cuda_d3d11_interop.h>
#include <wrl/client.h>

#include <iostream>

using Microsoft::WRL::ComPtr;

namespace
{
    void PrintCudaError(const char* operation, cudaError_t error)
    {
        std::cerr << "  " << operation << ": "
                  << cudaGetErrorString(error) << '\n';
    }
}

namespace greentechup
{
    int RunCudaD3D11Probe()
    {
        int runtimeDeviceCount = 0;
        cudaError_t cudaResult = cudaGetDeviceCount(&runtimeDeviceCount);

        if (cudaResult != cudaSuccess || runtimeDeviceCount == 0)
        {
            PrintCudaError("cudaGetDeviceCount", cudaResult);
            std::wcout << L"No CUDA-capable NVIDIA device was reported by the runtime.\n";
            return 2;
        }

        std::wcout
            << L"CUDA runtime devices: " << runtimeDeviceCount << L"\n"
            << L"Testing CUDA interoperability with a temporary D3D11 texture...\n\n";

        ComPtr<IDXGIFactory1> factory;
        HRESULT result = CreateDXGIFactory1(IID_PPV_ARGS(&factory));
        if (FAILED(result) || !factory)
        {
            std::wcerr << L"CreateDXGIFactory1 failed (HRESULT=0x"
                       << std::hex << static_cast<unsigned long>(result)
                       << std::dec << L").\n";
            return 3;
        }

        for (UINT adapterIndex = 0;; ++adapterIndex)
        {
            ComPtr<IDXGIAdapter1> adapter;
            result = factory->EnumAdapters1(adapterIndex, &adapter);

            if (result == DXGI_ERROR_NOT_FOUND)
            {
                break;
            }
            if (FAILED(result))
            {
                std::wcerr << L"EnumAdapters1 failed.\n";
                return 3;
            }

            DXGI_ADAPTER_DESC1 adapterDescription{};
            adapter->GetDesc1(&adapterDescription);
            if ((adapterDescription.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0)
            {
                continue;
            }

            ComPtr<ID3D11Device> d3d11Device;
            ComPtr<ID3D11DeviceContext> immediateContext;
            D3D_FEATURE_LEVEL selectedLevel = D3D_FEATURE_LEVEL_9_1;
            const D3D_FEATURE_LEVEL requestedLevels[] = {
                D3D_FEATURE_LEVEL_11_1,
                D3D_FEATURE_LEVEL_11_0,
                D3D_FEATURE_LEVEL_10_1,
                D3D_FEATURE_LEVEL_10_0
            };

            result = D3D11CreateDevice(
                adapter.Get(),
                D3D_DRIVER_TYPE_UNKNOWN,
                nullptr,
                D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                requestedLevels,
                static_cast<UINT>(sizeof(requestedLevels) / sizeof(requestedLevels[0])),
                D3D11_SDK_VERSION,
                &d3d11Device,
                &selectedLevel,
                &immediateContext);

            if (result == E_INVALIDARG)
            {
                result = D3D11CreateDevice(
                    adapter.Get(),
                    D3D_DRIVER_TYPE_UNKNOWN,
                    nullptr,
                    D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                    requestedLevels + 1,
                    static_cast<UINT>((sizeof(requestedLevels) / sizeof(requestedLevels[0])) - 1),
                    D3D11_SDK_VERSION,
                    &d3d11Device,
                    &selectedLevel,
                    &immediateContext);
            }

            if (FAILED(result) || !d3d11Device)
            {
                continue;
            }

            unsigned int cudaDeviceCount = 0;
            int cudaDevices[8]{};
            cudaResult = cudaD3D11GetDevices(
                &cudaDeviceCount,
                cudaDevices,
                static_cast<unsigned int>(sizeof(cudaDevices) / sizeof(cudaDevices[0])),
                d3d11Device.Get(),
                cudaD3D11DeviceListAll);

            if (cudaResult != cudaSuccess || cudaDeviceCount == 0)
            {
                continue;
            }

            std::wcout << L"Adapter: " << adapterDescription.Description << L"\n";
            std::wcout << L"CUDA device matched to D3D11 adapter: "
                       << cudaDevices[0] << L"\n";

            cudaResult = cudaSetDevice(cudaDevices[0]);
            if (cudaResult != cudaSuccess)
            {
                PrintCudaError("cudaSetDevice", cudaResult);
                return 4;
            }

            D3D11_TEXTURE2D_DESC textureDescription{};
            textureDescription.Width = 64;
            textureDescription.Height = 64;
            textureDescription.MipLevels = 1;
            textureDescription.ArraySize = 1;
            textureDescription.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
            textureDescription.SampleDesc.Count = 1;
            textureDescription.Usage = D3D11_USAGE_DEFAULT;
            textureDescription.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;

            ComPtr<ID3D11Texture2D> testTexture;
            result = d3d11Device->CreateTexture2D(
                &textureDescription,
                nullptr,
                &testTexture);

            if (FAILED(result) || !testTexture)
            {
                std::wcerr << L"Could not create a D3D11 test texture.\n";
                return 5;
            }

            cudaGraphicsResource* cudaResource = nullptr;
            cudaResult = cudaGraphicsD3D11RegisterResource(
                &cudaResource,
                testTexture.Get(),
                cudaGraphicsRegisterFlagsSurfaceLoadStore);

            if (cudaResult != cudaSuccess || cudaResource == nullptr)
            {
                PrintCudaError("cudaGraphicsD3D11RegisterResource", cudaResult);
                return 6;
            }

            cudaResult = cudaGraphicsMapResources(1, &cudaResource, 0);
            if (cudaResult != cudaSuccess)
            {
                PrintCudaError("cudaGraphicsMapResources", cudaResult);
                cudaGraphicsUnregisterResource(cudaResource);
                return 7;
            }

            cudaArray_t mappedArray = nullptr;
            cudaResult = cudaGraphicsSubResourceGetMappedArray(
                &mappedArray,
                cudaResource,
                0,
                0);

            const bool mappingSucceeded = cudaResult == cudaSuccess && mappedArray != nullptr;
            if (!mappingSucceeded)
            {
                PrintCudaError("cudaGraphicsSubResourceGetMappedArray", cudaResult);
            }

            const cudaError_t unmapResult = cudaGraphicsUnmapResources(1, &cudaResource, 0);
            const cudaError_t unregisterResult = cudaGraphicsUnregisterResource(cudaResource);

            if (unmapResult != cudaSuccess)
            {
                PrintCudaError("cudaGraphicsUnmapResources", unmapResult);
                return 8;
            }
            if (unregisterResult != cudaSuccess)
            {
                PrintCudaError("cudaGraphicsUnregisterResource", unregisterResult);
                return 9;
            }

            if (!mappingSucceeded)
            {
                return 10;
            }

            std::wcout
                << L"\nSUCCESS: CUDA registered and mapped a D3D11 texture on this adapter.\n"
                << L"This is an interop capability test only. GreenTech's actual back buffer\n"
                << L"was not accessed, and no game rendering or FPS change was performed.\n";
            return 0;
        }

        std::wcout
            << L"No NVIDIA CUDA device matched a hardware D3D11 adapter.\n"
            << L"Check the NVIDIA driver, CUDA Toolkit/runtime, and selected GPU.\n";
        return 11;
    }
}
