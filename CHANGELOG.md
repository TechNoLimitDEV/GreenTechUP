# Changelog

All notable changes to GreenTechUP are documented here.

## [0.4.0] — WebGPU Renderer Lab and D3D9On12 probe

### Added
- WPF WebGPU Renderer Lab using Microsoft Edge WebView2 1.0.4402.50 and a real WebGPU adapter/device/render pipeline.
- WGSL animated triangle test surface with adapter information, enabled features, and lab frame-rate display.
- Native D3D9On12 probe using the Windows system D3D9 runtime; creates a private D3D9 device, queries IDirect3DDevice9On12, retrieves ID3D12Device, renders a test primitive, and attempts back-buffer unwrapping.
- Launcher buttons for the WebGPU lab and D3D9On12 diagnostics.
- Updated CI/release packaging to include WebGPU assets and the v0.4.0 version metadata.
- Migrated the WPF launcher and GitHub Actions to .NET 10 LTS.

### Scope and safety
- WebGPU runs in a separate GreenTechUP test window; it is not connected to the GreenTech game swap chain.
- D3D9On12 probe creates a private test device and does not attach to the game process, install a proxy, or replace the game renderer.
- DLSS / Streamline / Reflex are not integrated into the GreenTech renderer in this release.
- No game compatibility or FPS uplift is claimed without testing the exact client and obtaining permission for any future runtime modification.


## [0.3.0] — Desktop launcher and verified MFG download

### Added
- Self-contained Windows x64 WPF desktop launcher with game EXE selection, process detection, compatibility scan, guide links, and launch/open-folder actions.
- One-click download of the original Universal MFG Unlocker v1.7.3 archive with SHA-256 verification against the upstream GitHub release asset.
- Inno Setup installer definition with Start menu and optional desktop shortcuts.
- Release workflow that builds a setup EXE, portable ZIP, and SHA256SUMS.txt when a version tag is pushed.
- Russian and English launcher guides.

### Safety and compatibility
- MFG Unlocker is downloaded from upstream and is not redistributed inside GreenTechUP.
- The launcher does not install, rename, or inject proxy DLLs into the multiplayer client.
- The compatibility scan reports x86/x64 and file/module presence, but does not claim that Streamline is actively integrated.
- No FPS uplift or GreenTech / CRMP MFG compatibility is claimed without testing the exact client.


## [0.2.0] — Experimental diagnostics

### Added
- Read-only process inspection: executable path, architecture, and graphics-related modules.
- Temporary ABOVE_NORMAL process-priority experiment with restoration on Enter.
- Optional CUDA / D3D11 texture interoperability diagnostic.
- Russian and English startup, compatibility, NVIDIA, and benchmarking documentation.
- GreenTech RolePlay / CRMP-specific compatibility investigation.

### Changed
- Updated the project direction from generic D3D11On12 assumptions to target verification and a possible D3D9-to-D3D11 renderer path.
- D3D11On12 is now an explicit diagnostic command, not the default execution path.

### Important limitations
- No GreenTech process attachment, renderer replacement, or DLL injection is implemented.
- CUDA probe tests a private texture, not GreenTech's game back buffer.
- No DLSS Frame Generation integration or FPS uplift is claimed.
