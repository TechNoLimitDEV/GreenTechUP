# Roadmap

The roadmap is evidence-driven. Milestones may change after the target executable and renderer are identified.

## Phase 0 — Repository foundation

- [x] Establish bilingual documentation.
- [x] Add CMake / MSVC x64 build.
- [x] Add DXGI and D3D11On12 capability diagnostics.
- [x] Add Windows CI and tag-based release packaging.
- [x] Add read-only visible-window and executable-path discovery.
- [ ] Confirm the target GreenTech executable, version, and architecture.

## Phase 1 — Target discovery

- [ ] Identify the exact GreenTech process and window.
- [ ] Confirm whether the target is x64 or x86.
- [ ] Determine how it creates its D3D11 device and DXGI swap chain.
- [ ] Record its engine/runtime and supported integration points.
- [ ] Establish a reproducible baseline benchmark.

## Phase 2 — Safe native integration

- [ ] Select a documented, reversible native runtime loading method.
- [ ] Add process/window discovery and explicit target confirmation.
- [ ] Add runtime lifecycle, diagnostics, and crash-safe fallback.
- [ ] Verify compatibility with the target's process protections and rules.

## Phase 3 — Graphics backend prototype

- [ ] Prototype D3D11 device-creation interception.
- [ ] Evaluate D3D11On12 device and swap-chain integration.
- [ ] Validate resource wrapping, synchronization, resize, and device loss.
- [ ] Retain native D3D11 fallback.
- [ ] Compare visual correctness and frame-time results.

## Phase 4 — Optimization and optional effects

- [ ] Profile CPU submission and GPU workload.
- [ ] Implement only optimizations supported by profiling evidence.
- [ ] Evaluate optional WebGPU compute/effects only if resource sharing is viable.
- [ ] Add automated and manual benchmark reports.

## Phase 5 — Stable releases

- [ ] Compatibility matrix for supported Windows builds, GPUs, and drivers.
- [ ] Reproducible release builds and SHA-256 checksums.
- [ ] Release notes and rollback instructions.
- [ ] Publish a stable release only after target-specific validation.
