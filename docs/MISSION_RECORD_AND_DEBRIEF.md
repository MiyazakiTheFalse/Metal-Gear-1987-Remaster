# Mission record and debrief — FIX-043

## Series precedent

The [original MSX manual](https://metalgear.konami.net/manual/mc1/mg1_msx/pc/en/page08.html) ties class to prisoner outcomes. [Peace Walker's official results manual](https://metalgear.konami.net/manual/mc2/mgspw/xbox/en/page18.html) separately reports clear time and overall performance, including kills and alert phases. These are different systems. Keep the original class and capacity mechanic independent of later-series-inspired results. Do not import another game's grade thresholds as source facts.

Doctrine 024: the record should reveal how the player approached the mission, not impose a single solution or reward repetitive activity. Rescues and discoveries are worthwhile in themselves. Observed statistics precede evaluation; no performance grade, codename, achievement, reward multiplier or new rank threshold is implemented.

## Implemented source contract

| Field | Definition |
|---|---|
| Guard sightings | Confirmed visual contact from an ordinary guard, once per continuous memory episode; multiple guards can count independently. Not a whole-game alert-phase total. Noise, suspicion or damage without visual confirmation does not count. |
| CCTV alarms | Actual camera alarm transition, not scan frames. |
| Reports | Completed existing mercenary reports, even if no teammate eligible. Cancelled reports do not count. |
| Rounds | Actual spent handgun/SMG rounds, not inputs or dry fire; includes missed shots and optional trials. Excludes specialist resources. |
| Knockouts | Successful temporary ordinary guard incapacitation events, not unique people. A later legitimate knockout can count again. |
| Guard defeats | Ordinary guard permanent session defeat through player-attributed damage; securing a temporary down encounter does not add a defeat. Not a complete kill total. |
| Field time | Accumulated active field simulation seconds; excludes intro, journal, Codec and equipment windows. Not wall-clock clear time; excludes Transfer 047 and discarded attempts. |
| Class, rescued, harmed | Existing durable rank/registered prisoner state; no independent stat farm. |
| Optional kit | Four existing durable ownership flags: waders, binoculars, silencer, box. A limited exploration indicator, not overall map completion. |

The mission log displays the record. Game Over displays the current failed attempt record without saving it. Checkpoint writers (opening and field) store an additive versioned snapshot; legacy/unrecognised record data starts a visibly partial history. Accepted checkpoint restore alone owns the record, including capture and the Transfer 047 return (freight modifies the existing save rather than replacing the record). Practice is Normal in its own save and explicitly labelled. A fresh deployment starts a new record. Count saturation and nonfinite timing are guarded. Repeated save attempts serialize the same current values; failed writes do not create a new durable record. Continue discards post-checkpoint actions, including time, in line with the existing checkpoint branch model. Do not advertise a no-alert or no-kill run across legacy, unsupported systems or retries.

## Final results design — not yet implemented

When the actual canonical finale and successful ending are verified, use a dedicated dossier after the epilogue with mission outcome, mode, class, tracked actions, discoveries, source-complete rescue outcomes, and separately labelled attempts/continues and elapsed time. Add missing dog, hazard, specialist, boss and other relevant events before presenting universal totals. Establish unique event identity where required. Keep failed branch and practice history separate. If performance codenames or challenge grades are eventually included, validate criteria across difficulty, route, mandatory events and assist policy; do not punish exploration, Codec use or accessibility. No practice exit or rehearsal completion may trigger mission clear. Present an explicit return to title and retain final checkpoint semantics.

## Acceptance

Portable tests cover counter bounds, sight latch, nonfinite and inactive time, legacy and invalid snapshots and restoration of a committed snapshot. Source integration tests check both checkpoint writers, event sites and displays. Native tests must exercise actual actor events, simultaneous guard sightings, cancelled versus completed report, camera rearm, failed writes, save/reload and legacy, practice/transfer isolation, and readability at 720p/1080p. Actual ending and full results remain blocked on source fidelity and native playtesting. No rank or measurement result is claimed from the prototype.

## Bounded field journal — follow-on to FIX-043

The journal uses existing J / D-pad Up: open intelligence, advance through pages of at most five lines, then separately labelled mission record, then close. Current earned information is assembled without new save fields or progression; a shrinking list clamps the display and the next press closes when past the end. The rescue status remains visible on each page. Codec and equipment take visual priority; no camera seizure or change to the live field simulation. The panel retains its existing bottom subtitle clearance and measures text width to avoid horizontal overflow. The meaningful choice is whether to review an earned clue or progress record before taking the next route; this is not a new navigation mechanic or a reward. Long text may become too small: real 720p/1080p and Deck readability, controller conflicts, state changes while open and overlap with contextual overlays require native UX acceptance. Portable coverage enumerates 651 combinations of intelligence/record lengths and proves complete traversal, bounded rows, closing and shrinkage. No final debrief, grade, canonical flag or native claim. Related: REV-ALL-UI, FIX-043, Doctrine 024, P02/P10/P17/P18.

## Optional escape drill result — source prototype

A separate local rehearsal result uses only the actual committed practice run: confirmed north/south/both markers, active seconds and remaining seconds. It does not represent campaign results, total clear time, kills or rank. Results are not displayed before the existing completion save succeeds and detailed session timing is never invented on reload. The actual final dossier remains blocked pending source-verified campaign completion. MGS-17, REV-S17-UI/UX/PACE/CIN, FIX-043.

## 17 December — authored final report

Separate durable campaign extraction record is the sole gate for the completion screen. The short original text epilogue and report show TX-55 offline, successful extraction, route and active escape seconds, plus existing four scoped record lines (field time, class, sightings, camera alarms, reports, knockouts, guard defeats, rounds, rescued/harmed and optional kit). Discarded attempts excluded, partial history labelled, no universal kill/alert totals, rank grade or invented retries. Freeze record after commit; return to title using existing paused confirm binding without mutating save. Resume from completed checkpoint returns to report. No practice or expired run can open it. This is a source-level text epilogue, not final cinematography/credits or VO. Native validation and exact source ending comparison pending.

FIX-044: final report is frozen; the live clock cannot overwrite the pre-run snapshot except through the proposed extraction transaction. Verify actual slot bytes, discarded attempts and completed reload natively.
