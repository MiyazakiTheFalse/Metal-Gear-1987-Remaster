# Where each scene runs

32 scenes across 17 stages and the optional transfer. 15 of 47 scripted records have matching caption text in C++.

| Evidence | Scenes | Meaning |
|---|---:|---|
| Presentation prototype | 9 | Code controls a camera, a caption or a transition. See each entry for its limits. |
| Gameplay event only | 7 | An interaction or encounter exists. The proposed scene is pending. |
| No runtime binding | 16 | Proposed location only. No placed event or active scene. |

Each scene ID opens its [shot script](CUTSCENE_BIBLE.md). Source links open member definitions, grouped by scene. The line links point to text matches. Coordinates use Unreal centimetres. Timings are design targets unless the entry confirms a runtime duration. No scene has engine sign-off.

[Building 2 floor plans](B2_DRAINAGE.md) · [Dialogue CSV](../data/cutscene_dialogue.csv) · [Delivery tracker](REMAKE_TRACKER.md) · [Binding data](../data/cutscene_bindings.json)

The campaign builds its spaces in C++. The stage numbers describe design coverage. They do not dispatch scenes. For example, equipment recovery currently comes before the annex encounter. Transfer 047 is optional.

## Presentation prototypes

### [cin.01.insertion](CUTSCENE_BIBLE.md#cin-01-insertion) · Operation Intrude N313

