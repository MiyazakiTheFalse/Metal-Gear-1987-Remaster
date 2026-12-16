# DOCTRINE 007 — Design register and difficulty
Status: binding design and review policy; initial register is a non-exhaustive source audit, not a claim of completed balance. Subordinate to Doctrine 000.

## Authoritative tables
- [Design register](../data/design_register.csv): stable IDs, what/when/where/who/why/how, alternatives, risk, source, implementation, Normal test, verification.
- [Balance contracts](../data/balance_contracts.csv): explicit Normal baseline targets, stress cases, acceptance criteria, measured results and evidence status.
- Existing area and beat contracts remain authoritative for geometry and audiovisual/state details; link their IDs rather than silently replacing them. Where the register differs from runtime, record the discrepancy, investigate, and reconcile before marking verified.

## Difficulty philosophy
The reference is MGS Normal: stealth is the primary strategy, readable patrols and information support planning, mistakes escalate rather than automatically end a run, and optional equipment provides tactical options rather than mandatory grinding. The original 1987 game remains authoritative for mandatory progression once the target J2ME edition is verified. Later-series additions cannot bypass it. No arbitrary guard count, timer, reaction range, or damage value is treated as canon. See Konami's official [MG2 alert manual](https://metalgear.konami.net/manual/mc1/mg2/pc/en/page08.html), [MGS1 HUD manual](https://metalgear.konami.net/manual/mc1/mgs1/pc/en/page08.html), [MGS2 alert manual](https://metalgear.konami.net/manual/mc1/mgs2/pc/en/page12.html), [MGS2 Normal infiltration guide](https://metalgear.konami.net/manual/mc1/mgs2/pc/en/page26.html) and [MGS3 item manual](https://metalgear.konami.net/manual/mc1/mgs3/pc/en/page22.html).

## Review procedure
1. Register the entity before authoring. For each item instance distinguish its acquisition placement from its underlying item definition. For guards record actual route, starting phase, cue, escape or counterplay. For every required gate show a legal preceding acquisition or trigger.
2. Verify static reachability, dependency order, occlusion, required resources and save/load first. Then test matched scenarios with and without optional equipment. Preserve a weapon-free path where appropriate.
3. Tune the Normal baseline from actual engine runs before adding other modes. Easy/Hard adjust tolerances, pressure and resource margins, not canonical puzzle dependencies. Accessibility is independent of difficulty.
4. Capture trial data: build commit, room, route, equipment, difficulty, controller, frame rate, player familiarity, completion, alerts, deaths, retry count, time and failure reason. Record evidence links and deviations. Proposed thresholds are hypotheses, not measured results.
5. Use unfamiliar and experienced players. Diagnose whether failure arose from execution, a misunderstood cue, inaccessible counterplay, or a defect. Fix comprehension/bugs before making encounters easier.
6. Mark Source checked, Engine tested and Packaged playtested only with corresponding evidence; never promote a row based on this CSV validator. The first balance audit prioritises prison observation and recovery, all three Tideworks routes, tagless Vale transfer, the yard race and four yard solutions, then wardrobe and UI. Future bosses, original keycard locations and hazards remain blocked on source verification.

Run `python tools/validate_design_register.py` before design review; this only checks structure and allowed status labels. A future CI check should reject new player-facing objects without linked register rows after the baseline audit is completed. The seed does not pretend to enumerate all geometry, future rooms, or original item locations.
