#pragma once
#include <array>
#include "NIS_Config.h"
#include "nisCode.h"
#include "easuCode.h"
#include "rcasCode.h"
#include "motionCode.h"
#include "interpolateCode.h"
#include "resizeCode.h"

namespace fx {
using winrt::com_ptr;
using winrt::check_hresult;
struct Image {
    com_ptr<ID3D11Texture2D> texture;
    com_ptr<ID3D11ShaderResourceView> view;
    com_ptr<ID3D11UnorderedAccessView> out;
    UINT w=0,h=0;
};
struct Params {
    UINT w,h,dw,dh;
    float phase,sharp;
    UINT mode,pad;
};
struct Pipeline {
    ID3D11Device* d;
    ID3D11DeviceContext* c;
    Image old, current, vectors, mid, scaled, result, readback, coefficients, unsharp;
    com_ptr<ID3D11Buffer> constants;
    com_ptr<ID3D11SamplerState> sampler;
    using Shader=com_ptr<ID3D11ComputeShader>;
    Shader motion, interpolate, resize, easu, rcas, nis;
    bool valid=false;
    int actual=0;
    explicit Pipeline(ID3D11Device* device, ID3D11DeviceContext* context) : d(device), c(context) {
        auto compile=[&](Shader& shader, auto& code) {
            check_hresult(d->CreateComputeShader(code,sizeof(code),nullptr,shader.put()));
        };
        compile(motion,motionCode); compile(interpolate,interpolateCode);
        compile(resize,resizeCode); compile(easu,easuCode); compile(rcas,rcasCode); compile(nis,nisCode);
        D3D11_BUFFER_DESC b{};
        b.ByteWidth=sizeof(NISConfig);
        b.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        b.Usage=D3D11_USAGE_DYNAMIC;
        b.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        check_hresult(d->CreateBuffer(&b,nullptr,constants.put()));
        D3D11_SAMPLER_DESC s{};
        s.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        s.AddressU=s.AddressV=s.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        s.ComparisonFunc=D3D11_COMPARISON_NEVER;
        s.MaxLOD=D3D11_FLOAT32_MAX;
        check_hresult(d->CreateSamplerState(&s,sampler.put()));
        allocate(coefficients,2,64,DXGI_FORMAT_R32G32B32A32_FLOAT, D3D11_BIND_SHADER_RESOURCE);
        allocate(unsharp,2,64,DXGI_FORMAT_R32G32B32A32_FLOAT, D3D11_BIND_SHADER_RESOURCE);
        c->UpdateSubresource(coefficients.texture.get(),0,nullptr,coef_scale,32,0);
        c->UpdateSubresource(unsharp.texture.get(),0,nullptr,coef_usm,32,0);
    }
    void allocate(Image& im, UINT w, UINT h, DXGI_FORMAT format=DXGI_FORMAT_R8G8B8A8_UNORM,
                  UINT flags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_UNORDERED_ACCESS) {
        if (im.w==w && im.h==h) return;
        im=Image{};
        D3D11_TEXTURE2D_DESC t{};
        t.Width=w; t.Height=h; t.MipLevels=1; t.ArraySize=1; t.SampleDesc.Count=1;
        t.Format=format; t.BindFlags=flags;
        if (!flags) { t.Usage=D3D11_USAGE_STAGING; t.CPUAccessFlags=D3D11_CPU_ACCESS_READ; }
        check_hresult(d->CreateTexture2D(&t,nullptr,im.texture.put()));
        if (flags&D3D11_BIND_SHADER_RESOURCE) check_hresult(d->CreateShaderResourceView(im.texture.get(),nullptr,im.view.put()));
        if (flags&D3D11_BIND_UNORDERED_ACCESS) check_hresult(d->CreateUnorderedAccessView(im.texture.get(),nullptr,im.out.put()));
        im.w=w; im.h=h;
    }

