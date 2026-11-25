# Private-media codec integration
Pinned official Xiph libogg1.3.6, libvorbis1.3.7 and libtheora1.2.0, BSD-style licenses retained in each directory; no retail game media here.
SHA-256 provenance: sources.json. Theora release tar omits armloop.s; supplied from the exact v1.2.0 upstream tag.
Local integration: portable stdint Ogg config_types.h, decoder-only Theora CMake target, fixed Vita ARMv7 feature detection and upstream ARM/NEON assembly converted by arm2gnu.pl. No encoder linked.
Standalone host build: cmake -S source/trunk/vita/third_party -B build/codecs-host ; cmake --build build/codecs-host.
Vita uses the same build through xrGame/CMakeLists.txt with the Vita toolchain. Preserve COPYING/LICENSE files when distributing sources or binaries.
