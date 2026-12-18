#pragma once
#include <vector>

namespace fx {
inline int test() {
    com_ptr<ID3D11Device> d;
    com_ptr<ID3D11DeviceContext> c;
    check_hresult(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,
        nullptr,0,D3D11_SDK_VERSION,d.put(),nullptr,c.put()));
    Pipeline pipe(d.get(),c.get());
    Image input;
    pipe.allocate(input,64,48,DXGI_FORMAT_B8G8R8A8_UNORM,D3D11_BIND_SHADER_RESOURCE);
    auto push=[&](int value,int mode) {
        std::vector<UINT> pixels(64*48,0xff000000u|UINT(value)*0x10101u);
        c->UpdateSubresource(input.texture.get(),0,nullptr,pixels.data(),64*4,0);
        pipe.push(input.texture.get(),64,48,mode);
    };
    auto verify=[&](Image& img,int expected) {
        bool ok=true;
        pipe.read(img,[&](void* data,UINT pitch,DXGI_FORMAT) {
            for (UINT y=0;y<img.h;y++) for (UINT x=0;x<img.w;x++)
                if (std::abs(int(static_cast<BYTE*>(data)[y*pitch+4*x])-expected)>4) ok=false;
        });
        if (!ok) throw std::runtime_error("Unexpected GPU output for filter "+std::to_string(pipe.actual));
    };
    push(40,0);
    if (pipe.valid) return 2;
    push(200,1);
    for (int filter=0;filter<6;filter++) {
        for (int n=2;n<=4;n++) for (int i=1;i<=n;i++) {
            auto& out=pipe.render(97,73,filter,1,float(i)/n,.5f);
            if (pipe.actual!=filter || out.w!=(filter<2?64:97)) return 3;
            verify(out,40+160*i/n);
        }
    }
    push(200,2);
    verify(pipe.render(128,96,4,2,.5f,.5f),200);
    verify(pipe.render(160,120,5,2,.5f,.5f),200);
    if (pipe.actual!=3) return 4;
    // A translated vertical edge must move between the endpoints.
    for (int x0 : {24,32}) {
        std::vector<UINT> pixels(64*48,0xff202020u);
        for (int y=0;y<48;y++) for (int x=x0;x<64;x++) pixels[y*64+x]=0xffeeeeeeu;
        c->UpdateSubresource(input.texture.get(),0,nullptr,pixels.data(),64*4,0);
        pipe.push(input.texture.get(),64,48,2);
    }
    int left=0,right=0;
    pipe.read(pipe.render(64,48,0,2,.5f,.5f),[&](void* data,UINT pitch,DXGI_FORMAT) {
        auto row=static_cast<BYTE*>(data)+pitch*24;
        left=row[4*26]; right=row[4*29];
    });
    std::cout<<"Motion edge: "<<left<<" "<<right<<std::endl;
    if (right-left<50) return 5;
    std::cout<<"GPU filters, interpolation phases, motion and fallback passed"<<std::endl;
    return 0;
}
}
