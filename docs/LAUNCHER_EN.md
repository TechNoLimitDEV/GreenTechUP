# GreenTechUP launcher guide (English)

## Install

1. Open GitHub Releases: https://github.com/TechNoLimitDEV/GreenTechUP/releases
2. Download GreenTechUP-Setup-...-windows-x64.exe.
3. Run the installer and follow the setup wizard.
4. Start GreenTechUP from the Start menu or desktop shortcut.

The installer contains the graphical launcher and the diagnostics utility. No command prompt is required for normal use.

## First run

1. Start GreenTech through its official launcher.
2. In GreenTechUP, click Detect running game or Browse… and select the game executable.
3. Click Analyze compatibility.
4. Review the process architecture, Direct3D, and NVIDIA component report.
5. Use the official GreenTech launcher whenever it is required for server authentication. The Launch selected EXE button starts only the file selected by the user; it does not bypass the normal login flow.

## Universal MFG Unlocker 1.7.3

GreenTechUP can download the original MFG Unlocker archive from the author's official GitHub release and verify its SHA-256 checksum. The archive is saved under LocalAppData/GreenTechUP/downloads.

GreenTechUP does not install MFG Unlocker into the game directory, rename it to a proxy DLL, or modify the client automatically. This is intentional until compatibility with the exact GreenTech client build is established.

Upstream MFG Unlocker requirements:

- Windows x64 only; an x86 client cannot load its x64 DLL.
- DLSS Multi Frame Generation requires an existing in-game Streamline DLSS-G integration.
- The author does not support games with anti-cheat.
- GreenTech / CRMP is not currently listed in the upstream compatibility table.

Official references:
- MFG Unlocker v1.7.3: https://github.com/dashdogy/MFG-Unlocker/releases/tag/v1.7.3
- Installation guide: https://github.com/dashdogy/MFG-Unlocker/blob/main/docs/install.md
- Game compatibility: https://github.com/dashdogy/MFG-Unlocker/blob/main/docs/compatibility.md

Finding d3d11.dll, dxgi.dll, or DLSS-related files beside the game does not prove that the game uses that graphics path. The scanner reports file and accessible module presence; it does not certify Frame Generation support.

## Safety

- Do not disable or bypass anti-cheat.
- Do not replace game DLLs unless you understand their role.
- Do not install MFG Unlocker into the multiplayer client without written permission from GreenTech staff and confirmation that no incompatible anti-cheat is present.
- Back up the client before any permitted experiment.
- FPS gains are not guaranteed. Benchmark the same scene, resolution, settings, and test duration.

## Uninstall

Open Windows Settings → Apps → Installed apps, select GreenTechUP, and uninstall it. User downloads under LocalAppData/GreenTechUP are separate and can be deleted manually.
