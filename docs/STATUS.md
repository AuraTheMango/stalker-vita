# Status — 0.0.29 / Vita revision 01.38

The playable route covers Sidorovich/Wolf/Nimble/USB, Cordon, Garbage, Agroprom and its underground stash, the military document case, and delivery to the Barkeep at the Bar. The current campaign ends at the X18 briefing; the Ghost task remains a parallel unfinished objective. Area changes have confirmation and loading screens.

## Latest source snapshot
- Add the original military document case and Barkeep model/dialogues, one-time reward and briefing.
- Add native bloodsucker/controller models, animations, sounds and bounded collision/line-of-sight combat. Their health and positions persist.
- Add 45 actors at original spawn positions: 12 Cordon, nine Agroprom, 12 underground and 12 Bar. Preserve the existing 36 Garbage actors. Share visual banks, activate added simulation near the player and improve allied contact sharing and approach.
- Use original Letterica/Graffiti Western bitmap fonts from the player's archives, with a system-font fallback. Align profile labels independently from reticle text and correct inventory headers.
- Persist PDA discoveries, timed journal entries, cumulative combat statistics and a ranking of known contacts. This is not a global simulated A-Life leaderboard.
- Retain native draw/holster/idle/sprint/aim interpolation and original-archive Theora/Vorbis cinematic playback.
- Fix the ladder's upper exit and orientation/cooldown behavior; saves retain safe entry landings.
- Fix a startup stack overflow while scanning saves: allocate generation buffers and validation/transition scratch states on the heap, reduce the main frame and check ARM compiler stack reports.

## Persistence
Save format 11 is 43824 bytes and retains readers for formats 1–10. Five maps, regional encounter state, mutants, PDA and progression are stored. Compact v5 per-map memories and settings v3 remain unchanged. Revision 01.38 reads the same formats as 01.37. Preserve saves when updating; older executables may not read the new format.

## Validation and limits
Host sanitizer tests, original-resource tests, bounded-stack reproduction and VitaSDK builds pass locally. The previous save code crashes on a 256 KiB test stack with the old main-frame reservation; the corrected scan/load/write/transition path passes. Stack reports enforce small save-path frames. This does not replace a hardware retest.

Recent campaign, UI/population and the startup fix still require Vita confirmation. The target remains 30 FPS; host timing is not a Vita performance measurement. Later maps/campaign, complete A-Life/population/events and further UI/animation fidelity remain unfinished.

The public verification build uses generated artwork and silent PCM. Original assets, fixtures, logs, captures, dumps, saves and private development VPKs are excluded.
