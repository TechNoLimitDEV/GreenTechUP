# GreenTechUP launcher guide (English)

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

## Install

1. Open GitHub Releases: https://github.com/TechNoLimitDEV/GreenTechUP/releases
2. Download GreenTechUP-Setup-...-windows-x64.exe.
3. Run the installer and follow the setup wizard.
4. Start GreenTechUP from the Start menu or desktop shortcut.

The installer contains the graphical launcher and the diagnostics utility. No command prompt is required for normal use.

## First run

1. Start GreenTech through its official launcher.
2. In GreenTechUP, click Найти игру or Обзор… and select the game executable.
3. Click Проверить.
4. Review the process architecture, Direct3D, and NVIDIA component report.
5. Use the official GreenTech launcher whenever it is required for server authentication. The Запустить button starts only the file selected by the user; it does not bypass the normal login flow.

## WebGPU Renderer Lab and D3D9On12

The launcher includes two separate graphics tests:

1. **Open WebGPU renderer lab** opens the built-in WebGPU lab. It compiles a WGSL shader and executes a real render pass on the selected WebGPU adapter, when the installed WebView2 Runtime and GPU driver support it. The lab displays adapter information and the frame rate of its own test surface.
2. **Probe D3D9 → D3D12** runs a private Windows D3D9On12 test. It creates its own hidden D3D9 device and checks whether the D3D12 interop interface is available.

The WebGPU lab requires the Microsoft Edge WebView2 Evergreen Runtime and a compatible graphics driver. If the Runtime is missing, install it from Microsoft's official page: https://developer.microsoft.com/microsoft-edge/webview2/.

**Both tests are separate from GreenTech.** They do not access the game's swap chain, inject into its process, install a proxy DLL, or replace the game renderer. DLSS / Frame Generation are not enabled in GreenTech.

## Universal MFG Unlocker 1.7.3

GreenTechUP can download the original MFG Unlocker archive from the author's official GitHub release and verify its SHA-256 checksum. The archive is saved under LocalAppData/GreenTechUP/downloads.

GreenTechUP does not install MFG Unlocker into the game directory, rename it to a proxy DLL, or modify the client automatically. This is intentional until compatibility with the exact GreenTech client build is established.

Upstream MFG Unlocker requirements:

- Windows x64 only; an x86 client cannot load its x64 DLL.
- DLSS Multi Frame Generation requires an existing in-game Streamline DLSS-G integration.
- The author does not support games with anti-cheat.
- GreenTech / CRMP is not currently listed in the upstream compatibility table.

Official references:
- MFG Unlocker v1.7.3: https://github.com/dashdogy/MFG-Unlocker/releases/tag/v1.7.3
- Installation guide: https://github.com/dashdogy/MFG-Unlocker/blob/main/docs/install.md
- Game compatibility: https://github.com/dashdogy/MFG-Unlocker/blob/main/docs/compatibility.md

Finding d3d11.dll, dxgi.dll, or DLSS-related files beside the game does not prove that the game uses that graphics path. The scanner reports file and accessible module presence; it does not certify Frame Generation support.

## Safety

- Do not disable or bypass anti-cheat.
- Do not replace game DLLs unless you understand their role.
- Do not install MFG Unlocker into the multiplayer client without written permission from GreenTech staff and confirmation that no incompatible anti-cheat is present.
- Back up the client before any permitted experiment.
- FPS gains are not guaranteed. Benchmark the same scene, resolution, settings, and test duration.

## Uninstall

Open Windows Settings → Apps → Installed apps, select GreenTechUP, and uninstall it. User downloads under LocalAppData/GreenTechUP are separate and can be deleted manually.
