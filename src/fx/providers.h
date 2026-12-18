#pragma once
#include <filesystem>
#include <d3d12.h>
#include <d3d11_4.h>
#include <dxgi1_6.h>
#include <sl.h>
#include <sl_dlss.h>
#include <ffx_framegeneration.h>
#include <dx12/ffx_api_dx12.h>

namespace fx {
struct Library {
    HMODULE handle{};
    std::wstring folder;
    void load(const wchar_t* dll) {
        wchar_t path[32768]{};
        if (!GetEnvironmentVariableW(L"LOCALAPPDATA",path,32768)) throw std::runtime_error("LocalAppData unavailable");
        auto dir=std::filesystem::path(path)/L"GreenTechUP"/L"Temporal"/L"v1";
        folder=dir.wstring();
        handle=LoadLibraryExW((dir/dll).c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!handle) throw std::runtime_error("Missing runtime or dependency: Temporal/"+winrt::to_string(dll));
    }
    template<class T> T* symbol(const char* name) {
        auto p=GetProcAddress(handle,name);
        if (!p) throw std::runtime_error(std::string("Incompatible runtime: ")+name);
        return reinterpret_cast<T*>(p);
    }
    ~Library() { if (handle) FreeLibrary(handle); }
};
struct Dlss {
    Library lib;
    sl::ViewportHandle viewport{1};
    PFun_slShutdown* shutdown{};
    PFun_slDLSSSetOptions* options{};
    PFun_slDLSSGetOptimalSettings* optimal{};
    const wchar_t* search{};
    const sl::Feature feature=sl::kFeatureDLSS;
    bool started=false;
    static void require(sl::Result value,const char* op) {
        if (value!=sl::Result::eOk)
            throw std::runtime_error(std::string("DLSS SR: ")+op+" ("+std::to_string(int(value))+")");
    }
#define GT_SL(fn) lib.symbol<PFun_##fn>(#fn)
    void init() {
        lib.load(L"sl.interposer.dll");
        shutdown=GT_SL(slShutdown);
        search=lib.folder.c_str();
        sl::Preferences p{};
        p.featuresToLoad=&feature; p.numFeaturesToLoad=1;
        p.pathsToPlugins=&search; p.numPathsToPlugins=1;
        p.flags=sl::PreferenceFlags::eUseManualHooking | sl::PreferenceFlags::eDisableCLStateTracking;
        p.projectId="bf301c55-3590-4498-8271-698fe956382f";
        p.engineVersion="GreenTechUP 0.7";
        require(GT_SL(slInit)(p,sl::kSDKVersion),"initialization");
        started=true;
    }
    void bind(ID3D12Device* device) {
        auto luid=device->GetAdapterLuid();
        sl::AdapterInfo info{};
        info.deviceLUID=reinterpret_cast<uint8_t*>(&luid);
        info.deviceLUIDSizeInBytes=sizeof(luid);
        require(GT_SL(slIsFeatureSupported)(feature,info),"adapter or driver unsupported");
        require(GT_SL(slSetD3DDevice)(device),"D3D12 device");
        void* fn{};
        auto lookup=GT_SL(slGetFeatureFunction);
        require(lookup(feature,"slDLSSSetOptions",fn),"options");
        options=reinterpret_cast<PFun_slDLSSSetOptions*>(fn);
        require(lookup(feature,"slDLSSGetOptimalSettings",fn),"render resolution");
        optimal=reinterpret_cast<PFun_slDLSSGetOptimalSettings*>(fn);
    }
    void configure(UINT dw,UINT dh,UINT& w,UINT& h) {
        sl::DLSSOptions o{};
        o.outputWidth=dw; o.outputHeight=dh;
        o.mode=sl::DLSSMode::eMaxQuality;
        o.colorBuffersHDR=sl::Boolean::eFalse;
        o.useAutoExposure=sl::Boolean::eTrue;
        sl::DLSSOptimalSettings settings{};
        require(optimal(o,settings),"quality mode");
        w=settings.optimalRenderWidth; h=settings.optimalRenderHeight;
        if (!w || !h || w>dw || h>dh) throw std::runtime_error("DLSS SR: invalid render size");
        require(options(viewport,o),"enable quality");
    }
    void evaluate(ID3D12GraphicsCommandList* cmd, ID3D12Resource* input,ID3D12Resource* output,
                  ID3D12Resource* depth,ID3D12Resource* mv,UINT w,UINT h,float jx,float jy,bool reset) {
        sl::FrameToken* token{};
        require(GT_SL(slGetNewFrameToken)(token,nullptr),"frame token");
        sl::Constants c{};
        for (auto m : {&c.cameraViewToClip,&c.clipToCameraView,&c.clipToLensClip,&c.clipToPrevClip,&c.prevClipToClip}) {
            m->setRow(0,{1,0,0,0}); m->setRow(1,{0,1,0,0});
            m->setRow(2,{0,0,1,0}); m->setRow(3,{0,0,0,1});
        }
        c.jitterOffset={jx,jy}; c.mvecScale={1.f/w,1.f/h};
        c.cameraPinholeOffset={0,0}; c.cameraPos={0,0,0};
        c.cameraUp={0,1,0}; c.cameraRight={1,0,0}; c.cameraFwd={0,0,1};
        c.cameraNear=.1f; c.cameraFar=1000.f; c.cameraFOV=1.0472f; c.cameraAspectRatio=float(w)/h;
        c.depthInverted=c.motionVectors3D=sl::Boolean::eFalse;
        c.cameraMotionIncluded=sl::Boolean::eTrue;
        c.reset=reset?sl::Boolean::eTrue:sl::Boolean::eFalse;
        require(GT_SL(slSetConstants)(c,*token,viewport),"constants");
        constexpr auto tex=sl::ResourceType::eTex2d;
        constexpr UINT read=D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
        sl::Resource src(tex,input,read),dst(tex,output,UINT(D3D12_RESOURCE_STATE_UNORDERED_ACCESS));
        sl::Resource z(tex,depth,read),motion(tex,mv,read);
        sl::ResourceTag a(&src,sl::kBufferTypeScalingInputColor,sl::eValidUntilPresent);
        sl::ResourceTag b(&dst,sl::kBufferTypeScalingOutputColor,sl::eValidUntilPresent);
        sl::ResourceTag d(&z,sl::kBufferTypeDepth,sl::eValidUntilPresent);
        sl::ResourceTag v(&motion,sl::kBufferTypeMotionVectors,sl::eValidUntilPresent);
        const sl::BaseStructure* tags[]={&viewport,&a,&b,&d,&v};
        require(GT_SL(slEvaluateFeature)(feature,*token,tags,5,cmd),"evaluate");
    }
    ~Dlss() { if (started) shutdown(); }
#undef GT_SL
};

struct Fsr {
    Library lib;
    ffxContext ctx{};
    PfnFfxDestroyContext destroy{};
    PfnFfxConfigure configure{};
    PfnFfxDispatch dispatch{};
    static void require(uint32_t code,const char* op) {
        if (code) throw std::runtime_error(std::string("FSR 3.1 FG: ")+op+" ("+std::to_string(code)+")");
    }
    void setup(ID3D12Device* device,UINT w,UINT h,UINT dw,UINT dh) {
        if (!lib.handle) {
            lib.load(L"amd_fidelityfx_dx12.dll");
            destroy=lib.symbol<std::remove_pointer_t<PfnFfxDestroyContext>>("ffxDestroyContext");
            configure=lib.symbol<std::remove_pointer_t<PfnFfxConfigure>>("ffxConfigure");
            dispatch=lib.symbol<std::remove_pointer_t<PfnFfxDispatch>>("ffxDispatch");
        }
        if (ctx) { destroy(&ctx,nullptr); ctx=nullptr; }
        ffxCreateBackendDX12Desc backend{};
        backend.header.type=FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_DX12;
        backend.device=device;
        ffxCreateContextDescFrameGeneration desc{};
        desc.header={FFX_API_CREATE_CONTEXT_DESC_TYPE_FRAMEGENERATION,&backend.header};
        desc.displaySize={dw,dh}; desc.maxRenderSize={w,h};
        desc.backBufferFormat=FFX_API_SURFACE_FORMAT_R8G8B8A8_UNORM;
        require(lib.symbol<std::remove_pointer_t<PfnFfxCreateContext>>("ffxCreateContext")(&ctx,&desc.header,nullptr),"create context");
    }
    void generate(ID3D12GraphicsCommandList* cmd,ID3D12Resource* input,ID3D12Resource* output,
                  ID3D12Resource* depth,ID3D12Resource* mv,UINT w,UINT h,UINT dw,UINT dh,
                  float jx,float jy,float ms,uint64_t id,bool reset) {
        ffxConfigureDescFrameGeneration cfg{};
        cfg.header.type=FFX_API_CONFIGURE_DESC_TYPE_FRAMEGENERATION;
        cfg.frameGenerationEnabled=true;
        cfg.frameID=id;
        cfg.flags=FFX_FRAMEGENERATION_FLAG_NO_SWAPCHAIN_CONTEXT_NOTIFY;
        cfg.generationRect={0,0,int(dw),int(dh)};
        require(configure(&ctx,&cfg.header),"configure");
        ffxDispatchDescFrameGenerationPrepare prep{};
        prep.header.type=FFX_API_DISPATCH_DESC_TYPE_FRAMEGENERATION_PREPARE;
        prep.commandList=cmd; prep.frameID=id; prep.renderSize={w,h};
        prep.depth=ffxApiGetResourceDX12(depth);
        prep.motionVectors=ffxApiGetResourceDX12(mv);
        prep.jitterOffset={jx,jy}; prep.motionVectorScale={1.f,1.f};
        prep.cameraNear=.1f; prep.cameraFar=1000; prep.cameraFovAngleVertical=1.0472f;
        prep.viewSpaceToMetersFactor=1; prep.frameTimeDelta=ms;
        require(dispatch(&ctx,&prep.header),"prepare");
        ffxDispatchDescFrameGeneration fg{};
        fg.header.type=FFX_API_DISPATCH_DESC_TYPE_FRAMEGENERATION;
        fg.commandList=cmd; fg.frameID=id; fg.numGeneratedFrames=1;
        fg.presentColor=ffxApiGetResourceDX12(input);
        fg.outputs[0]=ffxApiGetResourceDX12(output,FFX_API_RESOURCE_STATE_UNORDERED_ACCESS);
        fg.reset=reset; fg.generationRect=cfg.generationRect;
        fg.backbufferTransferFunction=FFX_API_BACKBUFFER_TRANSFER_FUNCTION_SRGB;
        fg.minMaxLuminance[1]=100;
        require(dispatch(&ctx,&fg.header),"interpolate");
    }
    ~Fsr() { if (ctx) destroy(&ctx,nullptr); }
};
}
