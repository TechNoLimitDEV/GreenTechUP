# Architecture

## Scope

GreenTechUP is being developed as a native Windows project. The current milestone is a standalone capability diagnostic. Process attachment and renderer interception are intentionally disabled until the target executable and graphics initialization sequence are known.

## Planned components

### Launcher

Responsibilities:

- Discover the target window and process using documented Windows APIs.
- Display the selected process identity and executable path.
- Verify architecture, permissions, and supported Windows version.
- Start or attach the runtime only after explicit user action.
- Provide a clean detach / shutdown path where the integration design permits it.

### Native runtime

The intended runtime is a native Windows module. It is not an ASI plugin and does not require an ASI loader.

The exact loading method must be selected after confirming the target's process protections and compatibility requirements. A native DLL alone does not make arbitrary process attachment safe or universal.

### Window and process discovery

The current read-only command enumerates visible top-level windows and reports the window title, HWND, process ID, and executable path when Windows grants query access. It is intended to identify the exact GreenTech target before any runtime attachment is designed. It does not open the process for memory access or change its state.

### Graphics diagnostics

The current executable enumerates DXGI adapters and checks:

1. Whether a D3D12 device can be created on an adapter.
2. Whether a direct D3D12 command queue can be created.
3. Whether D3D11On12CreateDevice can expose a D3D11 device over that D3D12 device and queue.
4. Whether the resulting device exposes ID3D11On12Device.

This test confirms API availability only. It does not attach to GreenTech or establish a performance improvement.

### D3D11On12 compatibility bridge

Potential integration flow:

1. Observe or intercept the target's D3D11 device creation before the application commits to its device.
2. Create the D3D12 device and direct command queue on the selected adapter.
3. Create the D3D11On12 device using that D3D12 device and queue.
4. Integrate DXGI swap-chain creation with the correct D3D12 command queue.
5. Wrap resources and implement acquire/release synchronization correctly.
6. Handle resize, fullscreen transitions, device removal, and application shutdown.
7. Fall back to the application's original D3D11 path if any stage fails.

The above is a research plan, not an implemented feature. Some applications make assumptions about device identity, DXGI interfaces, formats, threading, or resource ownership that a generic bridge cannot satisfy.

## Why WebGPU is not the first backend

WebGPU has its own API and resource model. It cannot transparently consume arbitrary D3D11 device calls or command lists. A WebGPU component may later be useful for isolated compute or post-processing, but only after a supported resource-sharing design is proven.

## Performance methodology

Every optimization must be measured against an unchanged baseline:

- Average frame time and FPS.
- 1% low and 0.1% low frame rates.
- CPU frame time and GPU frame time.
- Present mode, queue depth, and frame pacing.
- GPU utilization, VRAM use, and CPU thread utilization.
- Repeated runs at the same resolution, scene, settings, and driver version.

A translated backend is accepted only if it improves a documented target workload without visual corruption, instability, or unacceptable latency. An FPS increase is never assumed from the API name alone.

## Safety and compatibility

- Do not bypass anti-cheat or process-protection mechanisms.
- Do not patch unrelated processes.
- Keep the original graphics path available.
- Avoid persistent changes to the target installation.
- Log the selected process, adapter, backend, and fallback reason.
- Make runtime attachment opt-in and reversible.
