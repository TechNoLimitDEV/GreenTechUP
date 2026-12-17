# Changelog

All notable changes to GreenTechUP are documented here.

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
