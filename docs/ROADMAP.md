# Roadmap

The roadmap is evidence-driven. The GreenTech client is a custom CRMP build, so target-specific evidence comes before a renderer replacement.

## Phase 0 — Repository foundation

- [x] Bilingual documentation and Windows x64 CMake build.
- [x] DXGI / D3D11On12 capability diagnostic.
- [x] Read-only window discovery.
- [x] Process architecture and graphics-module inspection.
- [x] Temporary reversible ABOVE_NORMAL process-priority experiment.
- [x] Optional CUDA / D3D11 interop diagnostic.
- [x] Startup and measurement instructions in Russian and English.

## Phase 1 — Confirm the real client

The v0.4.0 API labs do not complete this phase. They run outside the game and must not be treated as evidence that GreenTech itself uses WebGPU or D3D9On12.


- [ ] Obtain --list-windows output from a live GreenTech session.
- [ ] Obtain --inspect-pid <PID> output.
- [ ] Confirm executable file version and x86/x64 architecture.
- [ ] Determine the actual active renderer (D3D9, D3D11, or other).
- [ ] Confirm whether the official client permits third-party runtime modules.
- [ ] Ask GreenTech staff whether renderer modifications and external DLLs are permitted.

## Phase 2 — Renderer compatibility prototype

- [ ] Select the backend based on the verified active renderer.
- [ ] If D3D9: evaluate a renderer-only D3D9-to-D3D11 bridge against the exact CRMP client.
- [ ] If D3D11: profile device creation, DXGI swap chain, Present, CPU submission, and GPU execution before considering a D3D12 backend.
- [ ] Implement an explicit native runtime lifecycle only after compatibility and permission checks.
- [ ] Keep a tested stock-renderer rollback path.
- [ ] Validate HUD, custom assets, shadows, resize, Alt+Tab, device loss, and multiplayer stability.

## Phase 3 — Measured optimizations

- [ ] Add frame-time capture and repeatable benchmark reports.
- [ ] Optimize CPU submission only where profiling shows a bottleneck.
- [ ] Evaluate GPU-driven batching and occlusion only with correct scene/resource access.
- [ ] Evaluate CUDA interop for isolated compute passes only when measured faster than D3D shaders.
- [ ] Add regression tests for visual correctness and frame pacing.

## Phase 4 — NVIDIA features

- [ ] Confirm whether the renderer can provide Streamline's required inputs.
- [ ] Evaluate native Streamline integration only if the renderer is under project control.
- [ ] Evaluate third-party MFG tooling only with explicit GreenTech permission and no anti-cheat conflict.
- [ ] Publish a compatibility matrix by client build, GPU, driver, and API.

## Phase 5 — Stable releases

- [ ] Reproducible builds and SHA-256 checksums.
- [ ] Tested install/uninstall and stock-renderer rollback.
- [ ] Documented benchmark methodology and measured results.
- [ ] Publish a renderer-enabled release only after target-specific validation.
