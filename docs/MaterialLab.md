# Drift Material Lab

The standalone lab is based on 9eb6139. It runs independently of the desktop app. The local desktop preview now also uses its shader on selected Liquid glass surfaces. No installation or registration is needed. Choose the executable for your processor. The lab has no sign-in task, updater or settings writer. Adjustments are per material and last for the session.

## Explore

- Press **G** for the measured zero-blur grid test. This resets the Liquid glass preset, selects Full quality and disables blur. Compare the vertical lines where they enter the upper rim. Both panels have the same lighting. Only the right one applies lens displacement and dispersion.
- Choose **Moving** for animation and **Space** to pause or resume. Right-click an individual slider to restore its preset value. **Reset** restores the current material.
- Choose **Live desktop** and confirm to sample the monitor behind the preview. Keep the entire preview on one display. **Esc**, moving the window, minimizing it or selecting a generated scene stops capture. On a second monitor, reposition the window first and opt in again. Left and right then show their respective physical desktop regions. Use generated scenes for matched comparisons.
- **Lite** skips capture, blur, displacement and dispersion. **Balanced** keeps refraction, caps blur taps and omits dispersion. **Full** enables all optics. Animated scenes target roughly 10, 20 and 30 frames per second respectively. Software adapters start in Lite. Repeated slow presents lower quality. Device removal requires restarting the lab.

## Renderer audit

Drift.cpp creates a BGRA D3D11 device, Direct2D, DirectWrite and DirectComposition. The normal Layer path draws into a DirectComposition surface. Paint::glass draws fills, gradients and outlines. Host.h manages separate Frost windows. RoundGlass.h clips a Windows Composition host backdrop to the dock. The existing blur control changes visual opacity in that path.

