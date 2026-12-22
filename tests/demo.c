/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHALL&RAUM) */
/* The engine's tests: the decay as set, every preset stable, HOLD holding, SHIMMER climbing, HARMONICS adding the
 * overtones COLOR asks for, the filters, the compressor, automation without clicks or blow-ups, the CPU; WAVs of it
 * in out/.   cc -O2 -o demo demo.c ../dsp/schallraum.c ../dsp/params.c ../dsp/presets.c -lm && ./demo */
#include "../dsp/schallraum.h"
#include "../dsp/presets.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define RATE 48000
static int fails = 0;
static void check(int ok, const char *what) { printf("  [%s] %s\n", ok ? " ok " : "FAIL", what); if (!ok) fails++; }

static unsigned rs = 12345;
static float noise(void) { rs = rs * 1664525u + 1013904223u; return (float)(rs >> 8) / 8388608.0f - 1.0f; }

static void wav(const char *name, const float *l, const float *r, int n)
{
    char path[256];
    snprintf(path, sizeof path, "out/%s.wav", name);
    FILE *f = fopen(path, "wb");
    if (!f) return;
    int bytes = n * 4;
    unsigned hdr[11] = { 0x46464952, (unsigned)(36 + bytes), 0x45564157, 0x20746d66, 16, 0x00020001, RATE, RATE * 4, 0x00100004,
                         0x61746164, (unsigned)bytes };
    fwrite(hdr, 4, 11, f);
    for (int i = 0; i < n; i++) {
        short s[2];
        for (int c = 0; c < 2; c++) {
            float v = c ? r[i] : l[i];
            v = v > 1 ? 1 : v < -1 ? -1 : v;
            s[c] = (short)lrintf(v * 32000.0f);
        }
        fwrite(s, 2, 2, f);
    }
    fclose(f);
}

static void preset(sr_t *e, int k)
{
    float v[SR_NPARAM];
    sr_preset(k, v);
    for (int p = 0; p < SR_NPARAM; p++) sr_param(e, p, v[p]);
}

/* the energy of x[0..n) at f (Goertzel), relative */
static double tone(const float *x, int n, double f)
{
    double w = 2.0 * M_PI * f / RATE, c = 2.0 * cos(w), s1 = 0, s2 = 0;
    for (int i = 0; i < n; i++) {
        double win = 0.5 - 0.5 * cos(2.0 * M_PI * i / (n - 1));
        double s0 = x[i] * win + c * s1 - s2;
        s2 = s1; s1 = s0;
    }
    return sqrt(s1 * s1 + s2 * s2 - c * s1 * s2) / n;
}
static double rms(const float *x, int n) { double a = 0; for (int i = 0; i < n; i++) a += (double)x[i] * x[i]; return sqrt(a / (n > 0 ? n : 1)); }
static float peak(const float *x, int n) { float p = 0; for (int i = 0; i < n; i++) { if (x[i] != x[i]) return 1e9f; if (fabsf(x[i]) > p) p = fabsf(x[i]); } return p; }

/* the decay time from an impulse: the time from -5 to -35 dB of the energy (Schroeder), times two */
static double rt60(const float *x, int n)
{
    double *e = (double *)malloc(sizeof(double) * (size_t)n), acc = 0;
    for (int i = n - 1; i >= 0; i--) { acc += (double)x[i] * x[i]; e[i] = acc; }
    double t5 = -1, t35 = -1;
    for (int i = 0; i < n; i++) {
        double db = 10.0 * log10(e[i] / e[0] + 1e-30);
        if (t5 < 0 && db < -5.0) t5 = (double)i / RATE;
        if (t35 < 0 && db < -35.0) { t35 = (double)i / RATE; break; }
    }
    free(e);
    return t5 >= 0 && t35 >= 0 ? (t35 - t5) * 2.0 : -1.0;
}

