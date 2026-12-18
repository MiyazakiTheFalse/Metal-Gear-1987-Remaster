# Campaign integration and acceptance

The PR #16 prototype route reaches the final practice corridor. It is not a certified original campaign. Card 7, Card 8, canonical late boss outcomes, sabotage and finale remain unbound. Planned awards in campaign_graph.json and campaign_balance.json are design requirements, not earned runtime flags.

The second-floor radar now uses a clipped 48 m scrolling window on the expanded 364 m blockout. Earned local progress selects a fixed recovery pad, never a raw wet or obstructed transform. Invalid local evidence falls back to the existing lift; exact earned service-link landings retain precedence. No earlier access flag, selected item, schema or canonical reward changes. Pads are a remake decision.

## Native test matrix (not yet executed)

| Stage | Test with keyboard and controller | Failure and recovery |
|---|---|---|
| s01–s04 | New game, equipment, capture, confiscation, Gray Fox and second breach | Optional pickups, inventory before/after capture, reload |
| s05–s08 | Tideworks, annex, Shoot Gunner, Card 3, uniform, utility and Kid | Empty ammunition, capacities, transfer 047 round trip |
| s09–s11 | Roof, Hind, detector, Card 4, tank, B2 admission, Card 5 | Both routes, lift collision and saved floor |
| s12–s13 | Card 6, thermal/pair trial, contact chain and service link | Stock transaction, local pads, optional events never gate traversal |
| s14–s15 | Compass, air kit, dry edges/refuges and detention | Gear switch, failed save, dry reload, hostage trial retry |
| s16–s17 | Earned briefing, TX-55 outcome, final confrontation, both campaign escape routes and final report; practice separately | Wrong display, panel pause, timeout, retreat, inactive reload and title handoff |
| Entire route | Radar boundaries, camera, collision, health, timing, signs and journal | Each earned pad, invalid evidence, return west without optional milestones |

Capture revision, engine version, input, save state, reproduction, first failure and logs. Preserve the last known good save. Add all failures to [fix log](../data/fix_log.csv). Native UE5.9 compilation is the first blocker; a clean build is not gameplay acceptance.

## Source fidelity

Use the private archive verified by the room audit. Record witnessed event order, source room, conditions, pickups and effects before promoting comparative events. Keep authored rehearsal completions separate from canonical awards. Native and packaged verification remain independent gates.

## Post-major-implementation review gates

After a working native insertion-to-epilogue baseline and verified mandatory progression, execute the ten [production review passes](PRODUCTION_REVIEW_PASSES.md). The [review worksheet](../data/production_review.csv) contains 170 stage reviews and 10 cross-campaign reviews. Run integrated retests after changes; source validation does not certify any experiential pass.

Failure regression: trigger life depletion from each actual damage category and confirm one paused Game Over, no checkpoint mutation, correct keyboard/controller input and safe Continue or Exit. Detection, scripted capture and optional trial expiration must not enter the global modal. Required-objective triggers remain blocked on source evidence. See GAME_OVER_DESIGN.md.

Front-end acceptance: start clean at title; verify no field actors, navigate/cancel each subpage on keyboard/controller; inspect save bytes during title, Game Over return and practice/Transfer 047; test verified backup and simulated read/write failures before New Game; valid/invalid/legacy Continue; F9 safe reload and F10 return. Capture UI at 720p and 1080p. Difficulty/settings and final art remain unfinished.

Difficulty regression: select all three profiles on a fresh campaign, verify profile survives capture/Continue/Transfer 047, legacy Normal fallback, practice Normal, hard offline radar without assist, alert and chaff overriding assist, detector information and all mandatory paths. Compare observed patrol response; settings persist independently and manual Codec remains available. Wider accessibility acceptance remains open under FIX-042.

Mission record regression (FIX-043): actual spent rounds, successful restraint, ordinary guard defeat, confirmed per-guard sighting, camera alarm and completed report; repeated frames and sight reacquisition, non-player damage, failed save and reload, fresh/legacy/invalid record, capture/Transfer 047, practice isolation and UI at 720p. Checkpoint branch statistics must roll back; no no-alert/non-lethal certification or clear rank until full coverage and actual ending exist.

Native-input preflight is now part of the public source gate and the diagnostic/preparation scripts. It verifies generated audio and required input files but is not evidence of UHT, UBT, asset import, map load, actual gameplay or packaging. Keep P0 build and QA blocked until those distinct gates are witnessed.

Authored late access acceptance (FIX-006): earn Card 7 after the pair, collect it separately, return and cross both ways; earn Card 8 only after clean detention victory and both releases. Failed writes leave pickup and shutter unchanged. Repeat with an old schema-2 checkpoint east of either missing card and with practice; check safe west recovery and retained notes. Native geometry and source fidelity are independent outstanding gates.

Rank acceptance (FIX-011): verify all ten distinct authored sites with zero through ten rescues, Class 3 at ten clean rescues, harm-induced demotion and capacity changes, save failure with no rank or stock change, wrong-floor/invalid access denial, and practice and legacy save isolation. Class 4 is implemented in the subsequent follow-on below; native test remains outstanding. Compare original-edition eligibility independently.

