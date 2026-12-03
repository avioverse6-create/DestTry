# 03:33 — Technical Architecture (prototype)

## Selected starting stack
- Android application shell: Kotlin + Android SDK.
- Native gameplay/rendering core: C++20 via Android NDK and JNI.
- Rendering API: OpenGL ES 3.0, with a capability fallback to OpenGL ES 2.0 only if device support requires it.
- Build system: Gradle + CMake.
- Asset target formats: glTF 2.0 / GLB for static and animated 3D assets; KTX2 or Android-supported compressed textures where the import pipeline supports them.
- Target ABI: arm64-v8a first; add other ABIs only after the first device build works.

This is a native C++ rendering foundation, not a prebuilt game engine. The Android shell handles lifecycle, permissions and touch-surface ownership; gameplay systems remain in C++.

## Runtime modules
1. Android lifecycle and surface bridge.
2. Renderer: camera, materials, meshes, lighting and post-processing.
3. Scene/asset layer: glTF loading, texture upload, LOD and resource lifetime.
4. Input: virtual joystick, look region and contextual interaction.
5. Player: first-person camera, movement, collision and interaction.
6. Audio: positional ambience, footsteps, heartbeat and threat cues.
7. Inventory and item interaction.
8. Horror director: scripted sequence states, monster proximity and VHS intensity.
9. Save/settings: graphics presets, sensitivity, volume and accessibility options.

## Rendering plan
- Begin with a deterministic test scene and a stable frame loop.
- Add a first-person camera and touch controls before importing the full house.
- Use PBR materials, baked static lighting and a small number of dynamic lights.
- Flashlight: one controlled dynamic light with a bounded shadow/lighting cost.
- VHS: shader-based post-processing (scanlines, grain, tracking noise, chromatic aberration and brief image displacement). Never create real frame stalls.
- Reflections: use authored mirror views / render-to-texture only for selected mirrors; do not enable expensive real-time reflections everywhere.
- Fog and color grading should be scalable by graphics preset.

## Android performance budget
- Initial baseline: target consistent 30 FPS on supported mid-range devices; optional 60 FPS on devices that sustain it.
- Profile CPU and GPU separately. Measure frame time, memory, thermal throttling and long-session stability.
- Use mesh LODs, frustum culling, compressed textures, mipmaps, baked lighting, pooled effects and bounded audio voices.
- Use Low / Medium / High presets to scale render resolution, shadows, post-processing and texture quality.
- No visual effect may intentionally stall the render thread.

## First vertical slice
A single bedroom scene with:
- Android launch and lifecycle handling.
- First-person wake-up camera sequence (initially a simple scripted camera animation).
- Touch look and compact translucent joystick.
- Alarm clock displaying 03:33 and interact prompt.
- Water bottle interaction.
- Exit door and short corridor.
- Configurable VHS overlay shader.
- Debug overlay for FPS/frame time and memory where available.

Only after this slice is stable should the project import the full house, bathroom mirror sequence, inventory and monsters.

## Risks / decisions to validate
- Android device compatibility and NDK/Gradle versions must be verified by a real CI build.
- The repository currently contains design documentation only; there is no existing game engine, renderer, model library or APK.
- A production-quality 3D horror game is a substantial project. Do not claim assets, features or builds are complete until they are integrated and tested.