**Presentation prototype** · s01 · full · 12 s target · 4/4 in source · [l01](../unreal/MGRemaster/Source/MGRemaster/Private/MGOpeningCampaign.cpp#L130), [l02](../unreal/MGRemaster/Source/MGRemaster/Private/MGOpeningCampaign.cpp#L130), [l03](../unreal/MGRemaster/Source/MGRemaster/Private/MGOpeningCampaign.cpp#L131), [l04](../unreal/MGRemaster/Source/MGRemaster/Private/MGOpeningCampaign.cpp#L132)

**Location** Coast spawn (−11800, 0, −11). Camera starts at (−12000, −740, 300).

**Trigger** New campaign; briefing not yet complete.

One camera moves once. Three text windows divide 12 seconds. E/X and timeout release view and input before the Brief write. A failed save leaves a warning and a session-only flag.

[MGOpeningCampaign.cpp · InitializeOpening](../unreal/MGRemaster/Source/MGRemaster/Private/MGOpeningCampaign.cpp#L92) · [MGOpeningCampaign.cpp · GetOpeningIntroText](../unreal/MGRemaster/Source/MGRemaster/Private/MGOpeningCampaign.cpp#L129) · [MGOpeningCampaign.cpp · FinishOpeningIntro](../unreal/MGRemaster/Source/MGRemaster/Private/MGOpeningCampaign.cpp#L134) · [MGOpeningCampaign.cpp · TickOpening](../unreal/MGRemaster/Source/MGRemaster/Private/MGOpeningCampaign.cpp#L145)

Areas `opening.coast` · Beats `opening.briefing_and_yard`, `opening.coastal_approach`

**Check** Skip in all three windows. Lose the camera at 5 s and reload with and without Brief. · Work INSERT, CIN

### [cin.02.prisoner](CUTSCENE_BIBLE.md#cin-02-prisoner) · A missing operative

**Presentation prototype** · s02 · in world · 6 s target · 1/1 in source · [l01](../unreal/MGRemaster/Source/MGRemaster/Private/MGOpeningCampaign.cpp#L323)

**Location** Security wing (−6100, 650). The earlier workbook groups this line with s03. The C++ station is before capture.

**Trigger** Interact with the fixed security-wing informant after Gate 1 while Opening::Intel is unset.

Fixed interaction within 210 cm. The Intel bit and six-second line belong to this station. The five rank sites use a different resolver.

[MGOpeningCampaign.cpp · InteractOpening](../unreal/MGRemaster/Source/MGRemaster/Private/MGOpeningCampaign.cpp#L243) · [MGGrayFoxMission.cpp · GetMissionLogText](../unreal/MGRemaster/Source/MGRemaster/Private/MGGrayFoxMission.cpp#L1159)

Areas `opening.security` · Beats `opening.security_wing`

**Check** Fail the write, retry, check the log and reload. No rank credit for this station. · Work EARLY, CODEC

### [cin.04.fox](CUTSCENE_BIBLE.md#cin-04-fox) · Gray Fox

**Presentation prototype** · s04 · in world · 8 s target · 1/3 in source · [l01](../unreal/MGRemaster/Source/MGRemaster/Private/MGGrayFoxMission.cpp#L709)

**Location** Adjacent cell proxy (130, 0, −11).

**Trigger** Rescue transaction succeeds in adjacent cell.

After the breach, E/X within 210 cm commits the rescue flag. Only line 01 plays for seven seconds. The proxy has a 1.35 s posture change. The two follow-up lines remain drafts.

**[Static candidate](J2ME_ROOM_AUDIT.md#contact-candidates)** Room 4/26 · object 88 · index 0 · possible message 115

[MGGrayFoxMission.cpp · TryInteract](../unreal/MGRemaster/Source/MGRemaster/Private/MGGrayFoxMission.cpp#L777) · [MGGrayFoxMission.cpp · ApplyAction](../unreal/MGRemaster/Source/MGRemaster/Private/MGGrayFoxMission.cpp#L674) · [MGGrayFoxMission.cpp · Tick](../unreal/MGRemaster/Source/MGRemaster/Private/MGGrayFoxMission.cpp#L1303)

Areas `prison.gray_fox_cell` · Beats `gray_fox.fox_revelation`

**Check** Fail and retry the rescue. On reload preserve the clue and skip the posture change. · Work PRISON

### [cin.opt.047](CUTSCENE_BIBLE.md#cin-opt-047) · Transfer 047 — departure and return

**Presentation prototype** · optional · full · 10 s target · 4/4 in source · [l01](../unreal/MGRemaster/Source/MGRemaster/Private/FreightManifest.h#L31), [l02](../unreal/MGRemaster/Source/MGRemaster/Private/FreightManifest.h#L32), [l03](../unreal/MGRemaster/Source/MGRemaster/Private/FreightManifest.h#L33), [l04](../unreal/MGRemaster/Source/MGRemaster/Private/FreightManifest.h#L34)

**Location** Second lift press (5360, 800) → sorting → yard cab (1350, 820, 327).

**Trigger** A second lift interaction opts into Transfer 047. The camera insert begins on first entry into the freight yard.

Re-read checkpoint before optional travel. ManifestShot starts in the yard. Real camera insert with cuts at 4 and 6.5 s. Four timed captions. Practice cannot file a campaign result.

[MGGrayFoxMission.cpp · TryInteract](../unreal/MGRemaster/Source/MGRemaster/Private/MGGrayFoxMission.cpp#L777) · [FreightMode.cpp · AFreightMode::Tick](../unreal/MGRemaster/Source/MGRemaster/Private/FreightMode.cpp#L258) · [FreightMode.cpp · BeginManifest](../unreal/MGRemaster/Source/MGRemaster/Private/FreightMode.cpp#L979) · [FreightMode.cpp · FrameManifest](../unreal/MGRemaster/Source/MGRemaster/Private/FreightMode.cpp#L994) · [FreightMode.cpp · FileOutcome](../unreal/MGRemaster/Source/MGRemaster/Private/FreightMode.cpp#L245)

Areas `tideworks.quay`, `freight.sorting`, `freight.yard` · Beats `freight.sorting`, `freight.yard`

**Check** Enter holding movement. Return to neutral and move again, then try Space/A. Verify the saved campaign on return. · Work CIN, CODEC

### [cin.06.shoot](CUTSCENE_BIBLE.md#cin-06-shoot) · Shoot Gunner — recognition

**Presentation prototype** · s06 · in world · 5 s target · 1/1 in source · [l01](../unreal/MGRemaster/Source/MGRemaster/Private/MGPrototypeHUD.cpp#L853)

**Location** Annex boss at (8000, 0), beyond the armoury.

**Trigger** First observed engagement in Shoot Gunner's arena.

The first observed local engagement displays the original recognition caption for up to 2.5 seconds alongside the actual aim/recovery HUD. No camera cut or attack delay; gear recovery still comes first.

[MGShotmaker.cpp · Tick](../unreal/MGRemaster/Source/MGRemaster/Private/MGShotmaker.cpp#L85) · [MGAnnexCampaign.cpp · TickVictoryCheckpoint](../unreal/MGRemaster/Source/MGRemaster/Private/MGAnnexCampaign.cpp#L205)

Areas `annex3.shoot_gunner` · Beats `annex3.shoot_gunner`

**Check** Approach from cover, retreat and re-enter. Keep real warnings independent of any future line. Fail the victory checkpoint twice. The exit must stay closed until the write succeeds and the defeat must play only once. · Work GUNNER

### [cin.08.kid](CUTSCENE_BIBLE.md#cin-08-kid) · Machinegun Kid — a change of pace

**Presentation prototype** · s08 · in world · 5 s target · 1/1 in source · [l01](../unreal/MGRemaster/Source/MGRemaster/Private/MGPrototypeHUD.cpp#L842)

**Location** Barracks X 14400–16700, encounter origin (15900, 0).

**Trigger** First observed engagement in Machinegun Kid's arena.

The first observed local engagement displays the original challenge caption for up to 2.5 seconds alongside the actual suppression/reload HUD. No camera cut or attack delay.

[MGMachinegunKid.cpp · Tick](../unreal/MGRemaster/Source/MGRemaster/Private/MGMachinegunKid.cpp#L42) · [MGAnnexCampaign.cpp · TickVictoryCheckpoint](../unreal/MGRemaster/Source/MGRemaster/Private/MGAnnexCampaign.cpp#L205)

Areas `upper.barracks` · Beats `upper.machinegun_kid`

**Check** Withdraw before observation and approach again. No premature line or delay. Fail the victory checkpoint twice. The exit must stay closed until the write succeeds and the defeat must play only once. · Work KID

### [cin.09.descent](CUTSCENE_BIBLE.md#cin-09-descent) · Parachute departure

**Presentation prototype** · s09 · transition · 8 s target · No scripted lines

**Location** Departure (21350, −700) → (23250, 0). Maintenance return to (19780, 650).

**Trigger** Explicit valid departure; destination support and checkpoint transaction succeed.

Selected parachute, supported destination, teleport and save precede a 0.35 s fade. The proposed eight-second descent has no animated flight yet.

[MGRoofJourney.cpp · TransferRoofJourney](../unreal/MGRemaster/Source/MGRemaster/Private/MGRoofJourney.cpp#L108)

Areas `upper.roof_lookout`, `court.landing` · Beats `upper.roof_journey`

**Check** Block the arrival, fail the save and try the return. Check the independent Card 4 state. · Work ROOF

### [cin.10.entry](CUTSCENE_BIBLE.md#cin-10-entry) · Personnel inspection

**Presentation prototype** · s10 · in world · 1.2 s target · 2/2 in source · [l01](../unreal/MGRemaster/Source/MGRemaster/Private/MGB2Entry.cpp#L85), [l02](../unreal/MGRemaster/Source/MGRemaster/Private/MGB2Entry.cpp#L108)

**Location** Inspection gate X 33400. Officer proxy at (33260, 650, 25).

**Trigger** Manual checkpoint interaction; actual eligibility and inspection transaction.

Start caption on manual check. Clearance follows the 1.2 s check and durable admission. Denied and interrupted variants remain in b2_officer_dialogue.csv.

[MGB2Entry.cpp · InteractB2Entry](../unreal/MGRemaster/Source/MGRemaster/Private/MGB2Entry.cpp#L70) · [MGB2Entry.cpp · TickB2Entry](../unreal/MGRemaster/Source/MGRemaster/Private/MGB2Entry.cpp#L90)

Areas `b2.personnel_approach`, `b2.receiving` · Beats `b2.identity`

**Check** Interrupt, repeat, leave from inside and return. Admission must never bypass a fresh inspection. · Work B2

### [cin.11.dozer](CUTSCENE_BIBLE.md#cin-11-dozer) · Bulldozer — industrial pressure

**Presentation prototype** · s11 · in world · 5 s target · 1/1 in source · [l01](../unreal/MGRemaster/Source/MGRemaster/Private/MGB2Drainage.cpp#L189)

**Location** 1F lane entrance, 34200 ≤ X < 34800 and −190 < Y < 190. Desk (35200, 660).

**Trigger** First unobstructed view towards the unparked machine from the safe 1F lane entrance while clear of alert.

View direction, an unobstructed camera ray and no alert allow one three-second caption per loaded world. Machine phases own native cues. The two-second follow-through is player time. The desk and roof locker commit separately.

[MGB2Drainage.cpp · TickDrainage](../unreal/MGRemaster/Source/MGRemaster/Private/MGB2Drainage.cpp#L166) · [MGB2Drainage.cpp · InteractDrainage](../unreal/MGRemaster/Source/MGRemaster/Private/MGB2Drainage.cpp#L292) · [MGB2Drainage.cpp · TravelWorksLift](../unreal/MGRemaster/Source/MGRemaster/Private/MGB2Drainage.cpp#L349)

Areas `b2.drainage`, `b2.weighbridge` · Beats `b2.works`

**Check** Look away, enter on the drain side, then face the machine. Compare motion and stock with the sightline cue omitted. · Work DOZER, B2

## Events awaiting presentation

### [cin.03.capture](CUTSCENE_BIBLE.md#cin-03-capture) · The door closes

**Gameplay event only** · s03 · full · 13 s target · 0/2 in source

**Location** Transfer (−4200, 0) → prison (−950, 0, −11). Compare 1/11 → 4/27.

**Trigger** Use the transfer point after the opening prerequisites, clear of alert, and save the confiscation snapshot before travel.

Snapshot before OpenLevel, then 0.8 s arrival fade with FromOpeningCapture. The proposed 13-second performance and both lines are absent.

[MGOpeningCampaign.cpp · InteractOpening](../unreal/MGRemaster/Source/MGRemaster/Private/MGOpeningCampaign.cpp#L243) · [MGOpeningCampaign.cpp · SaveOpening](../unreal/MGRemaster/Source/MGRemaster/Private/MGOpeningCampaign.cpp#L214) · [MGGrayFoxMission.cpp · InitializePlayerIfReady](../unreal/MGRemaster/Source/MGRemaster/Private/MGGrayFoxMission.cpp#L504)

Areas `opening.transfer`, `prison.snake_cell` · Beats `opening.capture`, `gray_fox.capture_and_control`

**Check** Deny during alert and fail the write. Compare stock, selections and prison spawn after success and after reload. · Work CAPTURE, INV

### [cin.05.quay](CUTSCENE_BIBLE.md#cin-05-quay) · A way out

**Gameplay event only** · s05 · in world · 6 s target · 0/1 in source

**Location** Tideworks freight lift (5360, 800), first interaction.

**Trigger** First successful freight lift interaction after reaching the quay and completing the exit breach.

MG_FOX_ESCAPE commits before the annex refresh. The current checkpoint caption differs from the proposed line. A second interaction is a separate choice.

[MGGrayFoxMission.cpp · TryInteract](../unreal/MGRemaster/Source/MGRemaster/Private/MGGrayFoxMission.cpp#L777) · [MGGrayFoxMission.cpp · ApplyAction](../unreal/MGRemaster/Source/MGRemaster/Private/MGGrayFoxMission.cpp#L674)

Areas `tideworks.quay` · Beats `tideworks.quay`, `gray_fox.escape_and_recovery`

**Check** Fail the lift save. Confirm no exit credit. Retry and walk east without starting the transfer. · Work PRISON, CIN

### [cin.06.armoury](CUTSCENE_BIBLE.md#cin-06-armoury) · The recovered equipment

**Gameplay event only** · s06 · in world · 5 s target · 0/1 in source

**Location** Recovery console (6100, −560), currently before the encounter.

**Trigger** Existing recovery transaction succeeds.

CommitAnnex now saves the restored stock, recovery flag and transmitter before refreshing the arena. InteractAnnex confirms the pickup only on success. The scripted line is still pending.

[MGAnnexCampaign.cpp · CommitAnnex](../unreal/MGRemaster/Source/MGRemaster/Private/MGAnnexCampaign.cpp#L151) · [MGAnnexCampaign.cpp · InteractAnnex](../unreal/MGRemaster/Source/MGRemaster/Private/MGAnnexCampaign.cpp#L222)

Areas `annex3.armoury` · Beats `annex3.recovery`

**Check** Fail recovery once, then retry and reload. Compare captured quantities, transmitter and gate state. Confirm no line on failure or repeat visits. · Work INV, GUNNER

### [cin.07.uniform](CUTSCENE_BIBLE.md#cin-07-uniform) · The uniform

**Gameplay event only** · s07 · in world · 5 s target · 0/1 in source

**Location** Pickup at (9750, −560). Change can finish anywhere private.

**Trigger** First successful private uniform change; not pickup.

The cache saves ownership before opening the landing. The wardrobe timer commits the worn outfit separately. A failed change keeps the old outfit. The first-change line and its presentation flag remain pending.

[MGAnnexCampaign.cpp · CommitAnnex](../unreal/MGRemaster/Source/MGRemaster/Private/MGAnnexCampaign.cpp#L151) · [MGPlayerCharacter.cpp · Tick](../unreal/MGRemaster/Source/MGRemaster/Private/MGPlayerCharacter.cpp#L147) · [MGGrayFoxMission.cpp · PersistUniform](../unreal/MGRemaster/Source/MGRemaster/Private/MGGrayFoxMission.cpp#L760)

Areas `annex3.uniform_room` · Beats `annex3.hidden_uniform`

**Check** Fail pickup, retry, interrupt a change, then fail the completed change and retry. Only a successful first change into the enemy uniform qualifies for a future line. · Work DISGUISE

### [cin.09.roof](CUTSCENE_BIBLE.md#cin-09-roof) · The horizon

**Gameplay event only** · s09 · in world · 6 s target · No scripted lines

**Location** Roof west deck X 17800–19000.

**Trigger** First entry into safe roof observation area after barracks.

Wind and crossing cues exist. No first-view or idle performance trigger.

[MGRoof.cpp · TickRoof](../unreal/MGRemaster/Source/MGRemaster/Private/MGRoof.cpp#L75)

Areas `upper.roof_deck` · Beats `upper.roof_journey`

**Check** Walk straight through, stop and return. Traversal must remain immediate. · Work ROOF

### [cin.09.hind](CUTSCENE_BIBLE.md#cin-09-hind) · Hind D — an interruption

**Gameplay event only** · s09 · in world · 5 s target · No scripted lines

**Location** Lookout X 19900–21470. Compare candidate 7/10.

**Trigger** First local aircraft warning when player reaches lookout.

Local observation and warning exist. The proposed silhouette reveal has no independent presentation binding.

[MGHindD.cpp · Tick](../unreal/MGRemaster/Source/MGRemaster/Private/MGHindD.cpp#L43)

Areas `upper.roof_lookout` · Beats `upper.roof_journey`

**Check** Test an unseen approach, disengagement and the separate departure. · Work HIND

### [cin.10.tank](CUTSCENE_BIBLE.md#cin-10-tank) · An unequal confrontation

**Gameplay event only** · s10 · in world · 6 s target · No scripted lines

**Location** Vehicle post X 29600–32800.

**Trigger** First view of vehicle post from safe threshold.

The local course owns cues and progress. There is no separate first-sight presentation.

[MGTankArena.cpp · TickTank](../unreal/MGRemaster/Source/MGRemaster/Private/MGTankArena.cpp#L76)

Areas `desert.vehicle_post` · Beats `desert.tank`

**Check** Enter, retreat and resume. No camera lock or automatic progress. · Work TANK

## Unbound proposals

Room numbers in this section refer to the [supplied edition](J2ME_ROOM_AUDIT.md). They are investigation points for playback. Any UE marks identify reserved space only. There is no callable scene. Text and room records can suggest a location without establishing the trigger or its order.

### [cin.12.impostor](CUTSCENE_BIBLE.md#cin-12-impostor) · The wrong man

**No runtime binding** · s12 · full · 11 s target · 0/3 in source

**Location** B2 basement 10/29, linked to 10/5 and Card 6 room 10/28. The UE blockout reserves (36000, −660) on the floor at Z −700.

**Trigger** Source-mapped impostor event, actual trap and prior evidence eligible.

Script 14, mode 1, guard 76 is bound to this room. It has no explicit room transfer in the decoded subset. Verify the initiating interaction, warning and consequence in playback. The two openings and desk are scenery only. Entering, speaking or taking a card must never substitute for the missing event.

**[Static candidate](J2ME_ROOM_AUDIT.md#contact-candidates)** Room 10/29 · object 90 · index 25 · possible message 140

**Reserved space only** b2.contact_room · [MGB2Drainage.cpp · CreateDrainage](../unreal/MGRemaster/Source/MGRemaster/Private/MGB2Drainage.cpp#L29)

**Check** Enter without evidence. Do not reveal the deception. · Work B2

### [cin.12.fire](CUTSCENE_BIBLE.md#cin-12-fire) · Fire Trooper

**No runtime binding** · s12 · in world · 3 s target · 0/1 in source

**Location** B2 basement near the north lift. Investigate 10/2 between 10/5 and 12/2.

**Trigger** Actual safe encounter introduction.

Actor 81 and script 20 occupy 10/2. The association with this encounter needs playback. After confirmation, use a first clear view from the entrance, retain control and let the player retreat.

**Check** Retreat without starting a camera sequence. · Work FIRE

### [cin.12.madnar](CUTSCENE_BIBLE.md#cin-12-madnar) · Madnar's condition

**No runtime binding** · s12 · full · 15 s target · 0/4 in source

**Location** B2 second floor, candidate 9/27 off 9/2. Compare the separate basement contact at 10/29.

**Trigger** Reach verified Madnar interaction; no Ellen rescue yet.

Messages 140 and 116 agree with the second-floor lead and family request. On confirmation, save the request and the log before allowing a skip. The basement contact cannot grant it.

**[Static candidate](J2ME_ROOM_AUDIT.md#contact-candidates)** Room 9/27 · object 90 · index 1 · possible message 116

**Check** Skip and re-read the request. No early cooperation. · Work MADNAR

### [cin.12.brad](CUTSCENE_BIBLE.md#cin-12-brad) · The BRADs

**No runtime binding** · s12 · in world · 5 s target · No scripted lines

**Location** B2 second floor, 9/4. Test the approaches from 9/1 and 9/5.

**Trigger** First safe actual encounter reveal.

A pair of actor 75 records, scripts 24 and 79 and radio row 260 coincide here. The supplied edition uses a different name. Confirm the pair in play before adding the first-view cue. No credit for looking.

**Check** Approach without sight of the pair. · Work BRAD

### [cin.12.resistance](CUTSCENE_BIBLE.md#cin-12-resistance) · A voice from inside

**No runtime binding** · s12 · codec · 8 s target · 0/2 in source

**Location** Two candidate introductions, 3/37 for Diane and 9/31 for Jennifer. Test them separately against radio rows 258 and 265–266.

**Trigger** Verified prisoner/intelligence event unlocks appropriate contact.

Rows 258 and 265–266 are distinct contacts. A room lookup alone cannot prove when each is earned. Preserve any earlier unlock, commit each introduction independently and play its line on a manual call.

**[Static candidate](J2ME_ROOM_AUDIT.md#contact-candidates)** Room 3/37 · object 87 · index 6 · possible message 121

**[Static candidate](J2ME_ROOM_AUDIT.md#contact-candidates)** Room 9/31 · object 87 · index 18 · possible message 133

**Check** Earn only one contact and check the other stays absent. · Work MADNAR, CODEC

### [cin.13.ellen](CUTSCENE_BIBLE.md#cin-13-ellen) · Ellen

**No runtime binding** · s13 · full · 12 s target · 0/3 in source

**Location** Building 1 return, candidate 4/29. Gallery checkpoints 34–35 connect 10/9 and 4/2.

**Trigger** Actual rescue interaction succeeds.

Check the actual route from the gallery and the Card 6 access condition. On verified rescue, save the result before playing the scene. Preserve the interaction after failed writes.

**[Static candidate](J2ME_ROOM_AUDIT.md#contact-candidates)** Room 4/29 · object 89 · index 2 · possible message 117

**Check** Failed writes must leave the rescue available. · Work MADNAR, TUNNELS

### [cin.13.madnar_return](CUTSCENE_BIBLE.md#cin-13-madnar_return) · The promise

**No runtime binding** · s13 · full · 14 s target · 0/3 in source

**Location** Return to 9/27 if playback confirms the same contact as cin.12.madnar.

**Trigger** Return to actual Madnar interaction after validated Ellen rescue.

Message 139 is the only entry in the 115–140 sequence without a matching placed contact index. Test a conditional response after the rescue. Do not invent a second scientist location.

**Check** Try returning before and after rescue. Verify skip parity. · Work MADNAR

### [cin.14.false_order](CUTSCENE_BIBLE.md#cin-14-false_order) · A discrepancy

**No runtime binding** · s14 · codec · 4 s target · 0/1 in source

**Location** Two possible calls at 11/2 and 14/1, on either side of checkpoint 40.

**Trigger** Verified original contradictory-order event, actual evidence and reversible route available.

HQ rows 210 and 211 refer to different choices. Check their consequences separately before deciding which supports this scene. Keep both physical paths independent of listening.

**Check** Continue with the radio closed. Physical facts stay unchanged. · Work FINAL, CODEC

### [cin.15.duck](CUTSCENE_BIBLE.md#cin-15-duck) · Coward Duck — the people in the room

**No runtime binding** · s15 · in world · 6 s target · 0/1 in source

**Location** East room 14/28 off 14/3. Check the B2 water passage to 14/0 and checkpoint 38.

**Trigger** Source-mapped hostage encounter safe observation trigger.

Radio row 270 names the encounter and the captive connection. Actor 82 and scripts 21 and 49 share the room. Resolve the edition naming difference before binding the first-view cue. Do not infer a rescue from it.

**Check** Verify that looking alone cannot alter hostages or Card 8. · Work DUCK

### [cin.15.escape_intel](CUTSCENE_BIBLE.md#cin-15-escape_intel) · The way out

**No runtime binding** · s15 · in world · 6 s target · 0/1 in source

**Location** The relevant captive interaction at the east room. Test 14/28 separately from the approach.

**Trigger** Verified prisoner rescue with escape clue.

Three captives share 14/28. Index 20 is the candidate for the direction clue. Compare message 135 with radio row 270. Save this clue only for the relevant rescue and keep it readable if skipped.

**[Static candidate](J2ME_ROOM_AUDIT.md#contact-candidates)** Room 14/28 · object 87 · index 20 · possible message 135

**Check** Reload without listening and read the same clue. · Work DUCK, CODEC

### [cin.16.tx55](CUTSCENE_BIBLE.md#cin-16-tx55) · TX-55 revealed

**No runtime binding** · s16 · full · 11 s target · 0/1 in source

**Location** B3 lower floor. Checkpoint 43 connects 15/5 to 15/6.

**Trigger** Reach verified observation point before sabotage; real route and safe camera.

Check the threshold against script 41 on entry and script 22 in 15/6. Establish its order relative to the prisoner, then use the safe observation point for a skippable reveal with no objective credit.

**Check** Approach and skip without objective credit. · Work TX55

### [cin.16.prisoner_reveal](CUTSCENE_BIBLE.md#cin-16-prisoner_reveal) · The final prisoner

**No runtime binding** · s16 · full · 12 s target · 0/2 in source

**Location** B3, candidate 15/26 off 15/4. Inspect both before and after the directive at 15/0.

**Trigger** Source-confirmed identity revelation and actual prerequisite event.

Message 138 contains the identity revelation. Distinguish it from the interrupted radio lead at 14/27. Only the verified conversation can persist the fact for later calls.

**[Static candidate](J2ME_ROOM_AUDIT.md#contact-candidates)** Room 15/26 · object 87 · index 23 · possible message 138

**Check** Try early calls and older saves. No disclosure. · Work TX55, FINAL

### [cin.17.final_order](CUTSCENE_BIBLE.md#cin-17-final_order) · The order that must not be obeyed

**No runtime binding** · s17 · codec · 4 s target · 0/1 in source

**Location** B3, 15/0. Test entry from 15/4 before the final facility. The stage label is provisional.

**Trigger** Actual source-mapped final directive and available legitimate continuation.

HQ row 212 is present here, alongside a separate contact at row 269. This may move the directive earlier than stage 17. Verify conditions in play, keep real controls intact and record refusal separately.

**Check** Ignore the call. Verify real pause and quit remain available. · Work FINAL, CODEC

### [cin.17.confront](CUTSCENE_BIBLE.md#cin-17-confront) · Big Boss

**No runtime binding** · s17 · full · 15 s target · 0/2 in source

**Location** B3, 15/7. Test entry from 15/6 before the link to 17/0.

**Trigger** Verified confrontation prerequisite; safe starting position.

Actor 83, scripts 23 and 59 and radio row 264 coincide here. Confirm the preceding revelation and safe start. Skip and natural completion must restore the same view, control and health.

**Check** Match skip and natural start, including control and health. · Work FINAL

### [cin.17.escape](CUTSCENE_BIBLE.md#cin-17-escape) · The escape begins

**No runtime binding** · s17 · transition · 3 s target · No scripted lines

**Location** Compare the exit from 15/7 with arrival at 17/0 and the passage to 17/1.

**Trigger** Verified irreversible countdown transaction after correct preceding state.

Check scripts 59 and 60 to locate the actual start event. Persist the start once and begin elapsed time on the playable handoff. A reload must preserve spent time.

**Check** Interrupt and reload. Check elapsed time cannot be reset. · Work FINAL

### [cin.17.epilogue](CUTSCENE_BIBLE.md#cin-17-epilogue) · Beyond the fortress

**No runtime binding** · s17 · full · 14 s target · No scripted lines

**Location** Beyond the final exit from 17/2 to the terminal port 99/3.

**Trigger** Actual escape success committed.

The terminal port is a boundary, not proof of the success condition. Confirm escape success and commit completion before rolling the ending. Keep credits independently skippable.

**Check** Skip, reload and confirm the same end state. · Work FINAL

## Maintenance

Review the scene register, bible and bindings together. Run `python tools/validate_cutscene_register.py --write` to refresh links and CSV, then run without flags to check them. Native footage, performance, audio and save testing remain separate.
