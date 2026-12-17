# GreenTech compatibility investigation

## Confirmed public project context

The official GreenTech website describes the game as GTA: Criminal Russia and states that the downloadable bundle includes the game, multiplayer component, and launcher:

- Official site: https://greentech-rp.com/
- User-provided project article: https://vk.ru/@-23420054-greentech-roleplay-30

The exact client executable, architecture, active graphics device, and process-protection behavior have not yet been verified on a live installation.

## ModernCore reference

ModernCore is a Direct3D 9 to Direct3D 11.1 renderer for GTA: San Andreas 1.0 US and SA-MP. Its upstream documentation explicitly says third-party custom launchers and modified clients are untested/unsupported.

GreenTech is a custom CRMP client, so compatibility cannot be assumed even though both projects are based on the GTA: San Andreas family.

ModernCore's current source license is CC BY-NC-SA 4.0. GreenTechUP has not copied ModernCore source files in this milestone. Any future adapted source must preserve upstream attribution, non-commercial restrictions, and ShareAlike requirements.

## v0.4.0 graphics experiments

GreenTechUP now includes two real API-level tests, neither of which attaches to the game:

- **WebGPU Renderer Lab:** renders a shader-driven test surface in a separate WebView2 window. It confirms WebGPU adapter/device/pipeline execution in GreenTechUP, not in GreenTech.
- **D3D9On12 probe:** creates a private D3D9 device through the Windows D3D9On12 entry point and checks the D3D9-to-D3D12 resource mapping interface. It does not redirect the game's D3D9 calls.

No proxy DLL is installed or shipped as a game renderer replacement. DLSS/Streamline/Reflex are not integrated into the GreenTech renderer. A real game integration remains blocked on the exact live executable, active renderer, process architecture, resource/presentation path, and explicit permission from the game operator.

## Required target evidence

Before enabling a renderer bridge, collect:

1. Exact game executable path and file version.
2. Process architecture (likely x86 for a legacy GTA:SA-derived client, but this must be measured).
3. Loaded graphics modules and actual active Direct3D device.
4. Whether the client loads d3d9.dll, d3d11.dll, dxgi.dll, or a custom renderer.
5. Whether the official launcher or multiplayer component validates loaded modules / runtime DLLs.
6. Written confirmation that third-party renderer modifications are allowed by GreenTech staff.

Use:

    GreenTechUP-Diagnostics.exe --list-windows
    GreenTechUP-Diagnostics.exe --inspect-pid <PID>
    GreenTechUP-Diagnostics.exe --d3d9on12-probe

The current inspector is read-only and does not attach to process memory.

## Backend decision

- If the game uses the original D3D9/RenderWare path and its binary layout is compatible, a D3D9-to-D3D11 bridge is the relevant research direction.
- If the client already uses native D3D11, profile its existing device and command submission first. D3D11On12 is not a drop-in upgrade.
- If the client uses D3D12, evaluate native Streamline integration only if the renderer can provide correct depth, motion vectors, HUD-less color, and frame constants.
- Do not load third-party proxy DLLs or MFG Unlocker into a multiplayer client without explicit permission.

## Release policy

No renderer-replacement DLL will be published as compatible until the exact official client build passes startup, visual correctness, multiplayer stability, and rollback tests. No FPS uplift is claimed without repeatable measurements.


## Universal MFG Unlocker 1.7.3

GreenTechUP 0.3.0 includes an optional downloader for the original author-published archive. It downloads the v1.7.3 ZIP from the upstream GitHub release and verifies the official asset SHA-256 before saving it under the user's LocalAppData folder. The archive is not bundled into GreenTechUP and is not installed into the game directory.

Upstream requirements and limitations:

- The DLL is for Windows x64 games; it cannot load into a 32-bit GTA:SA-derived process.
- DLSS Multi Frame Generation requires a game that already has Streamline DLSS Frame Generation integration.
- The upstream author says MFG Unlocker is not supported in games with anti-cheat.
- GreenTech / CRMP is not currently listed in the upstream compatibility table. No CRMP-specific compatibility statement was found in the upstream documentation reviewed for this release.

A presence scan for Streamline or DLSS DLLs is only a hint. It does not prove that the engine calls the correct Streamline tags or supplies valid depth, motion vectors, and frame constants. The launcher therefore downloads and verifies the original package but does not install or rename proxy DLLs into the multiplayer client.

Upstream references:
- https://github.com/dashdogy/MFG-Unlocker
- https://github.com/dashdogy/MFG-Unlocker/blob/main/docs/compatibility.md
- https://github.com/dashdogy/MFG-Unlocker/blob/main/docs/install.md
