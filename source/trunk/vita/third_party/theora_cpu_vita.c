/* Vita has a fixed little-endian ARMv7 Cortex-A9 with EDSP, media and NEON. */
#include "theora/lib/arm/armcpu.h"
ogg_uint32_t oc_cpu_flags_get(void){return OC_CPU_ARM_EDSP|OC_CPU_ARM_MEDIA|OC_CPU_ARM_NEON;}
