# GreenTechUP

<div align="center">

**Native Windows graphics diagnostics and renderer research for GreenTech RolePlay**

[![CI](https://github.com/TechNoLimitDEV/GreenTechUP/actions/workflows/ci.yml/badge.svg)](https://github.com/TechNoLimitDEV/GreenTechUP/actions/workflows/ci.yml)
[![Latest Release](https://img.shields.io/github/v/release/TechNoLimitDEV/GreenTechUP?display_name=tag)](https://github.com/TechNoLimitDEV/GreenTechUP/releases)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%2F11-0078D6?logo=windows)](https://www.microsoft.com/windows)
[![C++](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus)](https://isocpp.org/)

[English](./README.md) · [Русский](./README_RU.md) · [Architecture](./docs/ARCHITECTURE.md) · [Compatibility](./docs/COMPATIBILITY.md) · [NVIDIA](./docs/NVIDIA.md) · [Roadmap](./docs/ROADMAP.md) · [Launcher guide](./docs/LAUNCHER_EN.md) · [Startup guide](./docs/STARTUP_EN.md)

![GreenTechUP banner](./assets/greentechup-banner.svg)

</div>

---

**[GreenTechUP 0.7.0 · Windows x64](https://github.com/TechNoLimitDEV/GreenTechUP/releases/tag/v0.7.0)**

![GreenTechUP 0.7.0 · XAML](https://github.com/TechNoLimitDEV/GreenTechUP/releases/download/v0.7.0/GreenTechUP.png)

## Experimental RTX 20 / 30 profile

Select the game window, press **RTX 20 / 30 · DLSS + FSR 3.1** and start capture. The launcher offers a verified download of NVIDIA Streamline and AMD FidelityFX components on first use. DLSS Super Resolution Quality and AMD FSR 3.1 Frame Generation (one intermediate frame) run on D3D12 before SDL3 presentation. Either feature can run independently. Stop the viewer to change the profile. NVIDIA DLSS Frame Generation is not used.

Screen capture lacks game depth and motion. The plugin estimates motion, uses flat depth and synthetic camera data, and resamples the captured image for DLSS. Expect possible ghosting, artifacts and added latency. Physical RTX 20/30 hardware and live GreenTech RP performance remain unverified. Close the viewer before removing `%LOCALAPPDATA%\GreenTechUP\Temporal\v1`.

[NVIDIA Streamline](https://github.com/NVIDIA-RTX/Streamline/tree/v2.7.2) · [NVIDIA RTX SDK license](https://github.com/NVIDIA/DLSS/blob/v3.7.0/LICENSE.txt) · [AMD FidelityFX SDK](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/tree/v1.1.3)

## Live processing

Select a borderless window, D3D12 or Vulkan output, and a filter. Use G for off, blending or block motion interpolation, X for a maximum of 2×, 3× or 4× and F for bilinear, nearest, Catmull–Rom, Lanczos 3, AMD FSR 1 (EASU + RCAS) or NVIDIA Image Scaling. Sharpness controls FSR and NIS. NIS supports 1–2× scaling on both axes. Out-of-range NIS and FSR downsampling fall back to Lanczos 3.

D3D11 compute processes Windows Graphics Capture frames before CPU staging and SDL3 D3D12/Vulkan presentation. The title reports input and submitted output FPS. Display refresh with VSync and missed deadlines limit interpolation. The game keeps its own API and simulation rate. Extra latency, ghosting and UI artifacts are possible. The Steam shortcut opens separately installed Lossless Scaling for LS1 and LSFG. Stop this viewer before using it.

## Window capture · DirectX 12 and Vulkan

Start a borderless game, refresh the window list, select the game, choose a renderer and filter, then start capture. Stop and restart to change the API. In the viewer, F11 toggles fullscreen, F switches filtering, V toggles VSync, Space pauses and Esc closes the viewer. Focus the source window for game input.

Windows Graphics Capture feeds a separate SDL3 viewer through a CPU staging copy. Expect additional latency and GPU load. The game keeps its own renderer. Requires Windows 10 1903 or later and a compatible driver. Minimized, protected and exclusive fullscreen windows may not produce frames.


## Overview

GreenTechUP is a Windows diagnostics and graphics-renderer research toolkit for **GreenTech RolePlay (GTA: Criminal Russia / CRMP)**.

The project first identifies the exact game executable, process architecture, and graphics modules. This matters because ModernCore targets the legacy GTA: San Andreas Direct3D 9 renderer and bridges it to Direct3D 11.1, while a generic D3D11-to-D3D12 wrapper is not a universal performance upgrade.

## Desktop launcher (v0.7.0)

GreenTechUP now includes a self-contained Windows x64 WPF desktop launcher. Users can select or detect the game executable, inspect its architecture and graphics-module evidence, open the guides, and download the original Universal MFG Unlocker v1.7.3 archive with SHA-256 verification.

The installer is built by GitHub Actions and published to [Releases](https://github.com/TechNoLimitDEV/GreenTechUP/releases) when a version tag is pushed. Releases include a Windows setup EXE, a portable ZIP, and SHA256SUMS.txt. Normal use does not require a command prompt.

The MFG downloader does not install, rename, or copy proxy DLLs into the multiplayer client. GreenTech / CRMP compatibility must be established against the exact executable and server rules first.

## Version 0.4.0 — real graphics API experiments

**Graphics controls** · In WebGPU Lab select native, frame blending or motion interpolation and native, nearest or bilinear scaling. These operate on the lab triangle only. F12 opens an external editor for existing numeric graphics settings in a manually selected INI. Save creates a sibling backup. Client support and live reload are unverified. [Инструкция на русском](docs/LAUNCHER_RU.md).

**New graphics components**

- WPF-integrated WebGPU Renderer Lab powered by Microsoft Edge WebView2. It requests a real WebGPU adapter/device, compiles a WGSL shader, submits render commands, and displays a continuously rendered GPU test surface.
- Native D3D9On12 probe. It loads the Windows system `d3d9.dll`, calls `Direct3DCreate9On12`, creates a private hidden D3D9 device, queries `IDirect3DDevice9On12`, retrieves the underlying `ID3D12Device`, renders a test triangle, and attempts to unwrap the D3D9 back buffer to an `ID3D12Resource`.
- New launcher actions for opening the WebGPU lab and running the D3D9On12 probe.
- Existing read-only process/window inspection, D3D11On12 and optional CUDA diagnostics remain available.

**Important scope limits**

- The WebGPU lab is a separate test surface inside GreenTechUP. It does not render GreenTech's scene, access its swap chain, or replace the game's renderer.
- The D3D9On12 probe creates its own private test device. It does not redirect or attach to the running GreenTech process and does not install a proxy DLL.
- DLSS Super Resolution, DLSS Frame Generation, Streamline, and NVIDIA Reflex are **not integrated into the GreenTech renderer** in v0.4.0. Correct depth, motion vectors, frame constants, and engine-owned resources are still required.
- No GreenTech compatibility or FPS uplift is claimed until the exact live client and its rendering path are tested.

The goal of v0.4.0 is to establish real, measurable graphics API execution in the desktop application while keeping game integration opt-in and evidence-driven.

## Technical direction

### Renderer replacement

GreenTech is a custom CRMP client. The correct renderer path must be selected after inspecting the live executable:

- If it uses the original D3D9 / RenderWare path, investigate a native D3D9-to-D3D11 bridge.
- If it already uses D3D11, profile the existing device and swap chain before considering another backend.
- If it uses D3D12, evaluate native Streamline only if the renderer can supply correct depth, motion vectors, frame constants, and UI resources.

[ModernCore](https://github.com/xKumorio/ModernCore) is a technical reference for D3D9-to-D3D11.1 on GTA:SA 1.0 US / SA-MP. Its upstream documentation marks third-party custom clients as untested, so GreenTech compatibility is not assumed.

### CUDA

An optional CUDA diagnostic checks whether a D3D11 test texture can be registered and mapped on an NVIDIA adapter. This is a prerequisite check, not an in-game compute integration. CUDA only helps when a measured compute workload benefits from it.

### DLSS / MFG

DLSS Frame Generation requires renderer integration and correct frame inputs. The launcher downloads the original MFG Unlocker archive from the author's release and verifies its SHA-256. It is not bundled into GreenTechUP and is never automatically loaded into the game. Its upstream documentation requires an existing Streamline DLSS FG integration for DLSS MFG and warns against use in games with anti-cheat.

See [NVIDIA integration notes](./docs/NVIDIA.md).

## Build

Requirements:
- Windows 10/11
- Visual Studio 2022 with Desktop development with C++
- Windows SDK
- CMake 3.25+
- .NET 10 SDK (for building the WPF desktop launcher)

    cmake -S . -B build -A x64
    cmake --build build --config Release

The executable is written to build/bin/Release/GreenTechUP-Diagnostics.exe.

### Optional CUDA build

Install a compatible NVIDIA CUDA Toolkit:

    cmake -S . -B build-cuda -A x64 -DGREENTECHUP_ENABLE_CUDA=ON
    cmake --build build-cuda --config Release

## Quick start

1. Start GreenTech through its [official launcher](https://greentech-rp.com/).
2. Find its window and PID:

       GreenTechUP-Diagnostics.exe --list-windows

3. Inspect the live process:

       GreenTechUP-Diagnostics.exe --inspect-pid 1234

4. Optionally test a temporary CPU scheduling profile:

       GreenTechUP-Diagnostics.exe --boost-pid 1234

The priority experiment restores the original priority when you press Enter. It is not a guaranteed FPS boost.

See the complete [Russian guide](./docs/STARTUP_RU.md) or [English guide](./docs/STARTUP_EN.md).

## Safety and compatibility

- No hidden injection or anti-cheat bypass.
- No automatic replacement of game DLLs.
- Diagnostics are read-only. The F12 editor writes a user-selected INI on explicit save.
- Do not install third-party proxy DLLs or MFG Unlocker into the multiplayer client without explicit permission from GreenTech staff.
- No FPS improvement is claimed without repeatable measurements.

## Releases

Stable and experimental builds will be published in [GitHub Releases](https://github.com/TechNoLimitDEV/GreenTechUP/releases). CI builds are available in [GitHub Actions](https://github.com/TechNoLimitDEV/GreenTechUP/actions).

## License and third-party projects

GreenTechUP has not selected a project-wide license yet. ModernCore is licensed under CC BY-NC-SA 4.0; this repository currently uses it as a technical reference and does not copy its source. See [licensing notes](./docs/LICENSING.md) and [third-party notices](./THIRD_PARTY_NOTICES.md).

## Disclaimer

GreenTechUP is an independent community project. It is not affiliated with or endorsed by GreenTech RolePlay, Microsoft, NVIDIA, or the ModernCore author. Performance depends on the exact client build, CPU/GPU, driver, scene, and server load.
