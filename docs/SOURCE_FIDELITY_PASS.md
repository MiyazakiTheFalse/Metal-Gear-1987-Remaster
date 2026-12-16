# Source fidelity: late campaign verification pass

The target is Connect2Media J2ME 3.3.0 (a1). The original archive is private and was not accessible during this pass. Earlier room, contact, script and radio observations are consolidated here as candidates, not newly reproduced evidence. Do not promote a gate because a static exit or item row exists. In particular the stage labels and MSX comparative story order may not match this edition.

| Case | Stage | Primary question | Fix |
|---|---|---|---|
| SF-01 | s12 | Card 6, false meeting and north basement lift | FIX-006 |
| SF-02 | s12 | Fire Trooper candidate | FIX-016 |
| SF-03 | s12 | Scientist and independent resistance contacts | FIX-017 |
| SF-04 | s12 | Paired opponent and Card 7 | FIX-018, FIX-006 |
| SF-05 | s13 | Ellen and gallery return | FIX-017 |
| SF-06 | s14 | Desert and two separate HQ calls | FIX-019 |
| SF-07 | s15 | Water approach | FIX-020 |
| SF-08 | s15 | Detention encounter, three contact candidates and Card 8 | FIX-021, FIX-006 |
| SF-09 | s16 | Prisoner revelation and directive timing | FIX-004, FIX-005 |
| SF-10 | s16 | TX-55 threshold and original event | FIX-004 |
| SF-11 | s17 | Confrontation, escape and terminal boundary | FIX-005 |

## Run on the original archive

```powershell
python tools/trace_source_fidelity.py $env:MG_J2ME_ARCHIVE
```

Set MG_J2ME_ARCHIVE to the previously supplied ZIP or exact (a1) JAR. The tool reuses the existing digest-checked decoder. It compares recorded candidate actor counts, scripts, contacts, radio rows and static edges. It lists all numbered-card pickup candidates, including variants 6 and 7 for Cards 7–8, and explicitly retains unknown variants. A missing pickup does not establish that a card is absent; it may be an event award. Static paths do not imply an open door. Review all mismatches rather than silently changing the expected result.

The local output under ignored content/source_fidelity/ includes static_report.json and playback_observations.csv. The latter is created only once, so a repeat audit never overwrites witnessed observations. Fill actual room, equipment, event, checkpoint/reload and negative-test evidence for each question. Keep original assets, dialogue, raw code and private evidence off GitHub. A verified observation can inform an authored adaptation only after review against the exact edition and current save/runtime contracts.

The public source gate exercises synthetic candidates, mismatch reporting, wrong-edition rejection and worksheet preservation. No canonical event was implemented or promoted in this pass. FIX-003 remains blocked on source playback; FIX-006 remains open. Native build is an independent requirement.
