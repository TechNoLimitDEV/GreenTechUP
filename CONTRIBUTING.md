# Contributing to GreenTechUP

Thank you for helping improve GreenTechUP. At this stage, reproducible diagnostics, build fixes, documentation improvements, and compatibility research are especially valuable.

## Before opening an issue

- Search existing issues for duplicates.
- Include the GreenTechUP version or commit SHA.
- Include Windows build, GPU model, driver version, and relevant CPU details.
- Provide exact reproduction steps and sanitized logs.
- Do not publish credentials, personal data, or private application files.

## Development environment

- Windows 10 / Windows 11
- Visual Studio 2022 with Desktop development with C++
- Windows SDK
- CMake 3.25+

Configure and build:

    cmake -S . -B build -A x64
    cmake --build build --config Release

## Code guidelines

- Use C++20 and RAII for COM interfaces and Windows handles.
- Prefer WRL ComPtr for COM object ownership.
- Check every HRESULT returned by graphics APIs.
- Keep the native D3D11 fallback intact.
- Avoid work on the Present path unless it is measured and necessary.
- Do not add hard-coded process offsets or undocumented patches without a documented compatibility case.
- Add comments for synchronization, resource ownership, and device-loss handling.
- Do not claim an FPS gain without reproducible before/after measurements.

## Pull requests

Keep each PR focused. Describe the design, compatibility impact, tests performed, and any third-party code or dependencies introduced. CI must pass before a change is considered ready.
