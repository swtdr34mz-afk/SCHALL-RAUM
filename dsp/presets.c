/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHALL&RAUM) */
/* The factory presets: each the defaults with a few knobs turned. */
#include "presets.h"

const sr_preset_t SR_PRESETS[SR_NPRESETS] = {
    { "SCHALL & RAUM", "ROOMS" },   { "KATHEDRALE", "ROOMS" },     { "KELLERLOCH", "ROOMS" },   { "TREPPENHAUS", "ROOMS" },
    { "BADEZIMMER", "ROOMS" },      { "PLATTENHALL", "ROOMS" },    { "EISPALAST", "SHIMMER" },  { "HIMMELSLEITER", "SHIMMER" },
    { "UNTERWELT", "SHIMMER" },     { "GEISTERBAHN", "SHIMMER" },  { "EINGEFROREN", "HOLD" },   { "GLOCKENTURM", "HARMONICS" },
    { "OBERTONSAENGER", "HARMONICS" }, { "FUNKTURM", "HARMONICS" }, { "DRUCKKAMMER", "COMPRESSED" }, { "NEBELWAND", "COMPRESSED" },
};

typedef struct { int p; float v; } kv_t;
#define END { -1, 0 }

static const kv_t P0[] = { END };
static const kv_t P1[] = { { P_ROOM, 0.95f }, { P_DECAY, 0.78f }, { P_DAMP, 0.33f }, { P_MOD, 0.28f }, { P_PREDELAY, 0.3f },
                           { P_PRE_LOW, 0.3f }, { P_MIX, 0.45f }, END };
static const kv_t P2[] = { { P_ROOM, 0.2f }, { P_DECAY, 0.22f }, { P_DAMP, 0.72f }, { P_MOD, 0.12f }, { P_PREDELAY, 0.05f },
                           { P_POST_HIGH, 0.7f }, { P_MIX, 0.3f }, END };
static const kv_t P3[] = { { P_ROOM, 0.5f }, { P_DECAY, 0.42f }, { P_DAMP, 0.2f }, { P_MOD, 0.18f }, { P_PREDELAY, 0.12f },
                           { P_WIDTH, 0.65f }, { P_MIX, 0.32f }, END };
static const kv_t P4[] = { { P_ROOM, 0.08f }, { P_DECAY, 0.26f }, { P_DAMP, 0.08f }, { P_MOD, 0.1f }, { P_PREDELAY, 0.0f },
                           { P_MIX, 0.28f }, END };
static const kv_t P5[] = { { P_ROOM, 0.45f }, { P_DECAY, 0.55f }, { P_DAMP, 0.12f }, { P_MOD, 0.45f }, { P_PREDELAY, 0.15f },
                           { P_PRE_LOW, 0.38f }, { P_WIDTH, 0.7f }, { P_MIX, 0.3f }, END };
static const kv_t P6[] = { { P_ROOM, 0.85f }, { P_DECAY, 0.76f }, { P_DAMP, 0.3f }, { P_MOD, 0.4f }, { P_SHIMMER, 0.45f },
                           { P_SHIM_PITCH, SP_OCT }, { P_PRE_LOW, 0.35f }, { P_POST_LOW, 0.2f }, { P_MIX, 0.42f }, END };
static const kv_t P7[] = { { P_ROOM, 1.0f }, { P_DECAY, 0.84f }, { P_DAMP, 0.42f }, { P_MOD, 0.5f }, { P_SHIMMER, 0.62f },
                           { P_SHIM_PITCH, SP_OCT_FIFTH }, { P_PRE_LOW, 0.4f }, { P_POST_LOW, 0.25f }, { P_WIDTH, 0.8f }, { P_MIX, 0.5f }, END };
static const kv_t P8[] = { { P_ROOM, 0.8f }, { P_DECAY, 0.72f }, { P_DAMP, 0.6f }, { P_MOD, 0.35f }, { P_SHIMMER, 0.42f },
                           { P_SHIM_PITCH, SP_DOWN_OCT }, { P_POST_HIGH, 0.72f }, { P_MIX, 0.4f }, END };
static const kv_t P9[] = { { P_ROOM, 0.7f }, { P_DECAY, 0.66f }, { P_DAMP, 0.35f }, { P_MOD, 0.85f }, { P_SHIMMER, 0.35f },
                           { P_SHIM_PITCH, SP_FIFTH }, { P_HARM, 0.35f }, { P_FOCUS, 0.48f }, { P_RING, 0.55f }, { P_MIX, 0.4f }, END };
static const kv_t P10[] = { { P_ROOM, 0.9f }, { P_DECAY, 0.9f }, { P_DAMP, 0.4f }, { P_MOD, 0.55f }, { P_PREDELAY, 0.1f },
                            { P_WIDTH, 0.75f }, { P_MIX, 0.5f }, END };
static const kv_t P11[] = { { P_ROOM, 0.75f }, { P_DECAY, 0.68f }, { P_DAMP, 0.25f }, { P_HARM, 0.55f }, { P_FOCUS, 0.62f },
                            { P_COLOR, 0.62f }, { P_RING, 0.62f }, { P_MIX, 0.4f }, END };
static const kv_t P12[] = { { P_ROOM, 0.66f }, { P_DECAY, 0.62f }, { P_DAMP, 0.45f }, { P_HARM, 0.72f }, { P_FOCUS, 0.46f },
                            { P_COLOR, 0.18f }, { P_RING, 0.78f }, { P_MIX, 0.4f }, END };
static const kv_t P13[] = { { P_ROOM, 0.4f }, { P_DECAY, 0.45f }, { P_DAMP, 0.3f }, { P_PRE_LOW, 0.5f }, { P_PRE_HIGH, 0.45f },
                            { P_HARM, 0.45f }, { P_FOCUS, 0.7f }, { P_COLOR, 0.9f }, { P_RING, 0.2f }, { P_POST_LOW, 0.3f },
                            { P_MIX, 0.35f }, END };
static const kv_t P14[] = { { P_ROOM, 0.45f }, { P_DECAY, 0.5f }, { P_DAMP, 0.35f }, { P_COMP, 0.65f }, { P_SPEED, 0.72f },
                            { P_PREDELAY, 0.08f }, { P_MIX, 0.38f }, END };
static const kv_t P15[] = { { P_ROOM, 0.88f }, { P_DECAY, 0.8f }, { P_DAMP, 0.66f }, { P_MOD, 0.7f }, { P_COMP, 0.42f },
                            { P_SPEED, 0.3f }, { P_HARM, 0.2f }, { P_FOCUS, 0.35f }, { P_POST_HIGH, 0.78f }, { P_MIX, 0.48f }, END };

static const kv_t *const TABLE[SR_NPRESETS] = { P0, P1, P2, P3, P4, P5, P6, P7, P8, P9, P10, P11, P12, P13, P14, P15 };

void sr_preset(int index, float *v)
{
    for (int p = 0; p < SR_NPARAM; p++) v[p] = sr_param_info(p)->def;
    if (index < 0 || index >= SR_NPRESETS) return;
    for (const kv_t *k = TABLE[index]; k->p >= 0; k++) v[k->p] = k->v;
}
