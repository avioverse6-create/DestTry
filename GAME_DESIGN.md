# 03:33 — Game Design Document

## High concept
A first-person psychological survival horror for Android. The entire game takes place inside one ordinary, warm, lived-in house that gradually reveals itself as an impossible Dreamcore / Weirdcore space. The presentation combines VHS/analog-video distortion, uncanny silence, environmental storytelling and rare, extremely intense encounters.

## Core pillars
- One interconnected house; no unrelated level-hopping.
- First-person mobile controls designed for touch: small, translucent left joystick; right-side look area; contextual interaction; compact inventory button.
- High-quality, realistic 3D assets only. No low-poly art direction and no primitive placeholder objects in the final presentation.
- VHS effects are deliberate post-processing effects, never actual performance stutter.
- Monsters are unusual and uncanny, not generic zombies or fantasy demons.
- Horror relies on anticipation, sound, uncertainty and hiding rather than constant combat.

## Opening sequence (preserve this order)
1. Main menu. Selecting Play opens a content warning screen.
2. Warning: intense horror imagery, sudden loud sounds, flashing/flickering and VHS distortion. Include photosensitive-epilepsy caution, headphone/volume advice and an option to reduce flashes and distortion.
3. First-person wake-up animation: eyelids open; the player wakes in a normal bedroom.
4. Alarm clock rings. The player reaches over and turns it off. The display reads 03:33. The player notices, assumes it is broken, and puts it back.
5. The player opens a water bottle and drinks.
6. The player leaves the bedroom and walks toward the kitchen.
7. Unsettling, realistic sound design begins. The image develops deliberate analog-video corruption, tracking errors, chromatic separation and brief dreamlike visual intrusions.
8. The player turns back and goes to the bathroom.
9. In the bathroom mirror, the player has no reflection. A cable-faced humanoid — The Observer — is visible instead. Opening the door triggers an intense, scripted VHS breakdown and disturbing Dreamcore imagery with eyes.
10. The player slams the door, rushes into the bedroom, shuts the door. Loud, close heartbeat.
11. The player opens the bedside drawer and takes a pistol, ammunition, cigarettes, hallucination medication (if present in the chosen story), flashlight and essential supplies. Picking up and equipping objects uses first-person hand animations.
12. The player becomes unwell; the image and audio deteriorate. The player blacks out.
13. Black screen, then a second first-person wake-up animation. The house is dark. A CRT television plays a licensed or original surreal cartoon-like clip. Do not use copyrighted Garfield footage without permission or a suitable license.
14. The player turns on the flashlight. Visible first-person hands hold it.
15. Objective: reach the storage room and restore power at the electrical panel, guided by a subtle in-world marker.
16. House lights turn on. A contextual hint teaches the inventory: open the compact circular inventory button, select an item, choose Use, and play its use animation. The player is prompted to take the anti-hallucination medication.
17. The player is released to explore the interconnected house.

