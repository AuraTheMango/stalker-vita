# Portable development handoff

Snapshot 0.0.29, Vita APP_VER 01.35, title ID STLK00001. Public source synchronized on 25 November 2026.

Read README.md, docs/BUILD.md, docs/STATUS.md and docs/CHANGELOG.md first. Vita code is in source/trunk/vita/{xrCore,xrRender,xrGame}, upstream core in source/trunk/xrCore, tests in source/trunk/vita/tests and licensed codec sources in source/trunk/vita/third_party.

Latest work: Garbage population and tactical NPC behavior; direct original-archive cinematic playback; bounded trader/weapon pose allocations; draw/holster/idle/sprint and aim interpolation; controlled stash-ladder traversal; seven PDA tabs and visible location/heading markers. PDA ranking has no score data yet, and encyclopedia knowledge is not a complete persistent original-game system.

Preserve the decoder licenses and source provenance, the Vita ARM/NEON integration and the linker fragment vita_sce_gap.ld. Keep audio buffers alive until decoder threads join and the Vita audio port is drained. Do not reintroduce geometric pose-bank growth or cumulative trader bind-pose deformation.

Weapon motion is transient. Keep the previous weapon model alive until holster completes; suspend presentation clocks in menus. The ladder follows the original pipe with clearance checked during loading. A save made while climbing records a safe entry landing, without adding transient animation state to the v9 record.

PDA snapshots are built at opening. Font work and texture uploads occur on page preparation, not per draw; the display cache holds four pages. Original player sprites use aligned DDS crops plus exact inner UVs, with a generated fallback. The map is north-up and positive yaw turns clockwise. Opening or Triangle recenters on the player.

Persistence: four zones, save v9 (27556 bytes) with v1–v8 readers, settings v3 (60 bytes), compact v5 per-map memories. Area transitions confirm/checkpoint/relaunch to avoid keeping two maps resident. The campaign after the Find Ghost objective remains incomplete.

Validation: run tools/test_host.sh and the clean asset-free Vita build in docs/BUILD.md. Private collision/model/texture/media tests require original fixtures. The latest holster/ladder and PDA work has host coverage and still needs Vita confirmation. Earlier user feedback covers basic stash/transition behavior, rendering fixes and draw/aim. Never describe host timing as a Vita FPS gain.

Keep original assets, private logs/captures/dumps/saves and development VPKs out of Git. The public verification build uses generated artwork and silent samples. Update this handoff with concrete changes, checks, limitations and hardware feedback.
