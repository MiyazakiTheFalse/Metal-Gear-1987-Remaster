# Legacy Protocol — Shadow War metagame
Status: proposed design; no implementation or balance verification. See [Shadow War](SHADOW_WAR_MULTIPLAYER.md).

## Loop
Deploy, outsmart opponents, earn XP and commendations, unlock legendary operatives, master characters, develop Mother Base and contribute to Global Shadow War. Start as unnamed recruit. XP unlocks possibilities, not superiority. No paid power, expiring battle passes or mandatory grind for private play.

## Career XP
Provisional event awards: undetected objective 500; extraction 350; match win 300; prevent extraction 300; match completion 200; interrogation 150; successful deception 100; rescue 100; neutralisation 50. Server-verified events, unique objective IDs, diminishing repeated-action rewards, participation checks and anti-collusion review. No XP for private sandbox overrides. Reward team contributions and nonlethal wins. Rank milestones: 1 Recruit, 5 Soldier, 10 Operative, 20 HOUND, 25 FOX, 40 FOXHOUND, 50 Diamond Dog, 65 Phantom, 80 Legendary Soldier, 100 Big Boss. Prestige beyond 100 preserves unlocks. Prototype XP curve and time-to-unlock require playtests.

## Franchise roster
Target coverage across all games, including non-canon collections, with distinct era appearances. Initial candidates (not asset-complete):
- Metal Gear: Solid Snake, Gray Fox, Schneider, Jennifer, Shoot Gunner, Machinegun Kid.
- Metal Gear 2: Holly White, Black Ninja, Running Man.
- MGS1: Liquid Snake, Meryl, Sniper Wolf, Psycho Mantis, Vulcan Raven, Decoy Octopus.
- MGS2: Raiden, Solidus, Vamp, Fortune, Olga, Fatman.
- MGS3: Naked Snake/Big Boss, The Boss, Ocelot, EVA, The End, The Fear, The Pain, The Fury, The Sorrow, Volgin.
- Portable Ops: Gene, Cunningham, Python, Null.
- MGS4: Old Snake, Johnny, Drebin, Screaming Mantis, Laughing Octopus, Raging Raven, Crying Wolf.
- Peace Walker: Amanda, Chico, Paz, Kazuhira Miller.
- MGSV/Ground Zeroes: Venom Snake, Quiet, Skull Face, Code Talker, Eli.
- Rising: Sam, Monsoon, Mistral, Sundowner, Armstrong.
- Extended collections: Ghost Babel, Acid, Acid 2, Snake's Revenge, Survive and other franchise releases; roster audit required before claiming complete coverage.

Ranked uses common competitive loadout archetypes available from the start; character identity and mastery are cosmetic or equivalent sidegrades. Unique powers must be budgeted, counterable and available through equivalent baseline tools. Full supernatural/cyborg powers belong in Unrestricted Legends. Character models, voices, music and likenesses require provenance and rights review.

## Unlocks and mastery
All base characters earnable via career XP; permanent classified challenges can accelerate unlocks or award special variants. Candidate feats: Snake 10 extractions; The End five undetected wins; The Boss 25 CQC counters; Mantis 50 confirmed false alerts; Big Boss rank 100; Old Snake 100 Snake wins; Decoy Octopus 20 disguised objectives; Gray Fox five no-shot wins. Tune to avoid perverse incentives and provide equivalent XP paths.
Independent 25-level character mastery; example Snake: level 1 classic suit, 5 MSX uniform, 10 Pliskin, 15 MGS2 suit, 20 Old Snake variant, 25 legendary callsign. Resolve overlapping career/challenge/mastery unlocks by stable IDs and grant once. Additional cosmetics: uniforms, emblems, poses, codec dialogue, dossiers and themes where rights permit.

## Mother Base
Persistent headquarters: Command Centre (matchmaking), Personnel (roster/mastery), R&D (cosmetics and equipment practice), Intelligence (replays/stats), Memorial (achievements/history), Training (bots/friends), Helipad (deployment). Visual growth only; no competitive bonuses. Fast menu access must coexist with optional explorable hub.

## Global Shadow War
Optional allegiance: FOXHOUND, Outer Heaven, Diamond Dogs, Patriots. Weekly operations aggregate validated match contributions; normalize for population, prevent farming and publish rules. Influence changes community challenges and narrative framing, never removes personal unlocks or grants combat power. Permanent archive of operations; no FOMO.

## Persistence and delivery
Separate versioned multiplayer profile from campaign save. Stable character/appearance IDs, XP ledger, idempotent match settlement, unlock entitlements, mastery, faction contributions and migration tests. Server-authoritative ranked XP; offline/private play can use full roster without altering ranked entitlements. Privacy-conscious telemetry, recovery and reconnect.
P0: data schema and deterministic XP/unlock tests after multiplayer baseline.
P1: career progression, starter roster, debrief and unlock screen.
P2: mastery, cosmetics, Mother Base menu hub, challenges and expanded roster.
P3: explorable hub, global conflict, extended roster and unrestricted mode.
Acceptance: no duplicate XP after retries, no paid or earned power advantage, all characters have XP paths, no forced online dependency for campaign, accessible controller UI, native build and human playtests. No claim of complete assets or implemented features.
