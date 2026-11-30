/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHALL&RAUM) */
#pragma once
#include "schallraum.h"

#ifdef __cplusplus
extern "C" {
#endif
typedef struct { const char *name; const char *group; } sr_preset_t;
#define SR_NPRESETS 16
extern const sr_preset_t SR_PRESETS[SR_NPRESETS];
/* a preset's values (every parameter; v has SR_NPARAM) */
void sr_preset(int index, float *v);
#ifdef __cplusplus
}
#endif
