# Durable equipment collection

## INV · A checkpoint owns the change

The first sign of success should be trustworthy. A player who sees a room open can go through it immediately. A player who sees a save error should still have the same item, selection and route to try again. This is an original reliability rule for existing interactions under Doctrines 010 and 021. The placements, costs and controls stay as authored.

### What and when

| Existing interaction | Prerequisite and proposed change | If writing fails |
|---|---|---|
| Six native caches | The opening handgun and ration, silencer, binoculars, box and utility SMG each grant stock and a collection flag together. | Keep the actor and previous stock. |
| Service credentials | Both Tag III sources grant the same credential. Keep the seal, record, station, shutters and crew line in step with their checkpoint. | Leave the control available. Retry an automatic arrival only while the player is still there. |
| Annex recovery | Return captured stock with empty selections in the campaign. Practice keeps its fixed kit. Only campaign recovery introduces the transmitter. | Keep the kit confiscated and the arena closed. |
| Annex and barracks victories | A defeated encounter proposes a single exit milestone. | Keep the exit closed and the defeated actor inactive. Show the pending checkpoint and retry without replaying the fight. |
| Card 3, store and panel | Each step follows its predecessor. The panel consumes the single store item and clears its selection. | Keep the cache or panel, the previous quantity and the selected item. |
| Coveralls and enemy uniform | Collecting a garment grants ownership. Wearing it requires a separate uninterrupted change. | Leave an uncollected garment in place. A failed change keeps the previous outfit and ends the timer. |
| Six renewable reserves | Check local access, ownership, confiscation and the existing four-unit minimum shortfall before filling to the current class cap. | Keep the exact previous count. The same reserve accepts another attempt. |
| Transmitter | Using the selected item removes both the mission flag and the item. | Keep it selected and active. |

### Where and who

The mission controls progress and checkpoint writes. The equipment component controls quantities and selections. The player owns the wardrobe and its change timer. The existing area actors reflect committed progress. No new actor, item ID, input, travel option or save field is needed.

| Reserve | Existing anchor in centimetres (x, y) | Local condition |
|---|---|---|
| Yard | −8450, 650 | Opening ownership milestone |
| Armoury | 6100, −560 | Recovered gear before the first victory |
| Landing | 10900, −720 | Uniform room cleared |
| Service | 12100, 1900 | Existing clearance and alert checks |
| Utility | 14000, −680 | Local supply hold cleared |
| Roof | 20050, −700 | Roof access, far side of bridge and clear alert |

The gallery locker, annex caches and panel keep their original approach and visibility checks. The desert lorry and specialist stores have their own replenishment rules. The optional transfer keeps its existing checkpoint validation.

### How and why

For a single stock entry, save the proposed count synchronously and restore the previous value on failure. For changes that can invalidate the current selection, snapshot the equipment arrays, selections, windows, confiscation and feedback together. Stage the mission flag inside the same transaction. The save callback must never refresh actors or recursively award equipment. Refresh collision, remove a cache, leave cover or play the success cue only after acknowledgement.

The same input retries a failed pickup. A written error and the existing denial sound replace the reward cue. A victory has no repeatable pickup, so the game retries at three-second intervals and keeps the objective visible. One error cue per outage avoids a sound every frame. While a victory is pending, other checkpoint changes and departure for Transfer 047 are declined. The player can retry them after the save succeeds. This protects the last checkpoint from recording spent stock without the victory. There is no new camera cut, pose, forced pause or change to enemy awareness.

### Evidence and playtest

Portable tests exercise rejected, failed, retried and duplicate changes with an injected save callback. Test the same sequence on a disposable Unreal save with keyboard and controller. At each failure compare the previous checkpoint with live stock, selection, clothing, collision and visible prompts. Restore writes, retry, reload and compare again. Check a transfer round trip and both campaign and practice recovery. Confirm the pending objective stays readable through several retries and the exit opens once. Native disk I/O, engine collision, sound and packaged play remain unverified.

## Doctrine 025 — iconic acquisition (MGS-26)

Doctrines 002/006/010/016/017/018/019/024/025; P04/P05/P16/P17/P18. Use existing physical caches, earned access and actual item effects. Explicit acquisition notification only after the owning checkpoint commits; an original short cue and fit-to-width two-line item feedback reuse the existing 2.6 s slot. No modal, pause, automatic equipment change, new inventory state or compulsory inspection. Later warning/denial may overwrite the notice; manual inventory remains authoritative. The first mine award is distinct from later refills; normal supplies and switches use ordinary feedback. Opening ventilation previously changed mask/ration ownership, flags and world before saving: composite mutation and Keycards::Commit now roll back stock and milestone on failure, with world refresh and success feedback only after commit. Portable test models all three actions, failed write and retry. Existing calls for opening, annex, upper wing, roof/courtyard, vehicle, works and later kit use explicit post-commit presentation. Cards 7/8 and unverified original placements remain protected. Verify every actual cache, full stock, failure/retry, repeat, confiscation and reload; test 720p/Deck, mute, input overlays, and native cue import. Physical asset silhouette and inspection improvements still require native art review. REV-ALL-UI/UX/SOUND/DRESS/ART; FIX-010/041. No native acceptance claim.

## Equipment selection interruption contract — MGS-08 / INV

Doctrines 010/018/019/024/025; P05/P17/P18. Only releasing the input for the currently open window confirms an available highlighted entry. Opening the other window cancels the unconfirmed highlight; closing for Codec, cinematic or Game Over also cancels. A stale release is ignored (no misleading select/deny cue, no time-scale mutation). Reopening the same held window does not reset the highlight. Actual equipped ID, save format, inventory limits and the existing time-slow policy remain unchanged. Portable tests cover all eight open/release/availability combinations and a cancellation/release sequence; source adapter assertions cover both windows and interruptions. Native keyboard/controller overlaps, input focus, remaps, time dilation, capture and restore still need tests. FIX-010/033; REV-ALL-UI/UX.