    template<class T>
    void run(Shader& shader, Image& dest, const T& data, Image& source, Image* second=nullptr, Image* third=nullptr) {
        D3D11_MAPPED_SUBRESOURCE map{};
        check_hresult(c->Map(constants.get(),0,D3D11_MAP_WRITE_DISCARD,0,&map));
        memcpy(map.pData,&data,sizeof(data));
        c->Unmap(constants.get(),0);
        ID3D11ShaderResourceView* inputs[]={source.view.get(),second?second->view.get():nullptr,third?third->view.get():nullptr};
        auto cb=constants.get();
        auto samp=sampler.get();
        auto output=dest.out.get();
        c->CSSetConstantBuffers(0,1,&cb);
        c->CSSetSamplers(0,1,&samp);
        c->CSSetShader(shader.get(),nullptr,0);
        c->CSSetShaderResources(0,3,inputs);
        c->CSSetUnorderedAccessViews(0,1,&output,nullptr);
        if (&shader==&nis) c->Dispatch((dest.w+31)/32,(dest.h+23)/24,1);
        else c->Dispatch((dest.w+7)/8,(dest.h+7)/8,1);
        ID3D11ShaderResourceView* empty[3]{};
        c->CSSetShaderResources(0,3,empty);
        output=nullptr;
        c->CSSetUnorderedAccessViews(0,1,&output,nullptr);
    }

    void push(ID3D11Texture2D* source, UINT w, UINT h, int generation) {
        valid=generation && current.w==w && current.h==h;
        std::swap(old,current);
        allocate(current,w,h,DXGI_FORMAT_B8G8R8A8_UNORM,D3D11_BIND_SHADER_RESOURCE);
        c->CopyResource(current.texture.get(),source);
        if (valid && generation==2) {
            allocate(vectors,(w+7)/8,(h+7)/8,DXGI_FORMAT_R16G16B16A16_FLOAT);
            run(motion,vectors,Params{w,h},current,&old);
        }
    }

    Image& render(UINT dw,UINT dh,int scale,int generation,float phase,float sharpness) {
        UINT w=current.w,h=current.h;
        Params params{w,h,dw,dh,phase,sharpness,UINT(generation),0};
        Image* input=&current;
        if (valid && phase<1 && generation) {
            allocate(mid,w,h);
            run(interpolate,mid,params,current,&old,generation==2?&vectors:nullptr);
            input=&mid;
        }
        // SDL performs direct nearest/linear presentation at the final viewport.
        actual=scale;
        if (scale<=1) {
            if (!generation) return *input;
            if (input==&mid) return mid;
            allocate(mid,w,h);
            params.dw=w; params.dh=h; params.mode=1;
            run(resize,mid,params,*input);
            return mid;
        }
        if ((scale==4 || scale==5) && (dw<w || dh<h)) actual=3;
        allocate(result,dw,dh);
        if (actual==5) {
            NISConfig config{};
            if (NVScalerUpdateConfig(config,sharpness,0,0,w,h,w,h,0,0,dw,dh,dw,dh)) {
                run(nis,result,config,*input,&coefficients,&unsharp);
                return result;
            }
            actual=3;
        }
        if (actual==4) {
            allocate(scaled,dw,dh);
            run(easu,scaled,params,*input);
            run(rcas,result,params,scaled);
        } else {
            params.mode=actual;
            run(resize,result,params,*input);
        }
        return result;
    }

    template<class Consumer> void read(Image& image,Consumer consume) {
        const auto format=&image==&current ? DXGI_FORMAT_B8G8R8A8_UNORM : DXGI_FORMAT_R8G8B8A8_UNORM;
        if (lastFormat!=format) { readback=Image{}; lastFormat=format; }
        allocate(readback,image.w,image.h,format,0);
        c->CopyResource(readback.texture.get(),image.texture.get());
        D3D11_MAPPED_SUBRESOURCE mapped{};
        check_hresult(c->Map(readback.texture.get(),0,D3D11_MAP_READ,0,&mapped));
        consume(mapped.pData,mapped.RowPitch,format);
        c->Unmap(readback.texture.get(),0);
    }
    DXGI_FORMAT lastFormat=DXGI_FORMAT_UNKNOWN;
};
}
