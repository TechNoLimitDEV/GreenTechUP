# Third-party notices

## ModernCore

- Project: https://github.com/xKumorio/ModernCore
- Author / repository owner: xKumorio
- License stated by the project: CC BY-NC-SA 4.0
- Use in GreenTechUP: reviewed as a technical and architectural reference only; no ModernCore source files are copied in the current repository foundation.

ModernCore is a GTA: San Andreas-specific project that bridges Direct3D 9 to Direct3D 11.1. It is not a generic Direct3D 11-to-Direct3D 12 implementation.

GreenTechUP is an independent project and is not affiliated with or endorsed by the ModernCore author.


## Universal MFG Unlocker v1.7.3 (optional external download)

- Project: https://github.com/dashdogy/MFG-Unlocker
- Upstream release: https://github.com/dashdogy/MFG-Unlocker/releases/tag/v1.7.3
- Upstream source code license: MIT.
- Distribution in GreenTechUP: the MFG Unlocker binary is not bundled or redistributed. The launcher downloads the original release archive directly from the upstream GitHub release and verifies its published SHA-256 digest.
- Third-party notice: the upstream binary embeds XeSS Frame Generation program data derived from Intel's XeSS SDK. The upstream author states that this data is not covered by the MFG Unlocker MIT license and remains subject to Intel's license terms. See the upstream NOTICE.md.

GreenTechUP is not affiliated with or endorsed by the MFG Unlocker author, NVIDIA, or Intel.


## Microsoft WebView2 SDK and Runtime (v0.4.0)

- NuGet package: https://www.nuget.org/packages/Microsoft.Web.WebView2/1.0.4402.50
- Publisher: Microsoft.
- Use in GreenTechUP: the WPF launcher uses the WebView2 SDK to host the separate WebGPU Renderer Lab.
- Runtime: the Microsoft Edge WebView2 Evergreen Runtime is a system prerequisite and is not redistributed inside the GreenTechUP installer. Install it from https://developer.microsoft.com/microsoft-edge/webview2/.
- The WebView2 SDK and Runtime remain subject to Microsoft's applicable license terms.

## SDL 3.2.28

GreenTechUP-Capture uses the [SDL3 VC development package](https://github.com/libsdl-org/SDL/releases/tag/release-3.2.28). The Windows distribution includes SDL3.dll and the upstream zlib license in SDL3-LICENSE.txt.
