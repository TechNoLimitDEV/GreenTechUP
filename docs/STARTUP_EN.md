# GreenTechUP startup guide (English)

## Recommended: desktop launcher

For normal use, open GreenTechUP.exe from the installed application. Select the game EXE or click Detect running game, then choose Analyze compatibility. See [LAUNCHER_EN.md](./LAUNCHER_EN.md) for the full guide.

The command-line diagnostic utility is optional and is named GreenTechUP-Diagnostics.exe.

## Important

GreenTechUP 0.4.0 is a diagnostics and graphics-API research build. It **does not replace GreenTech's rendering pipeline**, inject a DLL into the game, or promise a fixed FPS increase.

GreenTech's official site describes the project as GTA: Criminal Russia / CRMP with its own game bundle, multiplayer component, and launcher. The exact executable, process architecture, and graphics API must therefore be identified on the installed client first.

## 1. Prepare the game

1. Install the game using the [official GreenTech RolePlay website](https://greentech-rp.com/).
2. Start the official launcher and wait until the game window is fully open.
3. Do not delete or rename game DLLs.
4. Do not place MFG Unlocker, OptiScaler, or third-party proxy DLLs in the game directory unless GreenTech staff explicitly confirm that such modifications are permitted.

## 2. Build GreenTechUP

Requirements: Windows 10/11, Visual Studio 2022 with Desktop development with C++, Windows SDK, and CMake 3.25+. Install the .NET 10 SDK as well if you are building the WPF launcher.

From PowerShell in the repository root:

    cmake -S . -B build -A x64
    cmake --build build --config Release

The executable is created at build\bin\Release\GreenTechUP-Diagnostics.exe.

## 3. Find the game window and PID

With GreenTech running:

    .\build\bin\Release\GreenTechUP-Diagnostics.exe --list-windows

Find the game window and note its PID.

## 4. Identify the graphics stack

Replace 1234 with the PID:

    .\build\bin\Release\GreenTechUP-Diagnostics.exe --inspect-pid 1234

Save a report:

    .\build\bin\Release\GreenTechUP-Diagnostics.exe --inspect-pid 1234 > greentech-report.txt

The report includes process architecture, executable path, and detected Direct3D 9/11/12, DXGI, CUDA, Streamline, and DLSS modules.

**Important:** a loaded d3d11.dll or dxgi.dll does not prove that it is the active renderer for the game's main scene. Confirming the active device and Present path requires target-specific graphics instrumentation.

## 4A. Real graphics API tests in v0.4.0

The desktop launcher now provides two additional tests:

- **Open WebGPU renderer lab** opens a separate WebView2 surface, requests a WebGPU adapter/device, compiles WGSL, and submits a render pass. Microsoft Edge WebView2 Evergreen Runtime and a compatible GPU driver are required. Official Runtime page: https://developer.microsoft.com/microsoft-edge/webview2/.
- **Probe D3D9 → D3D12** creates a separate hidden D3D9 device through the Windows D3D9On12 API, retrieves the D3D12 interface, and attempts to expose the back buffer as a D3D12 resource.

The command-line equivalent is:

    .\build\bin\Release\GreenTechUP-Diagnostics.exe --d3d9on12-probe

Both tests run outside the GreenTech process. The WebGPU lab is not connected to the game's swap chain, and the D3D9On12 probe does not redirect calls from the running client. These tests confirm API availability on the PC only; they do not prove game compatibility or FPS gains.

## 5. Temporary CPU scheduling profile

For a controlled test, apply a temporary ABOVE_NORMAL priority:

    .\build\bin\Release\GreenTechUP-Diagnostics.exe --boost-pid 1234

The tool raises the process from its current priority to Above Normal and restores the original value when you press Enter. Do not use HIGH or REALTIME priority; those settings can make Windows unresponsive.

This only changes CPU scheduling. It does not change the graphics API and may have no effect if the game is GPU-, engine-, or server-limited.

## 6. Optional CUDA diagnostics

Install a compatible NVIDIA CUDA Toolkit and configure a separate build:

    cmake -S . -B build-cuda -A x64 -DGREENTECHUP_ENABLE_CUDA=ON
    cmake --build build-cuda --config Release

Run:

    .\build-cuda\bin\Release\GreenTechUP-Diagnostics.exe --cuda-probe

The command creates its own temporary D3D11 texture and tests CUDA registration/mapping. It **does not access GreenTech's textures**. This verifies adapter interoperability only; it is not a game accelerator.

CUDA should be connected to a game renderer only for a measured compute workload where the CUDA pass is faster and does not introduce extra copies or synchronization overhead.

## 7. Measure FPS correctly

1. Use the same location and route, resolution, graphics settings, and window mode.
2. Keep server load as comparable as possible.
3. Record a 60-second baseline.
4. Repeat the baseline three times.
5. Apply one change at a time and repeat the same three runs.
6. Compare average FPS, 1% low, 0.1% low, and frame time — not a single peak FPS value.
7. Reject changes that increase FPS but introduce stutter, input latency, or visual artifacts.

For frame-time capture, see [PresentMon](https://github.com/GameTechDev/PresentMon).

## 8. Safe Windows and NVIDIA settings

- Windows Settings → System → Display → Graphics → add the actual game executable → select High performance when using a hybrid/multi-GPU system.
- NVIDIA Control Panel → Manage 3D settings → Program Settings → select the actual game executable and verify that the discrete NVIDIA GPU is selected.
- You may test Prefer maximum performance for power management separately. It increases power use and temperature.
- Verify the monitor refresh rate.
- Temporarily disable unnecessary background recording and overlays, then compare results.
- Do not disable game protections or install untrusted DLL packages.

## 9. DLSS / MFG

DLSS Frame Generation cannot simply be enabled in an arbitrary DX9 game. DLSS MFG requires a supported NVIDIA Streamline Frame Generation integration and correct renderer input resources.

MFG Unlocker is not bundled with GreenTechUP and is never installed automatically. Its author states that it is unsupported in games with anti-cheat. Do not use it with GreenTech RolePlay without explicit permission from the game staff and verified compatibility.

## 10. What to attach to a report

- greentech-report.txt
- CPU and GPU models;
- graphics driver version;
- resolution and graphics settings;
- average FPS, 1% low, and 0.1% low before/after;
- the location used for the test.

Never include passwords, tokens, account recovery codes, or other secrets.
