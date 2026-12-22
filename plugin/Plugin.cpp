/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (GLANZSTUECK) */
/* GLANZSTUECK: an exciter that stays clean. Two things come on top of the sound: the detail that is there already, lifted
 * where it is quiet (never noise, never what is bright enough), and a little of its octave and its fifth above that. Those
 * are made tone by tone, in many narrow bands - so a chord stays a chord: no distortion, no hiss. */
#include "FxStft.h"
using namespace fx;

enum { SHINE, WARMTH, PRESENCE, AIR, TUNE, ODDEVEN, WIDTH, MIX };
const Spec &fxSpec()
{
    static const Spec s{
        "GLANZST\xC3\x9C" "CK", "GLANZSTUECK", "glanzstueck", "EXCITER", 0xff2fe0ffu, 4, Lay::L2,
        {{"shine", "Shine", 0, 1, 0.5f}, {"warmth", "Warmth", 0, 1, 0.4f}, {"presence", "Presence", 0, 1, 0.5f}, {"air", "Air", 0, 1, 0.6f},
         {"tune", "Tune", 0.5f, 2, 1, Unit::Plain, 1}, {"oddeven", "Odd / Even", -1, 1, 0.4f}, {"width", "Width", 0, 1, 0.3f}, {"mix", "Mix", 0, 1, 1}},
        SHINE, "SHINE", {WARMTH, PRESENCE, AIR, MIX}, {WARMTH, PRESENCE, AIR, TUNE, ODDEVEN, WIDTH, MIX},
        {{"INIT", {}},
         {"MORNING AIR", {{SHINE, 0.55f}, {WARMTH, 0.1f}, {PRESENCE, 0.25f}, {AIR, 0.9f}, {ODDEVEN, 0.5f}, {WIDTH, 0.6f}}},
         {"SMALL SPEAKER BASS", {{SHINE, 0.65f}, {WARMTH, 0.95f}, {PRESENCE, 0.15f}, {AIR, 0.1f}, {ODDEVEN, -0.2f}, {WIDTH, 0}}},
         {"VOICE UP FRONT", {{SHINE, 0.5f}, {WARMTH, 0.3f}, {PRESENCE, 0.8f}, {AIR, 0.5f}}}}};
    return s;
}
namespace
{
/* one narrow band of both sides: x, and the same a quarter of a wave later (q) - out of the two its octave and its twelfth
 * can be multiplied without anything else coming along (no difference tones, no DC) */
struct Tones {                          /* (side by side in plain arrays, so the compiler does four or eight at a time) */
    static constexpr int N = 32;
    float a1[N] = {}, a2[N] = {}, a3[N] = {}, k[N] = {}, amt[N] = {}, z[2][4][N] = {}, e[2][N] = {};
    void set(int i, double f, double q, double sr) { const double g = std::tan(3.141592653589793 * std::min(f, sr * 0.45) / sr), kk = 1 / q; k[i] = (float)kk; a1[i] = (float)(1 / (1 + g * (g + kk))); a2[i] = (float)(g * a1[i]); a3[i] = (float)(g * a2[i]); }
    void reset() { for (auto &c : z) for (auto &s : c) std::fill(s, s + N, 0.0f); for (auto &c : e) std::fill(c, c + N, 0.0f); }
    float operator()(int c, float in, float ev, float od, float kE)
    {
        float *s0 = z[c][0], *s1 = z[c][1], *s2 = z[c][2], *s3 = z[c][3], *en = e[c], o[N];
        for (int i = 0; i < N; i++) {
            const float v = in - s1[i], bp = a1[i] * s0[i] + a2[i] * v, lp = s1[i] + a2[i] * s0[i] + a3[i] * v; s0[i] = 2 * bp - s0[i]; s1[i] = 2 * lp - s1[i];
            const float w = bp * k[i] - s3[i], b2 = a1[i] * s2[i] + a2[i] * w, l2 = s3[i] + a2[i] * s2[i] + a3[i] * w; s2[i] = 2 * b2 - s2[i]; s3[i] = 2 * l2 - s3[i];
            const float y = b2 * k[i], q = l2 * k[i], now = std::sqrt(y * y + q * q); en[i] += kE * (now - en[i]);
            const float t = 0.8f * now, A = 1 / ((en[i] > t ? en[i] : t) + 3.0e-4f);
            o[i] = amt[i] * A * (ev * 2 * y * q + od * y * (3 * q * q - y * y) * A);        /* sin 2x, sin 3x */
        }
        float sum = 0; for (float x : o) sum += x; return sum;
    }
};
struct Shine : Engine {
    static constexpr int N = Tones::N, LO = 17; double sr = 48000; Tones b; int used = N; float up[2][2] = {}, pr[2][2] = {}, lev[3] = {}, lift[2] = {}, ka = 0, tune = -1, kUp = 0, kE = 0, kF = 0, kS = 0, gP = 0; Smooth sA[3], sMix, sOE, sW; Spy spy;
    void prepare(double r, int) override { sr = r; kE = 1 - coef(9, sr); kF = 1 - coef(45, sr); kS = 1 - coef(300, sr); kUp = 1 - coef(25, sr); for (auto &s : sA) s.prepare(sr); sMix.prepare(sr); sOE.prepare(sr); sW.prepare(sr); spy.prepare(sr); reset(); }
    void reset() override { b.reset(); for (auto &c : up) c[0] = c[1] = 0; for (auto &c : pr) c[0] = c[1] = 0; lev[0] = lev[1] = lev[2] = lift[0] = lift[1] = 0; tune = -1; for (auto &s : sA) s.first = true; sMix.first = sOE.first = sW.first = true; }
    static double freq(int k) { return k < LO ? 85 * std::pow(2.0, k / 6.0) : 850 * std::pow(2.0, (k - LO) / 5.0); }     /* 85 .. 540 Hz: WARMTH, 850 .. 5800 Hz: PRESENCE and AIR */
    void process(float *L, float *R, int n, const float *p, const Host &) override
    {
        if (p[TUNE] != tune) { tune = p[TUNE]; used = 0; for (int k = 0; k < N; k++) { const double f = freq(k) * tune; b.set(k, f, k < LO ? 11 : 8.5, sr); if (f * 3.4 < sr * 0.5) used = k + 1; } ka = 1 - (float)std::exp(-6.283185307179586 * std::min(7000.0 * tune, sr * 0.4) / sr); gP = (float)std::tan(3.141592653589793 * std::min(3000.0 * tune, sr * 0.4) / sr); }
        const float sh = p[SHINE], amt[] = {p[WARMTH] * sh, p[PRESENCE] * sh, p[AIR] * sh}; float h2 = 0, h3 = 0, add = 0, base = 0; const float d = 1 / (1 + gP * (gP + 1.7f));
        for (int i = 0; i < n; i++) {
            const float oe = sOE(p[ODDEVEN]), ev = 0.5f + 0.5f * oe, od = 0.5f - 0.5f * oe; float a[3]; for (int k = 0; k < 3; k++) a[k] = sA[k](amt[k]);
            const float in[2] = {L[i], R[i]}; float wet[2] = {}, hi[2], mi[2];
            /* what is there already: the top (a gentle shelf) and the upper middle (a wide bell) */
            for (int c = 0; c < 2; c++) {
                up[c][0] += ka * (in[c] - up[c][0]); hi[c] = in[c] - up[c][0];
                const float hp = (in[c] - (gP + 1.7f) * pr[c][0] - pr[c][1]) * d, bp = gP * hp + pr[c][0]; pr[c][0] = gP * hp + bp; const float lp = gP * bp + pr[c][1]; pr[c][1] = gP * bp + lp; mi[c] = 1.7f * bp;
            }
            const auto sq = [](const float *x) { return x[0] * x[0] + x[1] * x[1]; };
            lev[0] += kS * (sq(in) - lev[0]); lev[1] += kF * (sq(mi) - lev[1]); lev[2] += kF * (sq(hi) - lev[2]);
            if ((i & 15) == 0) for (int k = 0; k < 2; k++) {
                /* most where the band is weak against the whole, nothing where it is noise or as good as silent */
                const float r = std::sqrt((lev[k + 1] + 1e-12f) / (lev[0] + 1e-11f)), abs = std::sqrt(lev[k + 1]), floor = k ? 2.0e-4f : 3.0e-4f, on = abs * abs / (abs * abs + floor * floor), most = k ? 2.4f : 1.3f;
                lift[k] += 16 * kUp * (most * on / (1 + (k ? 4.0f : 1.6f) * r) - lift[k]); }
            for (int c = 0; c < 2; c++) wet[c] = mi[c] * lift[0] * a[1] + hi[c] * lift[1] * a[2];
            if ((i & 15) == 0) for (int k = 0; k < N; k++) b.amt[k] = k >= used ? 0 : k < LO ? a[0] * 0.13f : a[1] * (k < 26 ? 0.034f : 0.018f) + a[2] * (k < 26 ? 0.012f : 0.045f);
            if (a[0] + a[1] + a[2] > 1.0e-5f) for (int c = 0; c < 2; c++) wet[c] += b(c, in[c], ev, od, kE);
            /* WIDTH: what is new is pushed apart, the original stays where it is */
            const float w = sW(p[WIDTH]), mid = 0.5f * (wet[0] + wet[1]), sd = 0.5f * (wet[0] - wet[1]) * (1 + 1.4f * w), mx = sMix(p[MIX]);
            add = std::max(add, std::fabs(wet[0])); base = std::max(base, std::fabs(in[0]));
            L[i] = in[0] + mx * (mid + sd); R[i] = in[1] + mx * (mid - sd);
            spy(0.5f * (L[i] + R[i]), m.data() + 8, 80);
            if (i == 0) { const float all = 0.45f * (a[0] + a[1] + a[2]); h2 = ev * all; h3 = od * all; }
        }
        m[0] = h2; m[1] = h3; m[2] = add; m[3] = base;
    }
};
} // namespace
std::unique_ptr<Engine> fxMakeEngine() { return std::make_unique<Shine>(); }
