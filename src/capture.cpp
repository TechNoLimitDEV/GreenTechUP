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

static int capture(HWND hwnd, DWORD pid, std::string driver, bool nearest, bool vsync, bool fullscreen) {
    if (!sourceAlive(hwnd, pid)) throw std::runtime_error("Source window closed. Refresh the list.");
    if (!GraphicsCaptureSession::IsSupported()) throw std::runtime_error("Windows Graphics Capture unavailable.");
    auto factory = get_activation_factory<GraphicsCaptureItem, IGraphicsCaptureItemInterop>();
    GraphicsCaptureItem item{nullptr};
    check_hresult(factory->CreateForWindow(hwnd, guid_of<GraphicsCaptureItem>(), put_abi(item)));
    com_ptr<ID3D11Device> device;
    com_ptr<ID3D11DeviceContext> context;
    check_hresult(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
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
    com_ptr<ID3D11Texture2D> staging;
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
            case SDLK_SPACE: paused = !paused; break;
            case SDLK_F:
                nearest = !nearest;
                if (image) check(SDL_SetTextureScaleMode(image.get(), nearest ? SDL_SCALEMODE_NEAREST : SDL_SCALEMODE_LINEAR));
                break;
            case SDLK_V:
                if (SDL_SetRenderVSync(r, vsync ? 0 : 1)) vsync = !vsync;
                break;
            }
        }
        auto frame = pool.TryGetNextFrame();
        if (frame && !paused) {
            auto next = frame.ContentSize();
            if (next.Width < 1 || next.Height < 1) { SDL_Delay(16); continue; }
            if (next.Width != size.Width || next.Height != size.Height) {
                frame.Close();
                size = next;
                pool.Recreate(direct, format, 2, size);
                staging = nullptr;
                image.reset();
                continue;
            }
            auto access = frame.Surface().as<::Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess>();
            com_ptr<ID3D11Texture2D> source;
            check_hresult(access->GetInterface(__uuidof(ID3D11Texture2D), source.put_void()));
            D3D11_TEXTURE2D_DESC desc{};
            source->GetDesc(&desc);
            if (desc.Width != unsigned(size.Width) || desc.Height != unsigned(size.Height)) continue;
            if (!staging) {
                desc.Usage = D3D11_USAGE_STAGING;
                desc.BindFlags = desc.MiscFlags = 0;
                desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
                check_hresult(device->CreateTexture2D(&desc, nullptr, staging.put()));
                image.reset(SDL_CreateTexture(r, SDL_PIXELFORMAT_BGRA32, SDL_TEXTUREACCESS_STREAMING, size.Width, size.Height));
                check(image != nullptr);
                check(SDL_SetTextureBlendMode(image.get(), SDL_BLENDMODE_NONE));
                check(SDL_SetTextureScaleMode(image.get(), nearest ? SDL_SCALEMODE_NEAREST : SDL_SCALEMODE_LINEAR));
            }
            context->CopyResource(staging.get(), source.get());
            D3D11_MAPPED_SUBRESOURCE mapped{};
            check_hresult(context->Map(staging.get(), 0, D3D11_MAP_READ, 0, &mapped));
            bool uploaded = SDL_UpdateTexture(image.get(), nullptr, mapped.pData, mapped.RowPitch);
            context->Unmap(staging.get(), 0);
            check(uploaded);
            received = true;
        } else {
            SDL_Delay(8);
        }
        if (!received && !paused && SDL_GetTicks() - started > 12000)
            throw std::runtime_error("No frames. Restore the source window and try borderless mode.");
        if (image && ((frame && !paused) || SDL_GetTicks() - last >= 1000)) {
            int w, h;
            check(SDL_GetRenderOutputSize(r, &w, &h));
            float scale = std::min(float(w)/size.Width, float(h)/size.Height);
            float dw = size.Width*scale, dh = size.Height*scale;
            SDL_FRect dst{(w-dw)/2, (h-dh)/2, dw, dh};
            check(SDL_RenderClear(r));
            check(SDL_RenderTexture(r, image.get(), nullptr, &dst));
            check(SDL_RenderPresent(r));
            if (frame && !paused) ++count;
        }
        auto now = SDL_GetTicks();
        if (now - last >= 1000) {
            auto title = "GreenTechUP | " + driver + " | " + (paused ? std::string("Paused") :
                std::to_string(count*1000/(now-last)) + " FPS") + (nearest ? " | Nearest" : " | Linear") +
                (vsync ? " | VSync" : "") + " | F11  F  V  Space  Esc";
            SDL_SetWindowTitle(window.get(), title.c_str());
            last = now;
            count = 0;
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
    if (argc != 7) return 2;
    init_apartment(apartment_type::multi_threaded);
    int result = capture(reinterpret_cast<HWND>(std::stoull(argv[1])), std::stoul(argv[2]), argv[3],
        *argv[4]=='1', *argv[5]=='1', *argv[6]=='1');
    SDL_Quit();
    return result;
} catch (hresult_error const& e) {
    std::cerr << to_string(e.message());
    return 1;
} catch (std::exception const& e) {
    std::cerr << e.what();
    return 1;
}
