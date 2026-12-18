#define SDL_MAIN_HANDLED
#include <windows.h>
#include <d3d11.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <iostream>
#include <memory>
#include <string>
#include "fx/pipeline.h"
#include "fx/test.h"
#include "fx/temporal.h"

using namespace winrt;
using namespace winrt::Windows::Graphics::Capture;
using namespace winrt::Windows::Graphics::DirectX;

static void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}

static bool sourceAlive(HWND hwnd, DWORD expected) {
    DWORD pid = 0;
    return GetWindowThreadProcessId(hwnd, &pid) && pid == expected;
}

static int capture(HWND hwnd, DWORD pid, std::string driver, int filter, bool vsync, bool fullscreen, int generation, int multiple, float sharpness) {
    const bool useSR=filter==6, useFG=generation==3;
    if (useSR && generation && !useFG) throw std::runtime_error("Select FSR 3.1 or Off with DLSS.");
    if (useFG) { multiple=2; if (!useSR) filter=0; }
    if (!sourceAlive(hwnd, pid)) throw std::runtime_error("Source window closed. Refresh the list.");
    if (!GraphicsCaptureSession::IsSupported()) throw std::runtime_error("Windows Graphics Capture unavailable.");
    auto factory = get_activation_factory<GraphicsCaptureItem, IGraphicsCaptureItemInterop>();
    GraphicsCaptureItem item{nullptr};
    check_hresult(factory->CreateForWindow(hwnd, guid_of<GraphicsCaptureItem>(), put_abi(item)));
    com_ptr<ID3D11Device> device;
    com_ptr<ID3D11DeviceContext> context;
    com_ptr<IDXGIAdapter1> gpu;
    if (useSR || useFG) {
        com_ptr<IDXGIFactory6> dxgi;
        check_hresult(CreateDXGIFactory1(IID_PPV_ARGS(dxgi.put())));
        for (UINT n=0;;n++) {
            com_ptr<IDXGIAdapter1> candidate;
            if (FAILED(dxgi->EnumAdapterByGpuPreference(n,DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                IID_PPV_ARGS(candidate.put())))) break;
            DXGI_ADAPTER_DESC1 desc{};
            candidate->GetDesc1(&desc);
            if (!(desc.Flags&DXGI_ADAPTER_FLAG_SOFTWARE) && (!useSR || desc.VendorId==0x10de)) {
                gpu=candidate; break;
            }
        }
        if (!gpu) throw std::runtime_error("Compatible GPU not found.");
    }
    check_hresult(D3D11CreateDevice(gpu.get(), gpu?D3D_DRIVER_TYPE_UNKNOWN:D3D_DRIVER_TYPE_HARDWARE, nullptr,
        D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, device.put(), nullptr, context.put()));
    com_ptr<::IInspectable> inspectable;
    check_hresult(CreateDirect3D11DeviceFromDXGIDevice(device.as<IDXGIDevice>().get(), inspectable.put()));
    auto direct = inspectable.as<Direct3D11::IDirect3DDevice>();
    auto size = item.Size();
    constexpr auto format = DirectXPixelFormat::B8G8R8A8UIntNormalized;
    auto pool = Direct3D11CaptureFramePool::CreateFreeThreaded(direct, format, 2, size);
    auto session = pool.CreateCaptureSession(item);

    using Window = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>;
    using Renderer = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>;
    using Texture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
    Window window(SDL_CreateWindow("GreenTechUP | Waiting for window...", 1152, 648,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY |
        (driver == "vulkan" ? SDL_WINDOW_VULKAN : 0)), SDL_DestroyWindow);
    check(window != nullptr);
    Renderer renderer(SDL_CreateRenderer(window.get(), driver.c_str()), SDL_DestroyRenderer);
    check(renderer != nullptr);
    auto r = renderer.get();
    if (driver != SDL_GetRendererName(r)) throw std::runtime_error("Requested renderer unavailable.");
    if (fullscreen) check(SDL_SetWindowFullscreen(window.get(), true));
    check(SDL_SetRenderVSync(r, vsync ? 1 : 0));
    Texture image(nullptr, SDL_DestroyTexture);
    fx::Pipeline effects(device.get(),context.get());
    std::unique_ptr<fx::Temporal> plugin;
    if (useSR || useFG) plugin=std::make_unique<fx::Temporal>(effects,useSR,useFG);
    constexpr const char* filters[]={"Linear","Nearest","Catmull-Rom","Lanczos3","FSR 1","NIS","DLSS SR Quality"};
    constexpr const char* generators[]={"Off","Blend","Motion","FSR 3.1 FG"};
    Uint64 previousStamp=0;
    int captured=0;
    auto present=[&]() {
        int w,h;
        check(SDL_GetRenderOutputSize(r,&w,&h));
        if (w<=0 || h<=0 || !image) return;
        float scale=std::min(float(w)/size.Width,float(h)/size.Height);
        float dw=size.Width*scale, dh=size.Height*scale;
        SDL_FRect dst{(w-dw)/2,(h-dh)/2,dw,dh};
        check(SDL_RenderClear(r));
        check(SDL_RenderTexture(r,image.get(),nullptr,&dst));
        check(SDL_RenderPresent(r));
    };
    session.StartCapture();
    Uint64 last = SDL_GetTicks(), started = last;
    int count = 0;
    bool paused = false, received = false;
    while (sourceAlive(hwnd, pid)) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) return 0;
            if (event.type != SDL_EVENT_KEY_DOWN || event.key.repeat) continue;
            switch (event.key.key) {
            case SDLK_ESCAPE: return 0;
            case SDLK_F11:
                fullscreen = !fullscreen;
                check(SDL_SetWindowFullscreen(window.get(), fullscreen));
                break;
            case SDLK_SPACE: paused = !paused; previousStamp=0; break;
            case SDLK_F:
                if (!plugin) filter=(filter+1)%6; break;
            case SDLK_G:
                if (plugin) break;
                generation=(generation+1)%3; previousStamp=0; break;
            case SDLK_X:
                if (!plugin) multiple=multiple==4?2:multiple+1; break;
            case SDLK_V:
                if (SDL_SetRenderVSync(r, vsync ? 0 : 1)) vsync = !vsync;
                break;
            }
        }
        auto frame = pool.TryGetNextFrame();
        // Avoid accumulating stale frames if presentation is slower than capture.
        if (frame) {
            auto latest=pool.TryGetNextFrame();
            if (latest) { frame.Close(); frame=std::move(latest); }
        }
        if (frame && !paused) {
            auto next = frame.ContentSize();
            if (next.Width < 1 || next.Height < 1) { SDL_Delay(16); continue; }
            if (next.Width != size.Width || next.Height != size.Height) {
                frame.Close();
                size = next;
                pool.Recreate(direct, format, 2, size);
                previousStamp=0;
                image.reset();
                continue;
            }
            auto access = frame.Surface().as<::Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess>();
            com_ptr<ID3D11Texture2D> source;
            check_hresult(access->GetInterface(__uuidof(ID3D11Texture2D), source.put_void()));
            D3D11_TEXTURE2D_DESC desc{};
            source->GetDesc(&desc);
            if (desc.Width != unsigned(size.Width) || desc.Height != unsigned(size.Height)) continue;
            int width,height;
            check(SDL_GetRenderOutputSize(r,&width,&height));
            if (width<1 || height<1) { SDL_Delay(16); previousStamp=0; continue; }
            const auto stamp=Uint64(frame.SystemRelativeTime().count())*100;
            const auto interval=stamp>previousStamp ? stamp-previousStamp : 0;
            const bool continuous=previousStamp && interval>=1000000 && interval<=100000000;
            previousStamp=stamp;
            const float scale=std::min(float(width)/size.Width,float(height)/size.Height);
            const UINT dw=std::max(1,int(std::round(scale*size.Width)));
            const UINT dh=std::max(1,int(std::round(scale*size.Height)));
            const auto start=SDL_GetTicksNS();
            int steps=continuous && generation ? multiple : 1;
            // Do not queue more VSync presents than fit within a source interval.
            if (vsync && steps>1) {
                auto mode=SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window.get()));
                if (mode && mode->refresh_rate>0)
                    steps=std::clamp(int(std::round(interval*1e-9*mode->refresh_rate)),1,steps);
            }
            effects.push(source.get(),desc.Width,desc.Height,plugin?(continuous?2:0):(steps>1?generation:0));
            if (!effects.valid) steps=1;
            frame.Close();
            if (plugin) {
                if (!plugin->process(effects,dw,dh,float(interval*1e-6))) steps=1;
                effects.actual=filter;
            }
            ++captured;
            for (int i=1;i<=steps;i++) {
                if (!plugin && i<steps && SDL_GetTicksNS()-start>interval*i/steps) continue;
                auto& output=plugin?plugin->output(i<steps):effects.render(dw,dh,filter,generation,float(i)/steps,sharpness);
                const auto pixel=&output==&effects.current ? SDL_PIXELFORMAT_BGRA32 : SDL_PIXELFORMAT_RGBA32;
                if (!image || image->w!=int(output.w) || image->h!=int(output.h) || image->format!=pixel) {
                    image.reset(SDL_CreateTexture(r,pixel,SDL_TEXTUREACCESS_STREAMING,output.w,output.h));
                    check(image!=nullptr);
                    check(SDL_SetTextureBlendMode(image.get(),SDL_BLENDMODE_NONE));
                }
                check(SDL_SetTextureScaleMode(image.get(),filter==1?SDL_SCALEMODE_NEAREST:SDL_SCALEMODE_LINEAR));
                bool ok=false;
                effects.read(output,[&](void* data,UINT pitch,DXGI_FORMAT) {
                    ok=SDL_UpdateTexture(image.get(),nullptr,data,pitch);
                });
                check(ok);
                auto deadline=start+interval*(i-1)/steps;
                auto tick=SDL_GetTicksNS();
                if (deadline>tick) SDL_DelayPrecise(deadline-tick);
                present();
                ++count;
            }
            received=true;
        } else {
            if (image && SDL_GetTicks()-last>=1000) present();
            SDL_Delay(2);
        }
        if (!received && !paused && SDL_GetTicks()-started>12000)
            throw std::runtime_error("No frames. Restore the source window and try borderless mode.");
        auto now = SDL_GetTicks();
        if (now - last >= 1000) {
            auto title = "GreenTechUP | " + driver + " | " + (paused ? std::string("Paused") :
                std::to_string(captured*1000/(now-last)) + " in / " + std::to_string(count*1000/(now-last)) + " out FPS")
                + " | " + filters[effects.actual] + (effects.actual!=filter ? " (fallback)" : "")
                + " | " + generators[generation] + (generation ? " x"+std::to_string(multiple) : "") +
                (vsync ? " | VSync" : "") + (plugin?(plugin->cpu?" | CPU transfer | F11 V Space Esc":" | Experimental | F11 V Space Esc"):" | F11  F  G  X  V  Space  Esc");
            SDL_SetWindowTitle(window.get(), title.c_str());
            last = now;
            count = captured = 0;
        }
    }
    session.Close();
    pool.Close();
    return 0;
}

