# Changelog

All notable changes to GreenTechUP are documented here.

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
