# Issue and fix log

The [spreadsheet-compatible fix log](../data/fix_log.csv) is the source of truth for specific failures, missing functionality and verification work. The [delivery tracker](REMAKE_TRACKER.md) continues to own work-package dependencies. The two are linked by stable backlog IDs. Open in Excel, Sheets or GitHub's CSV viewer; do not maintain a separate unsynchronised copy.

Sort by Priority then Status. P0 prevents a verified release or build; P1 affects progression or major systems; P2 affects quality or secondary scope; P3 is polish. "Open" is actionable, "Blocked" has an external prerequisite, "In progress" is being addressed, "Ready to verify" means a source change exists but its required acceptance is outstanding. "Closed" requires a revision and explicit verification evidence appropriate to the acceptance criterion. Preserve closed rows and IDs. Do not mark missing work as a reproduced defect, or portable tests as a native playtest.

For each reported failure, add a unique ID, affected backlog package, build/revision, reproduction and evidence in the summary/reference, next action, acceptance, verification type, responsible role and date. Update the same row after a fix; record a revision or test-run link and the verified result. Run python tools/validate_fix_log.py before committing. The public source gate includes this validator. A clean structural validation is not proof that any issue is closed.

First action: run the current UE5.9 diagnostic build and capture the earliest fatal diagnostic if it fails. See [campaign acceptance](CAMPAIGN_ACCEPTANCE.md).

Post-implementation review findings belong here as individual issues linked to the originating review ID in [production_review.csv](../data/production_review.csv). Parent issues FIX-027–036 remain open until all linked reviews and resulting blockers have been verified; do not duplicate existing defects merely to count them twice.
