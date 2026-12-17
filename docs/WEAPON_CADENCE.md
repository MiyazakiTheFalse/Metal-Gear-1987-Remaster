# Handgun and SMG — prototype encounter tuning

The handgun is the deliberate single-shot choice; the SMG offers faster follow-up input at the cost of noise and more stock per ordinary guard. This is an abstract game balance contract, not a simulation of real-world weapons. Existing authored boss contact and recovery windows remain unchanged. The silencer remains handgun-only.

The recovery timer starts only when a round is actually consumed. Aiming at cover, an empty magazine, a closed menu or an invalid shot cannot spend stock or produce false firing feedback. Releasing or re-pressing fire, switching equipment and toggling aim cannot bypass recovery. A stalled frame cannot accumulate multiple shots. Continuous input is cancelled by existing obstruction, aim, UI and death checks.

## Acceptance

Use both weapons at 30, 60 and 120 FPS; compare a single ordinary guard and authored bosses. Test held input, button spam, weapon swap mid-recovery, aim release, blocked muzzle, empty stock and recovery after a UI interruption. A blocked shot never consumes a round. Compare quiet handgun and SMG alert escalation, and retreat to existing reserves. Measure encounter pacing and player preference in UE before declaring balance complete.

No new placement, save schema or progression requirement; no native verification claimed.
