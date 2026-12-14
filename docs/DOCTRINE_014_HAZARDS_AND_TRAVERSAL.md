# Doctrine 014 — Environmental hazards and traversal
Binding under 000/005/008/010. Hazards are spatial puzzles, not arbitrary life drain. Each room needs safe threshold, warning, actual boundary, required gear before gate, alternate where source supports, recoverable return, and distinct cue.
| Hazard | Comparative sector | Counterplay | Required feedback / failure |
|---|---|---|---|
| Toxic gas | B1 upper floors/B2 basement/B3 | Gas mask acquired before entry; retreat | Haze, caption, exposure meter, hiss; damage only within volume |
| Infrared alarm | B1 upper floors, B2 | Timing, thermal goggles, cover | Visible emitter and accessible cue; alarm not instant damage |
| Electrified floor | B1 and B2 control rooms | Authored game panel, safe strips, source remote missile where appropriate | Energised material, crackle and text; switch state persistent or explicit reset |
| Moving pillar / machinery | B1/B2 | Observe path, safe recess | Visible sweep, motor sound, predictable contact bounds |
| Mines | Desert and late facility | Detector, marked routes and careful traversal | Local indicator, safe retreat; no random placement on checkpoints |
| Collapse trap | Impostor room, dark tunnels/B3 | Architectural foreshadowing, inspection, edge route | Cracks, mechanical movement, caption; recovery from prior checkpoint |
| Roof wind and fragile bridges | B1 roof | Blast suit precedent, deliberate crossing | Wind direction, cloth movement, bridge creak; no hidden input inversion |
| Roof descent | B1 | Parachute at signposted jump | Preview landing, clear return lock and save |
| Darkness | Underground link | Flashlight, contrast/tactile option | Legible ledges and map; no mandatory pitch-black navigation |
| Poison | Desert II | Antidote, avoid creature | Distinct status, time and cure; supplier before hazard |
| Deep water | B2 flooded sector | Oxygen tank, air pockets, retreat | Oxygen meter and breathing; no equipment swap softlock |
| Laser turret | B3 | Read telegraph, break sight, route timing | Distinct from CCTV; no forced hits as default |
| Self-destruct | Final escape | Prior escape intel, readable countdown, correct route | Clock and accessible cues; checkpoint includes resources and timer |

Hazard zones use explicit enter/exit and continuous state, not a one-time event pretending to simulate damage. Effects do not stack unfairly or block menu use. Damage and protection use game abstractions; no real-world operational guidance. Test empty resource state, wrong gear, rapid equip, reverse exit, death/reload, sensor occlusion and interaction boundaries. Source-specific mandatory hazard exceptions require ADR and evidence.