int main(void)
{
    const int N = RATE * 12;
    float *il = calloc(N, 4), *ir = calloc(N, 4), *ol = calloc(N, 4), *or_ = calloc(N, 4), *tmp = calloc(N, 4);
    sr_t *e = sr_new(RATE);

    printf("the decay\n");
    for (int k = 0; k < 3; k++) {
        float dv[3] = { 0.3f, 0.5f, 0.66f };
        sr_free(e); e = sr_new(RATE);
        sr_param(e, P_DECAY, dv[k]); sr_param(e, P_MIX, 1.0f); sr_param(e, P_PREDELAY, 0.0f);
        sr_param(e, P_DAMP, 0.0f); sr_param(e, P_PRE_LOW, 0.0f); sr_param(e, P_PRE_HIGH, 1.0f); sr_param(e, P_POST_HIGH, 1.0f);
        sr_param(e, P_MOD, 0.0f);
        sr_set_rate(e, RATE);
        memset(il, 0, 4 * N); il[0] = 1.0f;
        sr_process(e, il, il, ol, or_, N);
        double want = sr_decay_s(dv[k]), got = rt60(ol, N);
        char t[120]; snprintf(t, sizeof t, "DECAY %.2f s: measured %.2f s", want, got);
        check(got > want * 0.75 && got < want * 1.3, t);
        if (k == 1) wav("impulse", ol, or_, RATE * 4);
    }

    printf("every preset (a drum loop of noise bursts, 10 s; then the automation swept)\n");
    for (int k = 0; k < SR_NPRESETS; k++) {
        sr_free(e); e = sr_new(RATE);
        preset(e, k); sr_set_rate(e, RATE);
        for (int i = 0; i < N; i++) {
            int ph = i % (RATE / 2);
            float env = ph < RATE / 40 ? expf(-(float)ph / (RATE / 200)) : 0.0f;
            float sn = 0.3f * sinf(2.0f * 3.14159f * 220.0f * (float)i / RATE) * (i < RATE * 6 ? 1.0f : 0.0f);
            il[i] = 0.7f * env * noise() + sn;
            ir[i] = 0.7f * env * noise() + sn;
        }
        sr_process(e, il, ir, ol, or_, N);
        float pk = fmaxf(peak(ol, N), peak(or_, N));
        double tail = rms(ol + RATE * 11, RATE);
        char t[160]; snprintf(t, sizeof t, "%-15s peak %.2f  tail %.4f", SR_PRESETS[k].name, pk, tail);
        check(pk < 4.0f && pk > 0.05f, t);
        char nm[64]; snprintf(nm, sizeof nm, "preset-%02d", k);
        wav(nm, ol, or_, RATE * 8);
    }
    {
        /* every knob swept fast, both ways, over a full mix of everything */
        sr_free(e); e = sr_new(RATE);
        sr_param(e, P_SHIMMER, 0.6f); sr_param(e, P_HARM, 0.8f); sr_param(e, P_COMP, 0.7f); sr_param(e, P_MIX, 0.8f);
        float pk = 0;
        for (int b = 0; b < N / 256; b++) {
            for (int i = 0; i < 256; i++) { il[i] = 0.4f * noise(); ir[i] = 0.4f * noise(); }
            for (int p = 0; p < SR_NPARAM; p++) {
                if (p == P_HOLD || p == P_OUTPUT) continue;
                float ph = (float)b * (0.013f + 0.002f * (float)p);
                sr_param(e, p, sr_param_info(p)->kind == PK_CHOICE ? (float)((b / 40 + p) % SP_COUNT) : 0.5f + 0.5f * sinf(ph));
            }
            sr_param(e, P_HOLD, (b / 300) % 2 ? 1.0f : 0.0f);
            sr_process(e, il, ir, ol, or_, 256);
            pk = fmaxf(pk, fmaxf(peak(ol, 256), peak(or_, 256)));
        }
        char t[100]; snprintf(t, sizeof t, "every knob swept, HOLD on and off: peak %.2f, no NaN", pk);
        check(pk < 6.0f, t);
    }

    printf("HOLD\n");
    {
        sr_free(e); e = sr_new(RATE);
        sr_param(e, P_DECAY, 0.35f); sr_param(e, P_MIX, 1.0f); sr_param(e, P_SHIMMER, 0.3f);   /* (held with shimmer on: still frozen) */
        for (int i = 0; i < N; i++) { il[i] = i < RATE ? 0.5f * noise() : 0.0f; ir[i] = i < RATE ? 0.5f * noise() : 0.0f; }
        sr_process(e, il, ir, ol, or_, RATE + RATE / 10);
        sr_param(e, P_HOLD, 1.0f);
        sr_process(e, il + RATE + RATE / 10, ir + RATE + RATE / 10, ol + RATE + RATE / 10, or_ + RATE + RATE / 10, N - RATE - RATE / 10);
        double a = rms(ol + RATE * 2, RATE), b = rms(ol + RATE * 10, RATE);
        char t[120]; snprintf(t, sizeof t, "held: level at 2 s %.4f, at 10 s %.4f (stays)", a, b);
        check(a > 0.01 && b > a * 0.6 && b < a * 1.6, t);
        /* new input does not get in while held */
        for (int i = 0; i < RATE; i++) { il[i] = 0.8f * noise(); ir[i] = il[i]; }
        sr_param(e, P_MIX, 1.0f);
        sr_process(e, il, ir, tmp, or_, RATE);
        double c = rms(tmp + RATE / 2, RATE / 2);
        snprintf(t, sizeof t, "held: loud input does not get in (%.4f)", c);
        check(c < b * 1.8, t);
        wav("hold", ol, or_, N);
        sr_param(e, P_HOLD, 0.0f);
        memset(il, 0, 4 * N);
        sr_process(e, il, il, ol, or_, RATE * 4);
        double d = rms(ol + RATE * 3, RATE);
        snprintf(t, sizeof t, "let go: it decays again (%.5f)", d);
        check(d < b * 0.05, t);
    }

    printf("SHIMMER\n");
    {
        double base = 0, up = 0, down = 0, up_s = 0;
        for (int k = 0; k < 3; k++) {
            sr_free(e); e = sr_new(RATE);
            sr_param(e, P_MIX, 1.0f); sr_param(e, P_DECAY, 0.6f); sr_param(e, P_MOD, 0.0f); sr_param(e, P_DAMP, 0.1f);
            if (k == 1) { sr_param(e, P_SHIMMER, 0.6f); sr_param(e, P_SHIM_PITCH, SP_OCT); }
            if (k == 2) { sr_param(e, P_SHIMMER, 0.6f); sr_param(e, P_SHIM_PITCH, SP_DOWN_OCT); }
            sr_set_rate(e, RATE);
            for (int i = 0; i < N; i++) il[i] = i < RATE * 2 ? 0.4f * sinf(2.0f * 3.14159265f * 440.0f * (float)i / RATE) : 0.0f;
            sr_process(e, il, il, ol, or_, N);
            double h = tone(ol + RATE * 3, RATE * 2, 880.0) / (tone(ol + RATE * 3, RATE * 2, 440.0) + 1e-12);
            double lo = tone(ol + RATE * 3, RATE * 2, 220.0) / (tone(ol + RATE * 3, RATE * 2, 440.0) + 1e-12);
            if (k == 0) { base = h; down = lo; }
            if (k == 1) { up = h; up_s = rms(ol + RATE * 3, RATE * 2); wav("shimmer-up", ol, or_, RATE * 9); }
            if (k == 2) { down = lo / (down + 1e-12); wav("shimmer-down", ol, or_, RATE * 9); }
        }
        char t[120];
        snprintf(t, sizeof t, "+1 OCT: 880 Hz against 440 Hz in the tail %.3f (without shimmer %.3f)", up, base);
        check(up > base * 20.0 && up > 0.2 && up_s < 2.0, t);
        /* (one note alone sits on or between the tank's modes by chance: the octave below over seven of them) */
        double sub = 0, none = 0;
        for (int q = 0; q < 14; q++) {
            float f = 392.0f + 14.0f * (float)(q / 2);
            sr_free(e); e = sr_new(RATE);
            sr_param(e, P_MIX, 1.0f); sr_param(e, P_DECAY, 0.6f); sr_param(e, P_MOD, 0.0f); sr_param(e, P_DAMP, 0.1f);
            if (q & 1) { sr_param(e, P_SHIMMER, 0.6f); sr_param(e, P_SHIM_PITCH, SP_DOWN_OCT); }
            sr_set_rate(e, RATE);
            for (int i = 0; i < RATE * 2; i++) il[i] = 0.4f * sinf(2.0f * 3.14159265f * f * (float)i / RATE);
            sr_process(e, il, il, ol, or_, RATE * 2);
            double lv = tone(ol + RATE, RATE, f * 0.5);
            if (q & 1) sub += lv * lv; else none += lv * lv;
        }
        snprintf(t, sizeof t, "-1 OCT: the octave below x%.0f (at 440 Hz x%.1f)", sqrt(sub / (none + 1e-20)), down);
        check(sqrt(sub) > 20.0 * sqrt(none) && sqrt(sub) > 1e-3, t);
    }

    printf("the diffusion\n");
    {
        /* a click is a dense wash early on: how many samples lie outside the standard deviation (Gaussian noise: 1.0) */
        static const float ROOM[3] = { 0.1f, 0.5f, 0.95f };
        for (int q = 0; q < 3; q++) {
            sr_free(e); e = sr_new(RATE);
            sr_param(e, P_MIX, 1.0f); sr_param(e, P_ROOM, ROOM[q]); sr_param(e, P_PREDELAY, 0.0f); sr_set_rate(e, RATE);
            for (int i = 0; i < RATE; i++) il[i] = 0.0f;
            il[0] = 1.0f;
            sr_process(e, il, il, ol, or_, RATE);
            const int w = RATE / 100, c0 = RATE * 50 / 1000;
            double s2 = 0; int out = 0;
            for (int i = c0 - w; i < c0 + w; i++) s2 += (double)ol[i] * ol[i];
            s2 = sqrt(s2 / (2 * w));
            for (int i = c0 - w; i < c0 + w; i++) out += fabsf(ol[i]) > s2;
            double dn = out / (2.0 * w) / 0.3173;
            char t[120];
            snprintf(t, sizeof t, "ROOM %.2f: echo density 50 ms after a click %.2f", ROOM[q], dn);
            check(dn > 0.7, t);
        }
        /* a sound on the left starts on the left */
        sr_free(e); e = sr_new(RATE);
        sr_param(e, P_MIX, 1.0f); sr_param(e, P_PREDELAY, 0.0f); sr_set_rate(e, RATE);
        static float zero[RATE];
        sr_process(e, il, zero, ol, or_, RATE);
        double a = rms(ol, RATE / 12), b = rms(or_, RATE / 12);
        char t[120];
        snprintf(t, sizeof t, "hard left: the start of the room %.1f dB louder on the left", 20.0 * log10(a / (b + 1e-12)));
        check(a > b * 1.5, t);
    }

    printf("HARMONICS\n");
    {
        double r2[3], r3[3];
        for (int k = 0; k < 3; k++) {
            sr_free(e); e = sr_new(RATE);
            sr_param(e, P_MIX, 1.0f); sr_param(e, P_FOCUS, 0.5f);
            float f = sr_focus_hz(0.5f);
            if (k > 0) { sr_param(e, P_HARM, 0.8f); sr_param(e, P_RING, 0.0f); sr_param(e, P_COLOR, k == 1 ? 0.0f : 1.0f); }
            sr_set_rate(e, RATE);
            for (int i = 0; i < N; i++) il[i] = 0.4f * sinf(2.0f * 3.14159265f * f * (float)i / RATE);
            sr_process(e, il, il, ol, or_, RATE * 4);
            double t1 = tone(ol + RATE * 2, RATE * 2, f);
            r2[k] = tone(ol + RATE * 2, RATE * 2, 2 * f) / t1;
            r3[k] = tone(ol + RATE * 2, RATE * 2, 3 * f) / t1;
            if (k == 1) wav("harmonics-even", ol, or_, RATE * 4);
            if (k == 2) wav("harmonics-odd", ol, or_, RATE * 4);
        }
        char t[140];
        snprintf(t, sizeof t, "EVEN: the 2nd x%.0f, the 3rd x%.1f", r2[1] / r2[0], r3[1] / r3[0]);
        check(r2[1] > r2[0] * 30.0 && r2[1] > r3[1] * 3.0, t);
        snprintf(t, sizeof t, "ODD: the 3rd x%.0f, the 2nd x%.1f", r3[2] / r3[0], r2[2] / r2[0]);
        check(r3[2] > r3[0] * 30.0 && r3[2] > r2[2] * 3.0, t);
        /* RING: a comb on FOCUS's harmonic series, added - over noise, the peaks at f, 2f, 3f grow, between them not */
        double pk = 0, gap = 0;
        for (int k = 0; k < 2; k++) {
            sr_free(e); e = sr_new(RATE);
            sr_param(e, P_MIX, 1.0f); sr_param(e, P_FOCUS, 0.4f);
            sr_param(e, P_HARM, 1.0f); sr_param(e, P_RING, k ? 1.0f : 0.0f);   /* (RING alone: up against none) */
            sr_set_rate(e, RATE);
            rs = 777;
            for (int i = 0; i < RATE * 4; i++) il[i] = 0.3f * noise();
            sr_process(e, il, il, ol, or_, RATE * 4);
            float f = sr_focus_hz(0.4f);
            double p = 0, g = 0;
            for (int h = 2; h <= 6; h++) { p += tone(ol + RATE, RATE * 3, h * f); g += tone(ol + RATE, RATE * 3, (h + 0.5) * f); }
            if (k == 0) { pk = p; gap = g; } else { pk = p / pk; gap = g / gap; }
            if (k) wav("ring", ol, or_, RATE * 4);
        }
        snprintf(t, sizeof t, "RING: the comb's peaks x%.2f, between them x%.2f", pk, gap);
        check(pk > 1.6 && pk > gap * 1.4, t);
        /* no crackle: the highs as smooth as without HARMONICS (no clicks: the kurtosis of the second difference
           stays near that of the plain reverb, ~3) over a chord, the band on, near and above it */
        for (int k = 0; k < 4; k++) {
            float fv[4] = { -1.0f, 0.4f, 0.55f, 0.7f };
            sr_free(e); e = sr_new(RATE);
            sr_param(e, P_MIX, 1.0f); sr_param(e, P_HARM, k ? 0.9f : 0.0f); sr_param(e, P_RING, 0.8f); sr_param(e, P_COLOR, 0.6f);
            if (k) sr_param(e, P_FOCUS, fv[k]);
            sr_set_rate(e, RATE);
            for (int i = 0; i < RATE * 6; i++) {
                float tt = (float)i / RATE, ph = (float)(i % (RATE / 2)) / (RATE / 4), env = ph < 1.0f ? ph : 2.0f - ph;
                il[i] = 0.25f * env * (sinf(6.2832f * 220.0f * tt) + 0.7f * sinf(6.2832f * 277.2f * tt) + 0.6f * sinf(6.2832f * 329.6f * tt));
            }
            sr_process(e, il, il, ol, or_, RATE * 6);
            double m2 = 0, m4 = 0;
            for (int i = RATE; i < RATE * 6; i++) { double d = ol[i] - 2.0 * ol[i - 1] + ol[i - 2]; m2 += d * d; m4 += d * d * d * d; }
            m2 /= RATE * 5; m4 /= RATE * 5;
            double ku = m4 / (m2 * m2);
            if (k == 0) snprintf(t, sizeof t, "no crackle: the plain reverb's highs, kurtosis %.1f", ku);
            else snprintf(t, sizeof t, "no crackle: HARMONICS at %.0f Hz, kurtosis %.1f", sr_focus_hz(fv[k]), ku);
            check(ku < 6.0, t);
        }
    }

    printf("the filters\n");
    {
        double lo[2], hi[2];
        for (int k = 0; k < 2; k++) {
            sr_free(e); e = sr_new(RATE);
            sr_param(e, P_MIX, 1.0f);
            sr_param(e, P_PRE_LOW, k ? 0.6f : 0.0f);
            sr_param(e, P_POST_HIGH, k ? 0.3f : 1.0f);
            sr_set_rate(e, RATE);
            rs = 99;
            for (int i = 0; i < RATE * 3; i++) il[i] = 0.3f * noise();
            sr_process(e, il, il, ol, or_, RATE * 3);
            lo[k] = tone(ol + RATE, RATE * 2, 80.0) + tone(ol + RATE, RATE * 2, 120.0);
            hi[k] = tone(ol + RATE, RATE * 2, 9000.0) + tone(ol + RATE, RATE * 2, 12000.0);
        }
        char t[120];
        snprintf(t, sizeof t, "PRE LOW CUT at %.0f Hz: the lows x%.3f", sr_cut_low_hz(0.6f), lo[1] / lo[0]);
        check(lo[1] < lo[0] * 0.2, t);
        snprintf(t, sizeof t, "POST HIGH CUT at %.0f Hz: the highs x%.4f", sr_cut_high_hz(0.3f), hi[1] / hi[0]);
        check(hi[1] < hi[0] * 0.05, t);
        /* CC 74 moves the high cut around its knob, and back */
        sr_free(e); e = sr_new(RATE);
        sr_param(e, P_MIX, 1.0f); sr_param(e, P_POST_HIGH, 0.6f);
        rs = 5;
        for (int i = 0; i < RATE * 2; i++) il[i] = 0.3f * noise();
        sr_cc(e, 74, 0.0f);
        sr_process(e, il, il, ol, or_, RATE * 2);
        double dark = tone(ol + RATE, RATE, 6000.0);
        sr_cc(e, 74, 64.0f / 127.0f);
        sr_process(e, il, il, ol, or_, RATE * 2);
        double mid = tone(ol + RATE, RATE, 6000.0);
        snprintf(t, sizeof t, "CC 74 down: the highs x%.3f; at 64 the knob as it is", dark / mid);
        check(dark < mid * 0.5, t);
    }

    printf("the compressor\n");
    {
        double lv[2]; float gr = 0;
        for (int k = 0; k < 2; k++) {
            sr_free(e); e = sr_new(RATE);
            sr_param(e, P_MIX, 1.0f); sr_param(e, P_COMP, k ? 0.8f : 0.0f); sr_param(e, P_ROOM, 0.1f); sr_param(e, P_DECAY, 0.1f);
            sr_set_rate(e, RATE);
            rs = 3;
            for (int i = 0; i < RATE * 4; i++) { float env = (i / (RATE / 4)) % 2 ? 1.0f : 0.1f; il[i] = env * 0.8f * noise(); }
            sr_process(e, il, il, ol, or_, RATE * 4);
            /* (the loud part against the quiet part: compressed, closer together) */
            double loud = 0, quiet = 0;
            for (int q = 4; q < 16; q++) { double r = rms(ol + q * (RATE / 4) + RATE / 8, RATE / 8); if (q % 2) loud += r; else quiet += r; }
            lv[k] = loud / quiet;
            if (k) gr = sr_gr_db(e);
            if (k) wav("compressed", ol, or_, RATE * 4);
        }
        char t[120]; snprintf(t, sizeof t, "COMPRESSION 80 %%: loud/quiet %.2f (without %.2f), gain reduction shown", lv[1], lv[0]);
        check(lv[1] < lv[0] * 0.85 && gr >= 0.0f, t);
    }

    printf("MIX, OUTPUT\n");
    {
        sr_free(e); e = sr_new(RATE);
        sr_param(e, P_MIX, 0.0f); sr_param(e, P_OUTPUT, sr_param_info(P_OUTPUT)->def);
        sr_set_rate(e, RATE);
        for (int i = 0; i < RATE; i++) il[i] = 0.5f * sinf((float)i * 0.05f);
        sr_process(e, il, il, ol, or_, RATE);
        double err = 0;
        for (int i = 0; i < RATE; i++) err = fmax(err, fabs(ol[i] - il[i]));
        char t[100]; snprintf(t, sizeof t, "MIX 0, OUTPUT 0 dB: the dry signal untouched (%.6f)", err);
        check(err < 1e-4, t);
    }

    printf("BYPASS\n");
    {
        sr_free(e); e = sr_new(RATE);
        sr_param(e, P_MIX, 0.5f); sr_param(e, P_DECAY, 0.5f);
        sr_set_rate(e, RATE);
        for (int i = 0; i < RATE; i++) il[i] = 0.5f * noise();
        sr_process(e, il, il, ol, or_, RATE);
        sr_param(e, P_BYPASS, 1.0f);
        for (int i = 0; i < RATE * 4; i++) il[i] = 0.4f * sinf((float)i * 0.03f);
        sr_process(e, il, il, ol, or_, RATE * 4);
        double tail = 0;
        for (int i = RATE / 10; i < RATE / 2; i++) tail += fabs(ol[i] - il[i]);
        double err = 0;
        for (int i = RATE * 3; i < RATE * 4; i++) err = fmax(err, fabs(ol[i] - il[i]));
        char t[120]; snprintf(t, sizeof t, "bypassed: the tail rings out (%.3f), then the dry signal untouched (%.5f)", tail / (RATE * 0.4), err);
        check(tail > 1e-3 && err < 2e-3, t);
    }

    printf("the CPU\n");
    {
        sr_free(e); e = sr_new(RATE);
        sr_param(e, P_SHIMMER, 0.5f); sr_param(e, P_HARM, 0.6f); sr_param(e, P_COMP, 0.5f);
        for (int i = 0; i < N; i++) { il[i] = 0.3f * noise(); ir[i] = 0.3f * noise(); }
        clock_t c0 = clock();
        for (int k = 0; k < 5; k++) for (int b = 0; b < N; b += 256) sr_process(e, il + b, ir + b, ol + b, or_ + b, 256);
        double sec = (double)(clock() - c0) / CLOCKS_PER_SEC, audio = 5.0 * N / RATE;
        char t[100]; snprintf(t, sizeof t, "everything on: %.1f %% of one core (48 kHz)", 100.0 * sec / audio);
        check(sec / audio < 0.12, t);
    }
    sr_free(e);
    /* clicks: every knob jumped while sound plays (each one up and down from its default). Measured as the hiss of
       the change (the 2nd difference's energy in 1.3 ms windows) in its first 15 ms against the sound's usual (the
       brighter of before and after, or a quarter of the loudest window before or after) - a click stands out */
    {
        static float kl_[8000], kr_[8000], ki_[64], kj_[64];
        float worst = 0.0f;
        char worstWhat[64] = "";
        int nanAt = -1;
        for (int p = 0; p < SR_NPARAM; p++) {
            if (0) continue;
            for (int dir = 0; dir < 2; dir++) {
                const float mx = sr_param_max(p), def = sr_param_info(p)->def, to = dir ? (def > mx / 2 ? 0.0f : mx) : (def > mx / 2 ? mx * 0.2f : mx * 0.8f);
                sr_t *k_ = sr_new(48000.0f);
                for (int i = 0; i < SR_NPARAM; i++) sr_param(k_, i, sr_param_info(i)->def);
                
                long ph_ = 0;
                int at = 0;
                #define GO(n_) for (int k = 0; k < (n_); k += 64) { int m = (n_) - k < 64 ? (n_) - k : 64; for (int i = 0; i < m; i++, ph_++) { double t_ = ph_ / 48000.0, a_ = 0, b_ = 0; for (int h = 1; h <= 30; h++) { a_ += sin(2 * M_PI * 110 * h * t_) / h; b_ += sin(2 * M_PI * 165 * h * t_) / h; } ki_[i] = (float)(0.1 * a_); kj_[i] = (float)(0.1 * b_); } sr_process(k_, ki_, kj_, kl_ + at, kr_ + at, m); at += m; }
                GO(1000); at = 0;
                (void)0;
                GO(3008); at = 0;
                GO(1792);
                sr_param(k_, p, to);
                GO(4800);
                #undef GO
                #define HF(w_) ({ double s_ = 0; for (int i_ = ((w_) * 64 > 2 ? (w_) * 64 : 2); i_ < ((w_) + 1) * 64; i_++) { float a_ = kl_[i_] - 2 * kl_[i_ - 1] + kl_[i_ - 2], b_ = kr_[i_] - 2 * kr_[i_ - 1] + kr_[i_ - 2]; s_ += a_ * a_ + b_ * b_; } s_; })
                double bef[28], aft[38], burst = 0;
                for (int q = 0; q < 28; q++) bef[q] = HF(q);
                for (int q = 28; q < 40; q++) if (HF(q) > burst) burst = HF(q);
                for (int q = 50; q < 88; q++) aft[q - 50] = HF(q);
                #undef HF
                for (int i = 0; i < 28; i++) for (int j = i + 1; j < 28; j++) if (bef[j] < bef[i]) { double t = bef[i]; bef[i] = bef[j]; bef[j] = t; }
                for (int i = 0; i < 38; i++) for (int j = i + 1; j < 38; j++) if (aft[j] < aft[i]) { double t = aft[i]; aft[i] = aft[j]; aft[j] = t; }
                double usual = (bef[14] > aft[19] ? bef[14] : aft[19]) + 1e-9;
                if (bef[27] / 4 > usual) usual = bef[27] / 4;
                if (aft[37] / 4 > usual) usual = aft[37] / 4;
                float ratio = (float)(burst / usual);
                for (int i = 0; i < 6592; i++) if (!isfinite(kl_[i]) || !isfinite(kr_[i])) nanAt = p;
                if (ratio > worst) { worst = ratio; snprintf(worstWhat, sizeof worstWhat, "%s%s", sr_param_info(p)->name, dir ? " (all the way)" : ""); }
                sr_free(k_);
            }
        }
        printf("  clicks: worst %s %.1f x the sound's usual hiss\n", worstWhat, worst);
        if (worst >= 25.0f) { printf("FAIL: a click: %s, %.1f x the sound's usual hiss\n", worstWhat, worst); fails++; }
        if (nanAt >= 0) { printf("FAIL: click test: NaN (parameter %d)\n", nanAt); fails++; }
    }
    printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails ? 1 : 0;
}
