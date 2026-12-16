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
