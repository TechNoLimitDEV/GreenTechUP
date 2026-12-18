#pragma once
#include "providers.h"
#include "temporalColorCode.h"
#include "temporalMotionCode.h"

namespace fx {
// Shared GPU textures are owned by D3D11 while in COMMON. Fence the capture
// writes before D3D12 dispatch and wait for the output before SDL readback.
struct Shared {
    Image image;
    com_ptr<ID3D12Resource> resource;
    void create(ID3D12Device* d,ID3D11Device5* source,UINT w,UINT h,DXGI_FORMAT format) {
        image=Image{};
        resource=nullptr;
        D3D12_HEAP_PROPERTIES heap{};
        heap.Type=D3D12_HEAP_TYPE_DEFAULT;
        heap.CreationNodeMask=heap.VisibleNodeMask=1;
        D3D12_RESOURCE_DESC desc{};
        desc.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        desc.Width=w; desc.Height=h; desc.MipLevels=desc.DepthOrArraySize=1;
        desc.SampleDesc.Count=1; desc.Format=format;
        desc.Flags=D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
        check_hresult(d->CreateCommittedResource(&heap,D3D12_HEAP_FLAG_SHARED,&desc,
            D3D12_RESOURCE_STATE_COMMON,nullptr,IID_PPV_ARGS(resource.put())));
        HANDLE handle{};
        check_hresult(d->CreateSharedHandle(resource.get(),nullptr,GENERIC_ALL,nullptr,&handle));
        auto hr=source->OpenSharedResource1(handle,IID_PPV_ARGS(image.texture.put()));
        CloseHandle(handle);
        check_hresult(hr);
        image.w=w; image.h=h;
        check_hresult(source->CreateUnorderedAccessView(image.texture.get(),nullptr,image.out.put()));
    }
    void transition(ID3D12GraphicsCommandList* cmd,D3D12_RESOURCE_STATES before,D3D12_RESOURCE_STATES after) {
        D3D12_RESOURCE_BARRIER b{};
        b.Transition={resource.get(),D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,before,after};
        cmd->ResourceBarrier(1,&b);
    }
};

struct Temporal {
    com_ptr<ID3D12Device> device;
    com_ptr<ID3D12CommandQueue> queue;
    com_ptr<ID3D12CommandAllocator> allocator;
    com_ptr<ID3D12GraphicsCommandList> cmd;
    com_ptr<ID3D12Fence> fence;
    com_ptr<ID3D11Fence> sharedFence;
    com_ptr<ID3D11Device5> d11;
    com_ptr<ID3D11DeviceContext4> c11;
    Pipeline::Shader colorShader,motionShader;
    Shared color,depth,velocity,upscaled,generated;
    Dlss dlss;
    Fsr fsr;
    bool sr,fg;
    UINT w=0,h=0,dw=0,dh=0;
    uint64_t serial=0,id=0;

    Temporal(Pipeline& p,bool useSR,bool useFG):sr(useSR),fg(useFG) {
        check_hresult(p.d->QueryInterface(IID_PPV_ARGS(d11.put())));
        check_hresult(p.c->QueryInterface(IID_PPV_ARGS(c11.put())));
        com_ptr<IDXGIAdapter> adapter;
        check_hresult(d11.as<IDXGIDevice>()->GetAdapter(adapter.put()));
        DXGI_ADAPTER_DESC desc{};
        check_hresult(adapter->GetDesc(&desc));
        if (sr && desc.VendorId!=0x10de)
            throw std::runtime_error("DLSS requires NVIDIA RTX. Select the high performance GPU for GreenTechUP-Capture.exe.");
        if (sr) dlss.init();
        check_hresult(D3D12CreateDevice(adapter.get(),D3D_FEATURE_LEVEL_12_0,IID_PPV_ARGS(device.put())));
        if (sr) dlss.bind(device.get());
        D3D12_COMMAND_QUEUE_DESC q{};
        check_hresult(device->CreateCommandQueue(&q,IID_PPV_ARGS(queue.put())));
        check_hresult(device->CreateCommandAllocator(q.Type,IID_PPV_ARGS(allocator.put())));
        check_hresult(device->CreateCommandList(0,q.Type,allocator.get(),nullptr,IID_PPV_ARGS(cmd.put())));
        check_hresult(cmd->Close());
        check_hresult(device->CreateFence(0,D3D12_FENCE_FLAG_SHARED,IID_PPV_ARGS(fence.put())));
        HANDLE handle{};
        check_hresult(device->CreateSharedHandle(fence.get(),nullptr,GENERIC_ALL,nullptr,&handle));
        auto hr=d11->OpenSharedFence(handle,IID_PPV_ARGS(sharedFence.put()));
        CloseHandle(handle);
        check_hresult(hr);
        check_hresult(p.d->CreateComputeShader(temporalColorCode,sizeof(temporalColorCode),nullptr,colorShader.put()));
        check_hresult(p.d->CreateComputeShader(temporalMotionCode,sizeof(temporalMotionCode),nullptr,motionShader.put()));
    }

