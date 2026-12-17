# Exact keycard ownership across the campaign

## Design intent

A numbered door rewards a specific discovery, not an abstract access rank. Earlier cards remain usable after later discoveries. Capture removes access; gear recovery restores only earned opening cards. Practice does not inherit opening progress. Reload reconstructs Cards 1–6 from validated milestones, never from a selected inventory slot, a UI label, or the presence of a pickup actor. Cards 7 and 8 stay locked until their source-led encounters and return routes are implemented.

## Implementation

- `Keycards::FieldMask`: engine-neutral ownership contract. Gear recovery is a prerequisite; opening cards also require campaign mode.
- `UMGEquipmentComponent::RestoreCardMask`: reconcile all eight stable card IDs, including clearing absent cards and invalid selections.
- `InitializePlayerIfReady`: restore the full mask before restoring equipped IDs. Existing durable pickup transactions and mission-owned door gates are unchanged.
- Opening restore clears cards from later areas. No new save fields or mandatory gates. Do not replace individual live pickup transactions with this restore-only method.

## Acceptance

The portable rule test covers 256 milestone combinations plus the existing exact-door and failed-write matrices. On a native build, collect Cards 1/2, capture, recover equipment, collect Cards 3–6, reload each checkpoint, and revisit earlier doors. Check that confiscation denies access, practice grants no opening cards, and a missing Card 5 cannot be substituted by Card 6. Fault-inject saves at each pickup and verify the physical cache and ownership roll back together. Test a stale equipped ID for Card 7/8, then verify the inventory window falls back to NONE.

No native build or playtest is claimed by this change.