int main(int argc, char** argv) try {
    SDL_SetMainReady();
    check(SDL_Init(SDL_INIT_VIDEO));
    if (argc == 2 && std::string(argv[1]) == "--drivers") {
        std::string names;
        for (int i=0; i<SDL_GetNumRenderDrivers(); ++i) names += std::string(SDL_GetRenderDriver(i)) + " ";
        std::cout << names << std::endl;
        return names.find("vulkan") == names.npos || names.find("direct3d12") == names.npos;
    }
    if (argc==2 && std::string(argv[1])=="--test-fx") return fx::test();
    if (argc==2 && std::string(argv[1])=="--test-temporal") return fx::testTemporal();
    if (argc != 10) return 2;
    init_apartment(apartment_type::multi_threaded);
    int result = capture(reinterpret_cast<HWND>(std::stoull(argv[1])), std::stoul(argv[2]), argv[3],
        std::clamp(std::stoi(argv[4]),0,6), *argv[5]=='1', *argv[6]=='1',
        std::clamp(std::stoi(argv[7]),0,3),std::clamp(std::stoi(argv[8]),2,4),
        std::clamp(std::stoi(argv[9]),0,100)/100.f);
    SDL_Quit();
    return result;
} catch (hresult_error const& e) {
    std::cerr << to_string(e.message());
    return 1;
} catch (std::exception const& e) {
    std::cerr << e.what();
    return 1;
}
