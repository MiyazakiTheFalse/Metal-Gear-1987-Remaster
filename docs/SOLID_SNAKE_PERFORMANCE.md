# Solid Snake — character performance contract (1995)
Companion to Doctrine 023. This is early-career Solid Snake, a trained FOXHOUND operative on his first Outer Heaven mission; do not import the weary movement of Old Snake or the identity and physical traits of Big Boss/Venom Snake. Guarded, laconic, observant, determined and dryly humorous are the intended performance direction, not a diagnosis. Competent but not infallible. The player directs action; characterisation appears in how it is performed, never by overriding input.

| State | Performance and personality | Gameplay constraint |
|---|---|---|
| Observe | Settled weight, subtle breath, gaze follows the camera, no theatrical fidget | No automatic reveal or attention to unobserved target |
| Walk / sprint | Efficient, planted steps, decisive starts and controlled stops; exertion not exaggerated swagger | Actual speed/direction and foot IK; no root motion delaying input |
| Crouch / prone | Compact, deliberate weight transfer; protected profile; careful reach | Match actual capsule, crawl and head limits |
| Wall contact / peek | Back against surface, deliberate glance around edge, controlled weapon readiness | No visual peek through geometry or unintended information |
| Aim / fire | Focus, quiet shoulders, short controlled recoil; return promptly to readiness | Separate standing/crouch/prone and directional aim layers; no artificial recoil gameplay penalty |
| Evasion / CQC | Quick purposeful commitment, regain footing, concise reactions | Existing active/recovery timings, collision and damage authoritative |
| Injury / low health | Restrained flinch and breath, resolve visible without macho invulnerability | No extra stagger, limp or movement penalty unless separately balanced |
| Captivity | Alert and resourceful, empty-handed silhouette, minimal wasted gestures | No seized weapon held or fired; preserve wardrobe state |
| Radio | Attention to dialogue while idle; minimal reaction and subtle dry humour | Non-pausing, moving/aiming actions override cosmetic listening; no forced cutaway |
| Rescue / revelation | Quiet relief, controlled concern, later restrained distrust | Triggered scene-specific direction, never replayed for ordinary movement |
| Final confrontation | Steadying breath, purposeful stance, sense of betrayal without a forced emotional reading | No premature spoiler or control loss |

## Rig and model
Distinct face, grounded athletic proportions, practical period field clothing, skin/hair material, believable eyes/hands, individual equipment grips; original or permission-cleared assets. Shared skeleton infrastructure permitted, but no generic guard silhouette. All three wardrobe states and seized/recovered variants retain the same underlying character. Use base locomotion blendspace from local velocity and stance plus additive upper-body gaze, recoil, injury, codec and interaction overlays. Foot placement and contact shadows must agree with collision; no arbitrary head swivels or clipping. Voice: original performer, economical lines, breath and effort appropriate to state, no actor imitation. Original dialogue and captions are required for contextual story beats; no recorded VO in this pass.

## Source integration and evidence
MGSnakePerformance.h derives 16 presentation beats from actual movement, cover, aim, recoil, injury, radio, wardrobe and combat state. Gaze is bounded to ±28 degrees and disabled for prone/aim/evade/melee/hurt/down. Existing procedural torso and head receive the pose; no gameplay changes. Blueprint-callable state, lean, gaze, recoil, injury, velocity, uniform and confiscation inputs support a future skeletal animation graph. Fire reaction only after a valid consumed shot; blocked shots do not trigger recoil. Hurt is a presentation reaction, not a new damage effect. No completed character mesh, clips, facial rig, foot IK, animation blueprint, VO or scene animation yet. Local C++17 state/priority/gaze test passed; header reconstructed byte-for-byte and Git blob matched. Unreal compilation and real animation/pose inspection pending. 

## Player gait and stance · system.field_gait

The controlled character uses the existing field, stripped, maintenance or
enemy outfit on the campaign route and in rescue practice. The fallback
articulates the boots, calves, thighs and arms where a skeletal mesh is
absent. The source defect at 2a11666 is a torso-only performance applied to
a fixed lower body. Changing the cylinder height also stretches clothing
and leaves no reliable connection between a boot landing and a step sound.

The player can move quickly across open ground, keep an aim while moving
sideways or crouch to pass through cover. Foot placement should show the
actual direction of travel, with arms calmer when aiming. Grounded local
velocity drives a single walking cycle and its dry contact sounds. A wall
that blocks movement must stop the cycle even under held input. A planted
sole stays at the capsule base on a flat surface. Do not add head bob to the
camera. Preserve the capsule, controller, sight, noise, resources, damage,
save fields, wardrobe rules and separate water and prone sounds.

Use the existing prerequisites for crouch, prone, cover, equipment, capture
and recovery. Stop the ordinary walking cycle for prone or unsupported
motion. Keep the optional skeletal path, binoculars and box visibility.
Test both shoulders, changes of direction, stop and restart, low clearance,
wardrobe changes, seizure, floor transfers, silence, motion reduction and
different tick rates. An overlay must never advance a melee or shot event.

Original adaptation. Doctrines 000/004/006/017/018/023/024/025/026.
MGS-09/10/11/12/15/24. P02/04/05/13/16/17/18/22. Gameplay, character art,
sound and UX owners review under REV-S01-ART, REV-S03-ART, REV-S06-ART,
REV-ALL-ART, REV-ALL-SOUND, REV-ALL-NUANCE and REV-ALL-UX. Native contact,
animation, frame time and fit on uneven terrain remain open.

### FIX-051 source evidence

[Four pose samples](art/field-outfits-v1.jpg) use the same suit vertices,
paint, joint rotations and attachment offsets as the procedural player.
The field outfit and both disguises use ten moving limb sections. The
helmet has a separate neck pivot. Staff keep the eight-section layout.
The ordinary standing and crouched mesh stays at unit scale. The prone
placement remains a separate static approximation. The incoming rig can
read the current cycle from GetPerformanceGaitPhase.

The portable run produced 1,488 alternating plants at each of 30, 60 and
120 Hz across 24 headings and both stances, including reversals. It checks
joint coincidence, the speed of a newly planted foot, missing ground,
hitches, aim and rest. Four outfits at five states and twelve phases each
gave 240 geometry samples. Lowest sole was 0.05 cm above the reference
floor. Smallest observed hand clearance was 18.14 cm. This is a flat,
level reference, without terrain traces, full finger grips or final clips.
Inspect toe slide at direction changes, cuff seams, clothing clearance,
frame time and camera readability on hardware before acceptance.
