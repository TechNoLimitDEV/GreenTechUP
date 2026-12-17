# GreenTechUP

<div align="center">

**A native Windows graphics-performance research toolkit for GreenTech**

[![CI](https://github.com/TechNoLimitDEV/GreenTechUP/actions/workflows/ci.yml/badge.svg)](https://github.com/TechNoLimitDEV/GreenTechUP/actions/workflows/ci.yml)
[![Latest Release](https://img.shields.io/github/v/release/TechNoLimitDEV/GreenTechUP?display_name=tag)](https://github.com/TechNoLimitDEV/GreenTechUP/releases)
[![License](https://img.shields.io/badge/license-pending-lightgrey)](./docs/LICENSING.md)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%2F11-0078D6?logo=windows)](https://www.microsoft.com/windows)
[![Language](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus)](https://isocpp.org/)

[English](./README.md) · [Русский](./README_RU.md) · [Architecture](./docs/ARCHITECTURE.md) · [Roadmap](./docs/ROADMAP.md)

![GreenTechUP banner](./assets/greentechup-banner.svg)

</div>

---

## Overview

GreenTechUP is an experimental Windows graphics-performance project focused on investigating a native, non-ASI integration path for the GreenTech application.

The long-term goal is to provide a small launcher and an in-process native runtime that can inspect the target graphics device, measure frame timings, and — where the target application and its renderer make it technically possible — evaluate a Direct3D 11-on-Direct3D 12 backend.

**This repository is currently at the foundation / hardware-diagnostics stage.** The current code probes graphics capabilities; it does not yet attach to GreenTech, replace its renderer, or promise an FPS increase. Renderer interception will only be implemented after the target executable and its graphics initialization path are confirmed.

## Design goals

- **No ASI dependency.** The intended integration is a native Windows runtime, not an ASI plugin and not an ASI loader.
- **Measure before optimizing.** Record CPU/GPU frame times, frame pacing, adapter capabilities, and present behavior before making performance claims.
- **Native DX11 compatibility first.** Preserve a safe Direct3D 11 fallback whenever a translated path is unavailable or unstable.
- **Evaluate D3D11On12.** Test Microsoft's D3D11-on-12 interop path as a possible backend. It is not a universal switch and requires interception or cooperation at device/swap-chain creation.
- **WebGPU is optional.** WebGPU may be evaluated for isolated compute or post-processing features; it is not a drop-in translator for arbitrary Direct3D 11 command streams.
- **Fail safely.** If initialization, device creation, or resource interop fails, the target must remain on its original rendering path.
- **Transparent and reversible.** No hidden persistence, anti-cheat bypass, or unrelated process modification.

## Current status

| Component | Status |
| --- | --- |
| Repository structure and bilingual documentation | Complete |
| Windows / DX12 adapter diagnostics | Initial implementation |
| D3D11On12 capability probe | Initial implementation |
| GreenTech process/window discovery | Implemented (read-only) |
| Native runtime attachment (without ASI) | Planned — target details required |
| DX11 device and swap-chain interception | Not implemented |
| D3D11On12 renderer bridge | Research / prototype stage |
| WebGPU compute or effects integration | Optional research |
| FPS and frame-time benchmark suite | Planned |
| Signed, reproducible release packages | Planned |

## Technical direction

### 1. Native Windows integration

The intended user experience is a GreenTechUP launcher that can identify the GreenTech process and load a native runtime through a documented, reversible Windows integration path. This avoids an ASI-specific plugin contract.

The exact attachment mechanism depends on the target executable, process protections, and how GreenTech creates its D3D11 device and DXGI swap chain. No universal injector is assumed.

### 2. Direct3D 11 over Direct3D 12

Microsoft's D3D11On12CreateDevice API can expose a D3D11 device backed by a D3D12 device and command queue. This is a possible foundation for a compatibility bridge, but it does not automatically convert an already-running D3D11 application.

A transparent implementation must correctly handle device creation, DXGI swap-chain ownership, resource wrapping, synchronization, resize/device-loss events, and application-specific assumptions. It must retain a native-D3D11 fallback.

### 3. WebGPU

WebGPU is not used as a pretend DX11-to-DX12 switch. It has a different resource, command, and synchronization model. If useful, it can be introduced later for isolated effects or compute work with explicit resource sharing and measured overhead.

## Build

### Requirements

- Windows 10 version 1809 or later, or Windows 11
- Visual Studio 2022 with the **Desktop development with C++** workload
- Windows 10/11 SDK
- CMake 3.25 or later

### Configure and build

    cmake -S . -B build -A x64
    cmake --build build --config Release

The diagnostics executable is produced under **build/bin/Release/** (or the equivalent configuration output directory).

### Diagnostic commands

    GreenTechUP.exe --help
    GreenTechUP.exe --version
    GreenTechUP.exe --list-windows

The window listing is read-only. It prints visible window titles, HWND values, process IDs, and executable paths where Windows permissions allow access. It does not inject into or modify any process.

## Releases

Stable builds will be published on the [GitHub Releases](https://github.com/TechNoLimitDEV/GreenTechUP/releases) page. Development builds and CI status are available under [GitHub Actions](https://github.com/TechNoLimitDEV/GreenTechUP/actions).

Do not use an experimental build with software whose rules prohibit runtime modification. GreenTechUP does not attempt to bypass anti-cheat or process-protection systems.

## Reference project

[ModernCore](https://github.com/xKumorio/ModernCore) was reviewed as an architectural reference. It is a GTA: San Andreas-specific DX9-to-D3D11.1 project, not a generic DX11-to-DX12 bridge. GreenTechUP does not copy its source files at this stage. See [third-party notices](./THIRD_PARTY_NOTICES.md) and [licensing notes](./docs/LICENSING.md).

## Contributing

Bug reports, reproducible benchmark results, and compatibility information are welcome. Please read [CONTRIBUTING.md](./CONTRIBUTING.md) before opening a pull request.

## Disclaimer

GreenTechUP is an independent community project and is not affiliated with or endorsed by the GreenTech application developer, Microsoft, or the ModernCore author. Graphics API translation can reduce, preserve, or increase frame time depending on the application, GPU, driver, and workload. No FPS improvement is guaranteed.

---

<div align="center">

**GreenTechUP · Windows graphics research**

[Issues](https://github.com/TechNoLimitDEV/GreenTechUP/issues) · [Discussions](https://github.com/TechNoLimitDEV/GreenTechUP/discussions) · [Releases](https://github.com/TechNoLimitDEV/GreenTechUP/releases)

</div>
