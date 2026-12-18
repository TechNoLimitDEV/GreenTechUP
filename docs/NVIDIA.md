# NVIDIA integration notes

## WebGPU lab versus NVIDIA features (v0.4.0)

The GreenTechUP WebGPU Renderer Lab now executes a real WebGPU render pipeline in a separate WebView2 surface. This proves that the desktop application can submit GPU work through WebGPU on a supported runtime/driver. It does not provide the game's depth, motion vectors, frame constants, HUD-less color, or swap chain and is not a DLSS integration.

DLSS Super Resolution, DLSS Frame Generation, NVIDIA Reflex, and Streamline remain unintegrated into the GreenTech renderer. The MFG Unlocker download does not create a missing engine integration.

## CUDA

CUDA is a compute API, not a replacement for Direct3D's graphics command stream. GreenTechUP 0.2.0 optionally tests CUDA / Direct3D 11 resource interoperability by creating a private test texture, registering it with CUDA, mapping it, and unmapping it.

The test does not read or modify GreenTech's back buffer. A future renderer integration would need an explicit resource-sharing contract, matching GPU adapter/LUID, persistent resource registration, and correct D3D/CUDA synchronization.

NVIDIA notes that graphics resources should be registered once and reused; registration is a costly operation and must not be repeated every frame. Accessing a resource from Direct3D while it is mapped to CUDA is undefined. See the [CUDA Graphics Interoperability guide](https://docs.nvidia.com/cuda/cuda-programming-guide/04-special-topics/graphics-interop.html).

CUDA is only useful when a measured compute pass benefits from it. It can make frame time worse if the workload is already GPU-bound or if synchronization/copies dominate.

## DLSS Frame Generation and Streamline

DLSS Frame Generation is integrated by the renderer. NVIDIA Streamline requires the game to tag and provide its rendered back buffer, depth, motion vectors, and other relevant resources before present. Motion vectors and frame constants must correspond to the rendered frame.

See NVIDIA's [Streamline DLSS-G programming guide](https://github.com/NVIDIA-RTX/Streamline/blob/main/docs/ProgrammingGuideDLSS_G.md).

A third-party DLL cannot manufacture correct per-object motion vectors, depth, or HUD-less color for an arbitrary legacy game merely by being loaded.

## NVIDIA Reflex

Reflex is a game-engine integration, not a driver toggle that a generic injector can add to any title. The game must call the Reflex SDK or Streamline integration points at the correct stages of its frame loop to control render submission and expose latency markers.

See the [NVIDIA Reflex SDK overview](https://developer.nvidia.com/performance-rendering-tools/reflex). A renderer-only API wrapper cannot promise native Reflex behavior if the game engine does not provide the required timing hooks.

## Universal MFG Unlocker

GreenTechUP does not redistribute, rename, or auto-load MFG Unlocker. Users must obtain it from the [official upstream repository](https://github.com/dashdogy/MFG-Unlocker).

Upstream compatibility notes state:

- DLSS MFG requires an existing Streamline DLSS Frame Generation integration in the game.
- In DirectX 11 games, its menu and DLSS 5 features may load, but frame generation uses a separate OptiScaler path; standalone XeMFG requires DirectX 12 or Vulkan.
- MFG Unlocker is not supported in games with anti-cheat.

These constraints are particularly important for a multiplayer CRMP client. Do not install the DLL in the GreenTech game directory unless GreenTech staff explicitly confirm that runtime DLL modifications are allowed and the exact client has been tested.

## D3D11On12

D3D11On12 is an interoperability/mapping layer for applications that create a D3D12 device and command queue and then create their D3D11 device on top of them. It is not a transparent switch for an already-running native D3D11 application.

Microsoft documents CPU and memory overhead and does not recommend D3D11On12 for complicated 3D scenes as a performance shortcut. GreenTechUP keeps the D3D11On12 probe as a capability diagnostic only.


## Universal MFG Unlocker v1.7.3

GreenTechUP can download the author's original v1.7.3 archive and verify the release asset SHA-256 before saving it locally. The official archive is not redistributed in the GreenTechUP installer.

The upstream tool is a Windows x64 DLL. DLSS Multi Frame Generation requires an existing Streamline DLSS-G integration in the game; the unlocker exposes supported MFG modes but does not add the game's missing rendering inputs or engine integration. The upstream compatibility guide states that games with anti-cheat are unsupported.

GreenTech / CRMP is not listed as a confirmed supported title in the upstream compatibility table. A DLL or module presence check is not sufficient to prove a working DLSS-G pipeline. For this reason the GreenTechUP launcher does not place or rename the DLL inside the game directory.

Official release: https://github.com/dashdogy/MFG-Unlocker/releases/tag/v1.7.3
Official compatibility guide: https://github.com/dashdogy/MFG-Unlocker/blob/main/docs/compatibility.md
Official install guide: https://github.com/dashdogy/MFG-Unlocker/blob/main/docs/install.md
