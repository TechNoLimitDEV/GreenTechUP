# Architecture

## Product scope

GreenTechUP is a native Windows diagnostics and renderer-research project for GreenTech RolePlay (GTA: Criminal Russia / CRMP).

The official GreenTech website confirms that its game bundle includes the game, multiplayer component, and launcher. The exact installed executable and active graphics device still need to be identified.

## Current 0.4.0 components

### WebGPU Renderer Lab (0.4.0)

The WPF launcher hosts Microsoft Edge WebView2 and serves the bundled lab page through a local virtual HTTPS host. The page requests a WebGPU adapter and device, creates a WGSL shader module and render pipeline, writes a per-frame uniform buffer, and submits draw commands to the WebGPU queue. It reports adapter information and lab-surface frame rate.

This is a real GPU rendering path inside the desktop application, but it is an isolated test surface. It does not access GreenTech's process, swap chain, depth buffer, motion vectors, or scene resources. WebGPU availability depends on the installed WebView2 Runtime and graphics driver.

### D3D9On12 private-device probe (0.4.0)

The `--d3d9on12-probe` command loads the Windows system `d3d9.dll` from System32 and resolves `Direct3DCreate9On12`. It creates a private hidden D3D9 device, queries `IDirect3DDevice9On12`, retrieves the underlying `ID3D12Device`, renders a test triangle, and attempts to unwrap the private D3D9 back buffer as an `ID3D12Resource` using a D3D12 command queue.

This verifies whether the OS mapping/interoperability path works on the machine. It is not a D3D9 proxy, does not hook the game, does not redirect the live game's device, and does not prove GreenTech compatibility. The game would have to create its D3D9 device through the On12 entry point or be ported deliberately by its renderer owner.

### Window discovery

Enumerates visible top-level windows and reports window title, HWND, PID, and executable path where Windows allows access.

### Process inspection

The --inspect-pid command reports process architecture and loaded graphics-related modules:

- D3D9 / D3DX9
- D3D11 / DXGI / D3D11On12
- D3D12
- CUDA runtime/driver
- NVIDIA Streamline / DLSS
- SA-MP / CRMP-related modules

This is read-only. A loaded module is not proof that it is the active renderer.

### Temporary scheduling profile

The --boost-pid command raises a selected process to ABOVE_NORMAL_PRIORITY_CLASS until the user presses Enter, then restores the original priority. It does not modify graphics state, process memory, or game files. It is a scheduling experiment, not a guaranteed FPS optimization.

### D3D11On12 diagnostic

The existing probe checks whether a hardware adapter can create D3D12 and D3D11On12 devices. It does not create a device inside GreenTech and does not redirect an existing D3D11 device.

Microsoft describes D3D11On12 as a mapping/interoperability layer. It requires the application to create a D3D12 device/queue and pass them to D3D11On12CreateDevice. It has CPU and memory overhead and should not be treated as a generic performance switch.

### Optional CUDA / D3D11 diagnostic

When configured with GREENTECHUP_ENABLE_CUDA=ON, --cuda-probe creates a private D3D11 texture and verifies CUDA registration and mapping on a matching NVIDIA adapter. It does not access the game's swap chain or back buffer.

## Renderer research direction

ModernCore is a useful reference because it bridges the legacy GTA: San Andreas D3D9/RenderWare renderer to D3D11.1. Its code is specific to GTA:SA 1.0 US and SA-MP, and its upstream documentation marks custom clients as untested.

GreenTech is a custom CRMP client. A renderer port therefore requires target-specific validation before code can be safely loaded.

### If the target is D3D9

The research target is a native D3D9-to-D3D11 bridge:

1. Identify the exact D3D9 device creation and presentation path.
2. Confirm executable architecture and the client binary layout.
3. Confirm that a bridge can preserve RenderWare state, resources, shaders, and presentation semantics.
4. Keep the stock D3D9 path available as a fallback.
5. Validate multiplayer, HUD, custom models, vehicle rendering, shadows, and device reset behavior.

A generic Direct3DCreate9 hook alone is not a renderer. Correctly translating the full D3D9 device contract is substantial engine work.

### If the target is already D3D11

Do not wrap it in D3D11On12 by default. Profile the current device, swap chain, driver overhead, CPU submission, and GPU work first. Consider native D3D12 only if the application can create and own the D3D12 device/queue and the bridge preserves all required resource and synchronization semantics.

## NVIDIA Frame Generation

DLSS Frame Generation must be integrated into the renderer. The engine needs to supply correct depth, motion vectors, frame constants, and UI-related buffers before presentation. A proxy DLL cannot reconstruct all those inputs reliably for an arbitrary legacy renderer.

MFG Unlocker is an optional third-party project and is not bundled or automatically loaded. Its upstream documentation requires an existing Streamline DLSS FG integration for DLSS MFG and says it is unsupported in games with anti-cheat. See docs/NVIDIA.md.

## Performance acceptance criteria

Every backend change must be compared with an unchanged baseline using:

- Average FPS and frame time.
- 1% low and 0.1% low.
- CPU and GPU frame time.
- Present mode and frame pacing.
- GPU utilization and VRAM.
- Repeated runs at the same location, resolution, settings, and comparable server load.

A backend is accepted only if it improves a documented workload without visual corruption, crashes, multiplayer instability, or unacceptable input latency.

## Safety and reversibility

- No anti-cheat bypass or hidden process injection.
- No automatic replacement of game DLLs.
- No permanent changes to the game installation.
- Any future renderer module must be opt-in and have a tested stock-renderer rollback path.
- No compatibility or FPS claim before target-specific testing.
