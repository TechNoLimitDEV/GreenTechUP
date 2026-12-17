#pragma once

#include <windows.h>
#include <d3d9.h>
#include <d3d12.h>
#include <unknwn.h>

struct D3D9ON12_ARGS_COMPAT
{
    BOOL Enable9On12;
    IUnknown* pD3D12Device;
    IUnknown* ppD3D12Queues[2];
    UINT NumQueues;
    UINT NodeMask;
};

using PFN_Direct3DCreate9On12 = IDirect3D9* (WINAPI*)(
    UINT sdkVersion,
    D3D9ON12_ARGS_COMPAT* overrideList,
    UINT overrideEntryCount);

MIDL_INTERFACE("e7fda234-b589-4049-940d-8878977531c8")
IDirect3DDevice9On12 : public IUnknown
{
    virtual HRESULT STDMETHODCALLTYPE GetD3D12Device(REFIID riid, void** device) = 0;
    virtual HRESULT STDMETHODCALLTYPE UnwrapUnderlyingResource(
        IDirect3DResource9* resource,
        ID3D12CommandQueue* commandQueue,
        REFIID riid,
        void** resource12) = 0;
    virtual HRESULT STDMETHODCALLTYPE ReturnUnderlyingResource(
        IDirect3DResource9* resource,
        UINT numSync,
        UINT64* signalValues,
        ID3D12Fence** fences) = 0;
};