## Main survival rules
- The Red Thorn (the red spiky cactus-like humanoid from the user's visual reference) patrols and relocates around the house.
- When it is close, the heartbeat intensifies, environmental audio changes, and VHS corruption grows stronger.
- If the creature is encountered, the player must lower their view, avoid looking into its eyes, and remain completely still.
- A scripted burst of severe analog distortion signals that it has left the immediate area or relocated. The player must not treat every distortion as proof of safety; use audio/visual cues.
- Looking into its eyes or moving during a close encounter triggers an extremely fast lethal attack and a jumpscare.
- Shooting the Red Thorn is not a solution. A shot provokes an immediate lethal response. The pistol is a story prop / limited utility, not a way to kill the supernatural entities.
- The Observer appears through mirrors, screens and reflective surfaces. It is not necessarily in the same physical space as the player.
- Death transitions to the dark narrow room: bed, wardrobe, flashlight and a long black corridor. A very tall, thin, inhuman shape stands far away. The flashlight fails; a terrifying sound is heard in darkness; then black screen and return to the main menu.

## Narrative objective and resolution (proposed)
The house is caught in a repeating recording loop anchored to 03:33. The player is not meant to defeat monsters with bullets. They must discover how the house's electrical system, mirrors and CRT signal are connected.
- Find three hidden signal components in different parts of the house (for example: a fuse, a tuning key and a mirror shard).
- Use medication to temporarily stabilize perception and distinguish real clues from hallucinations; it does not make the player invulnerable.
- Use the CRT and electrical panel to interrupt the loop, while avoiding the Red Thorn and The Observer.
- The final sequence requires entering the basement / utility area and severing the signal at its source.
- Multiple endings can depend on optional tapes and whether the player destroys or preserves the final mirror.

## House layout
One continuous house with a bedroom, bathroom, kitchen, living room, hallways, storage room, utility/electrical closet, basement, upstairs rooms and attic. Doors, corridors and room connections should remain spatially coherent even when supernatural changes occur. The house should feel warm and ordinary at first; later lighting, dressing, sound and impossible geometry make it uncanny.

## Mobile UX
- Small, slightly transparent virtual joystick on the lower left.
- Look control on the right half of the screen.
- Context-sensitive interact button; no tiny precision targets.
- Compact circular inventory button at the top edge, as specified by the user.
- Large, readable prompts and adjustable sensitivity.
- Settings: master/music/ambience/effects volume, subtitles, sensitivity, graphics quality, reduce flashes, reduce distortion, and separate loud-jumpscare intensity where feasible.
- Support pause and resume without losing progress.

## Asset policy
Use ready-made licensed assets for the house, furniture, props, weapons, hands, flashlight, bottles, cigarettes, medication containers, CRT, clock, doors and other objects. Prefer realistic PBR assets with appropriate LODs and optimized textures. No low-poly packs. Record source, creator, license, attribution requirements and SHA-256 in ASSET_LICENSES.md. Do not include ripped game assets or copyrighted video/audio without permission.
The exact Red Thorn and cable-faced Observer should be sourced as downloadable 3D assets if suitable models exist; otherwise commission or create original models based on the user's approved reference. Do not claim a model has been integrated until its files are actually present and tested.

## Technical / production constraints
- Target: Android phones.
- Keep the rendering and effects scalable for mid-range devices.
- Prioritize stable frame pacing; VHS corruption must be shader/post-processing effects and must not deliberately stall the game.
- Build a playable vertical slice before expanding the house: opening sequence, one complete floor, flashlight, inventory, power objective, one monster encounter, death sequence and return to menu.
- Choose the rendering/engine stack after inspecting the repository and confirming Android build feasibility. Do not assume the existing repository already contains an engine or game code.

## Accessibility and safety presentation
The warning screen must clearly mention intense horror, sudden loud audio, flickering/flashing and visual distortion, with a photosensitive-epilepsy warning. Offer reduced-flash and reduced-distortion settings. Do not describe the game as medically dangerous or guarantee that settings eliminate all risk.


## Graphics, visual effects and performance requirements

### Visual target
- Aim for a polished, atmospheric, realistic first-person horror presentation on Android, not a low-poly or cartoon look.
- Use licensed ready-made house/environment and prop assets with coherent scale, realistic PBR materials, believable roughness/normal response and consistent art direction.
- Use baked lighting and light probes where practical; reserve real-time lights for the flashlight, a small number of key fixtures and scripted scares.
- Use high-quality textures where they visibly matter, with platform-appropriate texture compression and mipmaps. Prefer 2K for hero props and 1K or lower for small/background props when visual testing supports it.
- Use carefully authored fog, volumetric-looking light shafts where affordable, soft contact shadows, reflections only where needed, and restrained color grading.
- The house should begin warm and ordinary. Later sequences can shift to cold/unnatural color palettes, subtly impossible geometry, unsettling reflections and Dreamcore imagery.

### Effects
- Implement VHS as controlled post-processing: scanlines, tape noise, chromatic aberration, tracking bands, brief frame displacement, color bleed and signal dropouts.
- Create separate effect intensity profiles for ambient unease, nearby monster, direct sighting, scripted jumpscare and hallucination episode.
- Add film grain, vignette, depth-of-field and lens distortion sparingly; never stack every effect continuously.
- Use eye/face imagery and impossible dreamlike inserts as authored sequences, not random flashing.
- Flashlight must cast a useful beam, have a responsive switch animation/audio cue, and remain readable in darkness.
- Audio is a core effect system: positional footsteps, room tone, distant impacts, house creaks, electrical hum, breathing and heartbeat that change with monster proximity.
- Provide subtitles or visual sound indicators for important cues where feasible.

### Mobile performance and optimization
- Establish a stable frame-time target before adding expensive effects. Prefer a consistent 30 FPS baseline on supported mid-range devices, with a 60 FPS option on capable devices; do not promise either until device testing.
- Add graphics presets (Low / Medium / High) and automatic quality scaling for render resolution, shadow quality, post-processing and effects.
- Use LODs, frustum/occlusion culling, static batching or equivalent, mesh/texture compression, mipmaps, and sensible texture budgets.
- Bake static house lighting and shadows where possible. Limit dynamic shadow-casting lights and reflection probes.
- Pool frequently spawned effects/audio sources; avoid per-frame allocations and expensive physics queries.
- Stream or load room assets in controlled chunks where supported; avoid loading the entire high-resolution asset set into memory at once.
- Profile CPU, GPU, memory, thermal behavior and frame pacing on actual Android devices. Test long sessions for thermal throttling and memory growth.
- Keep gameplay readable when effects are reduced. The VHS effect must be shader/post-processing work, never intentional CPU/GPU stalls or real frame drops.
- Provide Reduce Flashing and Reduce Distortion options, plus independent volume controls for ambience, effects and jumpscare peaks. Avoid relying on extreme volume as the only scare.
- Optimize asset imports and verify every third-party asset's license and mobile suitability before integration.

### Quality gates
1. Establish a clean baseline scene and measure frame time / memory.
2. Add the house environment and verify performance before adding post-processing.
3. Add flashlight and baked/dynamic lighting, then profile again.
4. Add VHS profiles one at a time and measure their GPU cost.
5. Test monster encounters, audio mixing and long-session thermal behavior on real Android hardware.
6. Only approve a build when controls, readability, stability and performance pass on the target device range.

## Development progress — second wake-up sequence

The current Android prototype now includes a connected storage room reached from the kitchen, a wall-mounted electrical breaker, a blackout state for the second wake-up, and an original surreal cartoon-cat image on the bedroom CRT. The player is returned to the bedroom after the bathroom mirror event, collects the bedside equipment, blacks out, and wakes in the dark house.

During the blackout, a compact rotating HUD compass points toward the storage room. Restoring power disables that navigation marker and unlocks medication use. The inventory's medication action now checks progression state; the player cannot use it before restoring electricity. A short, restrained visual feedback pulse accompanies successful use.

Implementation status remains prototype/blockout quality: room geometry and several props are still primitive meshes, the CRT cat is a simple in-scene illustration, and the flashlight is currently a shader-based cone rather than a modeled first-person hand-held prop. These are not final art assets. No APK or device build has been run, as requested; these changes have not yet been verified on an Android device.

## Red Cactus encounter prototype

After the player restores power and uses the medication, Red Cactus becomes active. The current native prototype moves the entity between four fixed patrol anchors in the connected hall and kitchen, with a relocation every 13 seconds. The encounter HUD provides escalating proximity cues and a brief signal-breakup cue when it relocates.

At close range, moving or looking directly toward the entity is lethal. Remaining still and turning the view away allows it to pass. The current warning is visual only; heartbeat, footsteps, spatial audio and a full VHS post-process remain to be implemented. The creature is currently assembled from separate cube meshes to establish gameplay placement and state transitions; it is not the final high-quality character asset.

The current death presentation is a 2D Canvas cinematic depicting the small dark room, bed, wardrobe and corridor silhouette, followed by a fade back to the main menu. It is a temporary sequence, not a finished 3D death-room environment or final jumpscare/audio mix.