A [host backdrop](https://learn.microsoft.com/en-us/uwp/api/windows.ui.composition.compositor.createhostbackdropbrush) samples behind the window inside the compositor. It does not grant the app a D3D11 shader resource view. A Direct2D displacement effect can warp a supplied image, but it still needs that image. DirectComposition surface drawing alone does not expose the pixels from other applications. The normal OS brush remains a low-cost fallback for the released UI. Arbitrary HLSL is run on Drift's own device.

The lab compiles the same initGraphics, Paint and DirectWrite paths as the application under DRIFT_MATERIAL_LAB. The new reusable Renderer in source/materials uses a separate DXGI target. The lab uses a DXGI swap chain. The desktop app uses a transparent DirectComposition surface behind its existing foreground visual. Its main bar, dock, launcher, Settings and popup panels share one capture source per active display. Other windows retain the earlier materials.

1. Renderer::prepare takes a generated background or a GPU texture populated by the caller. A two-pass weighted blur uses a distinct physical sampling radius. Static backgrounds and intermediate blur results are reused. The input, intermediate and output have separate storage to avoid feedback.
2. Renderer::draw restricts rasterization to a panel and its shadow margin. A rounded rectangle signed distance gives the surface normal without a normal-map texture. A shallow crown tilts the normal along each side. A curved edge profile and Snell-inspired transmission with effective index 1.47 change the UV lookup. The interior is planar. This is a screen-space approximation with no information about hidden objects or scene depth.
3. Dispersion offsets the red and blue samples. Directional highlights, corner weighting, Fresnel and a small caustic contribution use the same shape. Final Direct2D text and icons are outside the shader. A dark central backing keeps the sample legible.
4. All shaders, a constant buffer, sampler, rasterizer and brushes are reused. Static scenes have no animation timer. D3D resources resize with the preview. Live capture uses two GPU frames. The test harness alone reads synthetic render targets for PNGs and pixel measurements.

## Privacy and cost

[Windows Graphics Capture](https://learn.microsoft.com/en-us/windows/win32/api/windows.graphics.capture.interop/nf-windows-graphics-capture-interop-igraphicscaptureiteminterop-createformonitor) produces a monitor frame. The lab copies only the preview rectangle into its optics textures on the GPU. The OS can show a capture indicator. Even a small panel incurs monitor capture cost. The monitor API was chosen over [DXGI duplication](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_2/nf-dxgi1_2-idxgioutput1-duplicateoutput), which requires a matching adapter and separate outputs.

The lab requires [WDA_EXCLUDEFROMCAPTURE](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowdisplayaffinity) on its own window, verifies it before copying and stops on failure. The exclusion stays in effect for the remainder of that lab window's lifetime. It is a feedback precaution, not a security boundary. Protected windows may appear blank. The lab has no desktop export, recording or network path. Live pixels stay in transient GPU resources. Switching away releases capture and clears the working textures.

These results cover one preview on one monitor at a time. Multi-adapter handoff, mixed-DPI physical displays, HDR, games and ARM64 hardware are unverified. The renderer uses SDR BGRA8 and an approximate display-space color model. Pixel controls scale with the preview. Profile sustained capture on target displays before a wider rollout. Desktop capture is off by default on new installations.

## Controls

| Control | Range and meaning |
| --- | --- |
| Opacity | 0–100% tinted layer over the refracted image. Surface reflections are independent. |
| Background blur | 0–60 px sampling radius in each axis |
| Refraction | 0–30 px nominal displacement |
| Lens thickness | 0–40 px depth of the transition from rim to flat center |
| Edge curvature | 0–100% shape of the edge profile and crown |
| Saturation and luminosity | 0–200% each, applied before the tint |
| Specular and reflection width | 0–100% highlight intensity and 0–8 px rim width |
| Dispersion and noise | 0–3 px spectral separation and 0–3% grain |
| Shadow softness and corner radius | 0–64 px and 0–48 px |
| Fresnel, caustic and light angle | 0–100% each and 0–360° |
| Tint | Windows color picker |

Matte is opaque, with only shadow and radius adjustable. Satin adds broad directional lighting. Frosted, Smoked, Liquid and Clear share optical controls with independent defaults. Inapplicable sliders are disabled.

## Validation on x64

The grid with blur disabled moved a line from x = 136 to 130 at row 110. At row 158 the difference was one pixel. The maximum foreground-region RGB channel difference was 1/255. Each of 16 slider perturbations and the tint change affected rendered pixels. An interactive development test placed two alternating color fields behind the excluded window and checked both using GPU occlusion counts. Both passed. Only pass counts were logged.

| Mode | Median GPU timeline | Median batch wall time |
| --- | ---: | ---: |
| Lite | 0.226 ms | 0.258 ms |
| Balanced | 0.228 ms | 0.254 ms |
| Full | 0.177 ms | 0.294 ms |

Five batches per quality, 180 moving frames per batch at 1120 × 448 on AMD 1002:73df. Each batch used six warm-up frames. Timings include generated imagery, two panels and foreground rendering. They exclude capture, window presentation, PNG encoding and startup compilation. GPU clocks, scheduling and the fixed test order affect these small differences. They do not establish a speed ranking or predict game performance.

## Reproduce in the checkout

Prepare the standard toolchain once using the build instructions in CONTRIBUTING.md. From the repository root run the following in PowerShell.

```powershell
./tools/Build-MaterialLab.ps1 -Arch x64
./tools/Build-MaterialLab.ps1 -Arch arm64
Push-Location build/materials
try {
    $test = Start-Process ./Drift-MaterialLab-x64.exe -ArgumentList '--validate' -Wait -PassThru
    if ($test.ExitCode) { throw 'Check lab-errors.txt' }
    Get-Content metrics.txt
    node ../../tools/Pack-Motion.cjs .
} finally { Pop-Location }
```

The optional animation packer requires Node 22.2 or later. Validation writes only synthetic files into the working directory. Run the native lab with `--test-monitor` and confirm to repeat the separate live check. Use the ARM64 binary on ARM64. The lab build is unsigned and local.
