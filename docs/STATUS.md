# Status — 0.0.29

The route covers the initial Sidorovich/Wolf/Nimble/USB story, Cordon, Garbage, Agroprom and Agroprom Underground through Strelok's stash and the Find Ghost objective. Area changes have confirmation and original loading screens. Inventory, trade, weapons, dialogue, HUD, options and save slots are present.

## Latest source snapshot
- Garbage population includes Bes's group, additional bandits and Duty checkpoint actors. NPCs have patrol, noise investigation, reactions and cooperative combat behavior. This remains a limited encounter system, not full A-Life.
- Original OGM cinematics are decoded directly from the player's archives with Theora/Vorbis/Ogg. No movie assets or converted movies are shipped in this repository. Audio buffer ownership/draining and the GSC logo's encoded green padding have fixes.
- Sidorovich clips start from the original bind mesh. Trader and weapon pose banks allocate their final size once to avoid large transient growth.
- Cordon structural texture selection and visibility priority for nearby vehicles/props have improvements.
- Weapon presentation includes native draw/holster clips, looping idle/sprint and smooth aim transitions with GPU interpolation. Grenades retain native idle where no sprint clip exists.
- The stash ladder has progressive traversal through the pipe: attach, hide weapon, move with the left stick, stop/reverse and return with Circle. A mid-ladder save resumes at the safe entry landing.
- PDA tabs: Tasks, Map, Diary, Contacts, Ranking, Statistics and Encyclopedia. Map supports zoom/pan/recenter and original location/heading sprites with an independent fallback. Ranking is empty until score data exists; encyclopedia descriptions come from possessed items and recovered Strelok information.

## Persistence
Save format 9 is 27556 bytes and retains readers for formats 1–8. Four maps, progression and expanded encounter state are stored. Existing per-map memories retain the compact v5 representation. Settings remain format 3 (60 bytes). Presentation caches and navigation are transient.

## Validation and limits
Host sanitizer tests, original-resource tests and VitaSDK builds have been run locally. The public verification build uses generated artwork and silent PCM. Private fixture tests need the player's own original data.

Prior Vita feedback confirmed the basic stash route, area cancellation, recent rendering fixes and weapon draw/aim behavior. The latest holster/idle/sprint/ladder and PDA changes still need hardware confirmation; host simulations are not Vita FPS measurements. The target remains 30 FPS, with performance depending on location.

The Ghost mission, later campaign/maps, full population/A-Life, underground mutants/controller, complete ranking and encyclopedic persistence, and further animation/UI fidelity remain unfinished. Contacts and diary pages reflect implemented progression rather than a complete simulation of all original PDA systems.

Original fixtures, captures, dumps, logs, saves and private development VPKs are excluded from publication.
