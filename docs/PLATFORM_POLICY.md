# Platform policy — binding under Doctrine 000

**Decision: 15 December 2026.** Preserve full console-class Metal Gear stealth gameplay. The J2ME edition is a reference source, not a target device or a reason to inherit mobile design constraints.

| Platform | Scope | Verification gate |
| --- | --- | --- |
| Windows PC | Primary development and packaging | Keyboard/mouse and controller playthrough; packaged build, performance and save/load tests |
| PlayStation 5 / Xbox Series X/S | Prospective console targets | Authorised SDKs, engine and native-library integration, certification and hardware testing |
| Steam Deck | Secondary compatibility target | Windows/Proton assessment first; controller-only play, 1280x800 UI, performance, suspend/resume |
| Nintendo Switch 2 | Stretch target, only after PC baseline | Authorised SDK, devkit, profiling, rights clearance and feasibility review |
| Original Switch / Android / iOS | Out of scope | No shipping or platform-specific implementation |
| Browser | Internal route/design review only | Not a shipping game or mobile control reference |

No platform release or compatibility certification is implied by this policy.

## Gameplay and interaction invariants

- Preserve free camera, manual aiming, CQC, cover, prone traversal, equipment/weapon selection, Codec, environmental interactions, layered guard perception, persistent mission state, optional exploration and encounter choices. Do not replace these with touch buttons, automated navigation, or one-button simplifications solely for mobile.
- Author for keyboard/mouse and full physical gamepad input from the outset. All required gameplay, inventory, Codec, pause and settings flows must be usable with a controller; preserve remapping, accessibility and input-context conflict checks.
- HUD should follow console-style hierarchy: situational awareness, equipment and objective feedback without persistent virtual controls. Validate safe areas, subtitle sizing and 16:10 handheld legibility. Do not enlarge every desktop control to accommodate finger targets.
- Handhelds may use adaptive resolution, lighting, shadows, textures, LOD and visual effects. Preserve mission geometry and traversal, meaningful sightlines, gameplay-relevant guard perception and alert behaviour, collision and save semantics. Do not let render-distance or effect settings alter tactical information.
- Scope tentative performance budgets: 60 fps PC goal (16.67 ms/frame); evaluate stable 30 fps as a handheld floor (33.33 ms/frame), with higher rates if profiling supports them. No measured performance is claimed.
- Maintain platform-independent gameplay and native simulation boundaries. Do not add mobile SDKs, mobile rendering paths, touch-only UI or mobile monetisation requirements. Accessibility is still mandatory and is not synonymous with mobile design.

## Enforcement and review

The Unreal game target rejects Android/iOS; default touch interface and mouse-as-touch are disabled. Windows packaging remains the only implemented release path. These source settings are not evidence of a successful build. Do not add unsupported console packaging configurations or claim platform availability before authorised testing.

Every affected beat/area review must preserve the gameplay invariants and check physical controller conflicts, tactical information and presentation scalability. Browser greyboxes remain review aids. Record any exception through Doctrine 000; handheld scope may be deferred rather than degrading the PC experience.