Class 4 follow-on (FIX-011): fifteen authored clean rescues reach maximum class before the climax. Test both opened-card routes with all pending actors, dry refuge and exit approaches, cards 7/8 independently validated on old and new checkpoints, wrong floor, practice isolation, rollback, harm, promotion and no automatic stock grant. Verify native art and release performances separately; no canonical roster claim.

Combat continuity (FIX-016/022): test specialist recovery across weapon switches, rejected and failed writes, both thermal panel orders, checkpointed credits and inactive restored phase, repeated contacts and reserve recovery. Normal shots remain spent if a later credit write fails; no credit or completion cue. No mandatory thermal gate. Native and source fidelity acceptance separate.

Madnar briefing integration (FIX-017): test early objective/Codec guidance, request/release/report in order and with failed writes, no-radio and minimum class/stock paths, ordinary and earned-link return, new observation denial until report and Card 8, preserved legacy survey records, and repeatable journal/brief. Practice stays independent; physical return and escape rehearsal remain open. Native and source comparison pending.

TX-55 authored objective (FIX-004): verify all six observation orders, report/Card 8, failed save and repeat, invalid/legacy save and practice, explicit confirmation at east station, offline labels and central dimming after commit only, return routes, no automatic timer or final result. Native test both shoulders, controller, silent play, lighting and timing. Source-edition sequence remains unverified.

Final confrontation (FIX-005): verify command/Codec agreement, no-radio refusal, pause/quit, local west reserve and both cover approaches, warning/pressure/recovery, real LOS and failed write, durable three credits, safe inactive reload and practice isolation. No actual countdown or ending yet. Native test visual, audio, input and player comprehension; compare source independently.

Campaign extraction (FIX-005/038/043): verify safe committed start, both routes, active timer and panels, west retreat, expiry/Continue, failed extraction save, idempotent durable clear, completed reload, separate practice and accurate scoped report/title return. Minimum movement speed and actual timing must be measured natively. Original cinematic ending, credits and fidelity remain open.

## Integration audit — FIX-044 (17 December)

Doctrine 000/024/025/026; specialist 005/009/010/018/019/021; MGS-01/13/17/27; REV-ALL-LEVEL/NUANCE/UX and REV-S17-UX/LEVEL/PACE/UI. Two concrete source integration defects were identified: raw saved X could override the late recovery pad before validating floor/sector, and unrelated save callers could replace the pre-run checkpoint during an active escape. `ResumeAuthored` first validates the floor, sector and existing works state, then clamps to the west side of the first missing card; existing earned pads and exact service-link landings retain precedence. A checkpoint created by another owner (e.g. rescue, item acquisition) can resume at a safe dry local pad without optional observations. Wet/unrecognised water recovery uses the dry air-kit approach. Practice retains its former pad rules. `CheckpointAllowed` rejects unrelated live escape writes and writes after the clear report is visible, permitting the owning proposed extraction transaction. Ordinary session-only resource use remains possible; durable actions that need another checkpoint are denied during the clock and can be done before restarting. Arrival headings yield to final pressure and the countdown. Counterexamples: neither a wrong-floor coordinate nor an unearned card confers eastward access; neither a wardrobe write nor transmitter discard can replace the retry snapshot. The portable cross-system test uses the real rules for pair credits, Card 7, contact sequence, detention and Card 8, observations, disable, confrontation credits and either extraction route, with failed-write rollback before each committed step. This proves predicates and simulated transactions, not actual engine execution, movement, interaction reach, save I/O or opening-to-ending playability. Source validation of PR #26 passed; this audit requires its own CI. Native priority remains clean UBT, then recorded s01–s17 traversal including minimum-rank paths, every checkpoint, no-radio route, both branches and actual controller use. No formal refinement pass is signed off.

## P0 native baseline evidence handoff

Source CI for PR #27 passed (50130321638). Use the current integrated head, not the earlier PR #16 checkout. Run the strict diagnostic with the full expected commit SHA and a clean tree. Keep JSON, full console and fresh UBT log; a `baseline_build_candidate` is only compilation evidence. Then prepare complete native content, record the actual revision and input device, and traverse s01–s17 from clean New Game through final report and title. Retain first failing step, save slot, reproduction and screenshot/log; repeat the affected route after a fix. No developer-only teleport or optional practice result substitutes for actual progression. No gameplay, visual or experiential pass is promoted here. Doctrine 000/024/025/026, 007/018/019, REV-ALL-UX/LEVEL/NUANCE.

Title depth candidate: native-test full and missing-layer assets, alpha/overscan at target aspects, motion-off, menu/briefing/Continue latency, controller, and frame-time/texture memory on the actual integrated revision. No formal art or UX pass closure.

FIX-021 authored detention response: native-test warning and one LOS-checked pressure pulse per exposure, cover and recovery timing, early clean contact, no opponent collateral, retreat/retry, both releases and separate Card 8 pickup; verify source fidelity and character performance independently. Source-only pressure regression does not close formal s15 review.

PR #32 source gate passed (50137871975), following corrected PR #31 (50137273667). Native acceptance remains outstanding; use the latest integrated revision for the diagnostic.
