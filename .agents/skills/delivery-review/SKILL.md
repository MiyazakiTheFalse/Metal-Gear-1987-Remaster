---
name: delivery-review
description: Choose next priority, validate changes, update tracker and report readiness without overstating evidence.
---
Read data/remake_backlog.json and relevant dependencies; P0 build first. Do not use generated docs/REMAKE_TRACKER.md as status authority. Run targeted validators; regenerate tracker with python tools/validate_remake_backlog.py --write after backlog edits. Separate source review, portable tests, native compile, integrated capture and player tests. Record blockers and next smallest action. Do not mark done until Doctrine 000 gates are met. Keep reports to changes, evidence, blockers and next priority.