    void size(UINT width,UINT height) {
        dw=width; dh=height; w=dw; h=dh;
        if (sr) dlss.configure(dw,dh,w,h);
        if (fg) fsr.setup(device.get(),w,h,dw,dh);
        auto allocate=[&](Shared& s,UINT x,UINT y,DXGI_FORMAT fmt) { s.create(device.get(),d11.get(),x,y,fmt); };
        allocate(color,w,h,DXGI_FORMAT_R8G8B8A8_UNORM);
        allocate(depth,w,h,DXGI_FORMAT_R32_FLOAT);
        allocate(velocity,w,h,DXGI_FORMAT_R16G16_FLOAT);
        if (sr) allocate(upscaled,dw,dh,DXGI_FORMAT_R8G8B8A8_UNORM);
        if (fg) allocate(generated,dw,dh,DXGI_FORMAT_R8G8B8A8_UNORM);
        const float flat[4]={.5f,.5f,.5f,.5f};
        c11->ClearUnorderedAccessViewFloat(depth.image.out.get(),flat);
        id=0;
    }

    bool process(Pipeline& p,UINT width,UINT height,float deltaMs) {
        if (dw!=width || dh!=height) size(width,height);
        bool reset=!id || !p.valid;
        constexpr float offsets[8][2]={{0,-.16667f},{-.25f,.16667f},{.25f,-.38889f},{-.375f,-.05556f},
            {.125f,.27778f},{-.125f,-.27778f},{.375f,.05556f},{-.4375f,.38889f}};
        float x=sr?offsets[id%8][0]:0, y=sr?offsets[id%8][1]:0;
        Params params{p.current.w,p.current.h,w,h,x,y,UINT(reset),0};
        p.run(colorShader,color.image,params,p.current);
        p.run(motionShader,velocity.image,params,reset?p.current:p.vectors);
        check_hresult(c11->Signal(sharedFence.get(),++serial));
        c11->Flush();
        check_hresult(queue->Wait(fence.get(),serial));
        check_hresult(allocator->Reset());
        check_hresult(cmd->Reset(allocator.get(),nullptr));
        auto list=cmd.get();
        constexpr auto common=D3D12_RESOURCE_STATE_COMMON;
        constexpr auto read=D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
        constexpr auto write=D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
        for (auto s:{&color,&depth,&velocity}) s->transition(list,common,read);
        if (sr) {
            upscaled.transition(list,common,write);
            dlss.evaluate(list,color.resource.get(),upscaled.resource.get(),depth.resource.get(),
                velocity.resource.get(),w,h,x,y,reset);
            upscaled.transition(list,write,read);
        }
        if (fg) {
            generated.transition(list,common,write);
            fsr.generate(list,(sr?upscaled:color).resource.get(),generated.resource.get(),
                depth.resource.get(),velocity.resource.get(),w,h,dw,dh,x,y,
                reset?16.67f:deltaMs,id,reset);
            generated.transition(list,write,common);
        }
        if (sr) upscaled.transition(list,read,common);
        for (auto s:{&color,&depth,&velocity}) s->transition(list,read,common);
        check_hresult(cmd->Close());
        ID3D12CommandList* lists[]={list};
        queue->ExecuteCommandLists(1,lists);
        check_hresult(queue->Signal(fence.get(),++serial));
        check_hresult(fence->SetEventOnCompletion(serial,nullptr));
        check_hresult(device->GetDeviceRemovedReason());
        ++id;
        return fg && !reset;
    }
    Image& output(bool intermediate) {
        return intermediate?generated.image:(sr?upscaled.image:color.image);
    }
};
inline int testTemporal() {
    com_ptr<ID3D11Device> d;
    com_ptr<ID3D11DeviceContext> c;
    check_hresult(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,
        nullptr,0,D3D11_SDK_VERSION,d.put(),nullptr,c.put()));
    Pipeline pipe(d.get(),c.get());
    Image source;
    pipe.allocate(source,640,360,DXGI_FORMAT_B8G8R8A8_UNORM,D3D11_BIND_SHADER_RESOURCE);
    std::vector<UINT> pixels(640*360,0xff5588cc);
    Temporal test(pipe,false,true);
    for (int i=0;i<3;i++) {
        c->UpdateSubresource(source.texture.get(),0,nullptr,pixels.data(),640*4,0);
        pipe.push(source.texture.get(),640,360,2);
        if (test.process(pipe,640,360,33.3f)!=(i!=0)) return 3;
        int red=-1;
        pipe.read(test.output(i!=0),[&](void* data,UINT pitch,DXGI_FORMAT) {
            red=static_cast<BYTE*>(data)[pitch*180+4*320];
        });
        std::cout<<"Temporal frame "<<i<<" red "<<red<<std::endl;
        if (abs(red-204)>12) return 4;
    }
    return 0;
}
}
