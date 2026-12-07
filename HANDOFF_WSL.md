# Portable development handoff

Snapshot 0.0.29, Vita APP_VER 01.38, title ID STLK00001. Public source synchronized on 7 December 2026.

Read README.md, docs/BUILD.md, docs/STATUS.md and docs/CHANGELOG.md. Vita code is in source/trunk/vita/{xrCore,xrRender,xrGame}, upstream core in source/trunk/xrCore and tests in source/trunk/vita/tests. Codec provenance/licenses remain in third_party.

Campaign ends at military document delivery to the Barkeep and the X18 briefing. Ghost is a parallel unfinished objective; Dark Valley/X18/Yantar are not playable. Five zones, underground mutants, 45 additional regional actors, original bitmap UI fonts and persistent PDA knowledge/journal/statistics are present. This is a bounded encounter system, not full A-Life.

Save v11 is 43824 bytes; readers v1–v10 remain. Per-map memories remain compact v5, settings v3. Large save-generation, validation, scan and transition buffers must stay heap-owned. Startup previously overflowed the Vita's 256 KiB stack while scanning existing saves. A bounded-stack host regression reproduces the old failure and passes with the fix. -fstack-usage emits ARM reports; check_save_stack.py enforces budgets. Keep original saves when updating.

Preserve codec/audio buffer ownership and draining, trader bind-pose handling, bounded model pose-bank allocations, shared regional banks, pause clocks and safe ladder landings. UI font work/uploads belong in preparation/cache misses, never per draw. Bitmap Western font input uses CP1252. Early loading/system fallback may use PGF.

Run tools/test_host.sh and the generated asset-free Vita build described in docs/BUILD.md. Private collision/model/texture/media/save tests require original fixtures. Latest campaign, population/UI and startup changes await hardware confirmation. Never describe host timings as Vita FPS gains.

Keep original assets, private logs/captures/dumps/saves and development VPKs out of Git. The public verification build uses generated artwork and silent samples.
