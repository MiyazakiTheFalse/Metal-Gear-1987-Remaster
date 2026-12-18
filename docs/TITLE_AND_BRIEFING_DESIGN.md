# Title, mission briefing and Continue

The front end should establish 1995, FOXHOUND, Outer Heaven and the objective, not a generic launcher. The title uses original restrained dossier typography, black/green and clear focus. No copied logo artwork or audio. It is a source HUD prototype, not a finished title scene.

## Flow

- Default launch and explicit Title option show an isolated title world. No mission is spawned and field input is not bound. Up/down or D-pad navigates; Enter/A selects; Escape/B cancels a subpage. Selection skips disabled Continue.
- Continue is offered for a readable save object with recognised schema (1/2); the mission still validates actual progression on load. Missing, unreadable or structurally invalid checkpoints cannot silently turn into writable fresh games.
- New Game with any existing campaign file requires confirmation, then a briefing deployment. A byte-for-byte backup to a unique GrayFoxBackup slot is verified by readback before replacement is permitted. Failure returns to title without writing the original. This is not a backup browser or an atomic filesystem replacement guarantee.
- Briefing is optional and replayable independently; no mission state changes. New deployment briefing gives context, missing operative and stealth objectives without spoiling the rescue puzzle. Existing opening cinematic remains separate.
- Rescue Practice starts or resumes the independent GrayFoxPracticeV1 slot. Transfer 047 receives the same practice option and writes/returns to that slot; standalone freight modes retain their existing behaviour. Legacy GrayFoxSliceV1 stays the campaign Continue slot (including old practice checkpoints); no automatic migration or deletion. An invalid practice save is protected and currently needs manual backup/recovery.
- Game Over Continue reloads the appropriate slot or initial state; Exit returns to title. F9 is non-destructive reload, F10 returns to title without saving unsaved progress. Explicit Quit from title requires confirmation.

## Acceptance

Portable state tests cover title/field route option combinations, selection, disabled Continue, confirmation/cancellation, briefing, deployment, practice and duplicate confirmation. Source integration tests check backup and route wiring, not actual save I/O. Native test clean launch, all menu pages, keyboard/controller input exclusivity, missing/legacy/corrupt and invalid checkpoint, backup I/O failure and readback equality, successful New Game, practice/Transfer 047 return and byte-preservation of campaign, Game Over both choices and no accidental save writes. Confirm actual title load and no mission actors. Capture 720p/1080p and repeat packaged. Difficulty and settings remain unimplemented; final title art/music/animation and mouse navigation are future review work. No claim of native verification.

## Difficulty and Options

New Game now leads through difficulty selection before briefing deployment; Continue restores the saved profile rather than allowing a silent change. Options offers camera sensitivity, invert vertical look, incoming hint prompts and radar assist, saved independently in local user configuration. Up/down and Enter/A navigate/change; Escape/B returns. See Doctrine 018 for exact provisional profile and limitations. Earlier statement that difficulty/settings are entirely unimplemented is superseded.

## Normal field pause — source implementation

Escape or controller Menu opens a real engine pause during ordinary deployment; it does not turn Codec or inventory into a pause or compete with a cinematic/failure screen. Resume returns to the same live simulation. Return to title requires explicit confirmation and warns of unsaved progress; no checkpoint write/delete. Cancel pending equipment selection and held aim/fire/sprint so a release during pause cannot cause a stuck input. Confirm on release to avoid the same controller button becoming melee on resume. Existing posture and encounter state remain; freeze rather than reset timers. Escape/Menu cancels the exit confirmation or resumes. Native verification: input bindings, actual pause and resume during alert, evasion, hazards and timed escape, held triggers, controller A release, title/practice isolation and checkpoint byte preservation. No native acceptance claim.

Pause Options uses the same seven operator preferences and renderer as title. A matched press/release inside the current pause session is required; a held confirmation predating pause or cancelled by Back cannot change settings or resume. Back returns to pause menu; no campaign writes or difficulty change. Native test changing audio, radar assist and look during alert, then resume without losing progress.

## Signature title direction — The Birth of a Legend

Binding [Doctrine 026](DOCTRINE_026_DYNAMIC_VISUAL_IDENTITY.md) defines original layered coastal/fortress hero composition, fixed responsive navigation, slow atmospheric loop and later original title score/hero assets. Implemented first graphic title foundation using existing isolated title HUD; no art-driven control delay or save state. Presentation motion is optional. Native and final hero art/wordmark/score/attract film not complete.

Original title theme source prototype: 16-second generated score study, shared Music / Score gain, no overlap with gameplay; requires native import and listening review. This is not the final score or an attract film.

The title now has original generated hero illustration and custom wordmark assets via /Game/Title. The static illustration supports existing bounded atmospheric motion, without altering menu focus, confirmation or checkpoint handling. Source generator and texture module provide reproducible content preparation; native screenshot and final hero model remain pending.

## 17 December — isolated depth lookdev

Contract system.dynamic_visual_identity, Doctrine 000/024/025/026 and specialists 003/004/017/018; MGS-16/19/21/27; P02/P07/P09/P13/P16/P17/P21/P22; REV-ALL-ART/UI/CIN/PACE. The isolated menu's existing hero field now composites a separately authored far coast/fortress plane and transparent near operative/cliff plane with a restrained atmospheric layer between. Both are generated at 1600 square from original geometric art; no external assets. The near plane moves at a greater bounded amplitude than the far plane to convey distance, not gameplay state. Shared 94% UV overscan preserves aspect ratio and avoids blank edges; 32-second loop and centred still frame with reduced motion. Both textures must exist for the layered composition; otherwise use the existing flat texture or procedural fallback. Narrow view and subpages retain their existing layout. No new actor, render target, input, mission flag, save or audio authority. Keep menu focus instant and stable; no forced intro, attract film or artificial delay. Counterexample: a moving menu, a fake surveillance read, or a partially loaded transparent scene must not obstruct Continue. Native test alpha edges, compositing, missing layer fallback, 720p/1080p/ultrawide, motion preference, controller, transition and frame-time/texture memory; two extra 1600-square inputs add roughly 19.5 MiB of raw RGBA before compression/mips. This is 2.5D source lookdev, not a finished 3D title scene or native visual sign-off.

Source reconciliation: corrected PR #31 passed run 50137273667 after refreshing two cinematic source anchors. Parallel draft PR #30 overlaps this package; review its unique three-plane/composition changes before choosing a single title implementation. This stack follows corrected #31; do not merge both variants indiscriminately. Native comparison remains outstanding.

## 18 December — original raster art preference

The title now prefers the two versioned original cinematic coastal station / transparent wet rock and grass PNGs in `/Game/Title/coast_far_v1` and `/Game/Title/coast_near_v1`. Both must load, otherwise the previous prototype pair loads together, then flat/procedural fallback. The same 32-second bounded parallax, atmosphere, reduced-motion centre, menu layout and input remain authoritative. Artwork is original, no existing character or logo. Source integration only; native colour, alpha, crop, frame-time/memory and final 3D lookdev pending. See [replacement contract](PRODUCTION_ART_REPLACEMENT.md).
