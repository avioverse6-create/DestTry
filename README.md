# 03:33

A first-person Dreamcore / Weirdcore / VHS psychological survival horror game for Android.

The game takes place inside one interconnected, initially ordinary house. The player wakes at 03:33, encounters impossible reflections, restores the power, and must survive entities that react to movement and eye contact.

## Current prototype branch
Work is underway on `feature/android-prototype`.
- [x] Game design and opening sequence documented
- [x] Android/Kotlin application shell scaffolded
- [x] C++20 + OpenGL ES 3.0 native renderer scaffolded
- [x] Gradle/CMake Android build configuration added
- [x] GitHub Actions debug APK workflow added
- [ ] Verify first CI build and fix any build errors
- [x] Add first touch HUD, joystick/look input forwarding and opening-sequence state flow
- [x] Add initial 03:33 alarm and water-bottle interaction prompts
- [ ] Implement true 3D first-person camera, collision and bedroom geometry
- [ ] Integrate licensed realistic 3D assets

## Design and engineering
- [Game design](GAME_DESIGN.md)
- [Technical architecture](TECHNICAL_ARCHITECTURE.md)
- [Asset license register](ASSET_LICENSES.md)

## Art direction
Dreamcore + Weirdcore + VHS analog horror. High-detail realistic assets and PBR materials; no low-poly art direction.

## Build
The Android project uses Kotlin for the Activity/lifecycle shell and C++20 with OpenGL ES 3.0 for the native renderer. GitHub Actions builds a debug APK and publishes it as a workflow artifact when the build succeeds.

## Asset licensing
Every third-party asset must have its source and license recorded in ASSET_LICENSES.md. Do not add ripped game assets or unlicensed copyrighted footage/audio.
