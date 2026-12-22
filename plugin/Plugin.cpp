/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (GLANZSTUECK) */
/* GLANZSTUECK: an exciter. Three bands are bent beside the signal - each measured against its own level, so quiet parts
 * shine as much as loud ones - and only the new harmonics come back. The original is never touched. */
#include "FxStft.h"
using namespace fx;

enum { SHINE, WARMTH, PRESENCE, AIR, TUNE, ODDEVEN, WIDTH, MIX };
const Spec &fxSpec()
{
    static const Spec s{
        "GLANZST\xC3\x9C" "CK", "GLANZSTUECK", "glanzstueck", "EXCITER", 0xff2fe0ffu, 4, Lay::L2,
        {{"shine", "Shine", 0, 1, 0.4f}, {"warmth", "Warmth", 0, 1, 0.35f}, {"presence", "Presence", 0, 1, 0.5f}, {"air", "Air", 0, 1, 0.6f},
         {"tune", "Tune", 0.5f, 2, 1, Unit::Plain, 1}, {"oddeven", "Odd / Even", -1, 1, 0.2f}, {"width", "Width", 0, 1, 0.3f}, {"mix", "Mix", 0, 1, 1}},
        SHINE, "SHINE", {WARMTH, PRESENCE, AIR, MIX}, {WARMTH, PRESENCE, AIR, TUNE, ODDEVEN, WIDTH, MIX},
        {{"INIT", {}},
         {"MORNING AIR", {{SHINE, 0.55f}, {WARMTH, 0.1f}, {PRESENCE, 0.25f}, {AIR, 0.9f}, {ODDEVEN, 0.5f}, {WIDTH, 0.6f}}},
         {"SMALL SPEAKER BASS", {{SHINE, 0.65f}, {WARMTH, 0.95f}, {PRESENCE, 0.15f}, {AIR, 0.1f}, {ODDEVEN, -0.2f}, {WIDTH, 0}}},
         {"VOICE UP FRONT", {{SHINE, 0.5f}, {WARMTH, 0.3f}, {PRESENCE, 0.8f}, {AIR, 0.5f}}}}};
    return s;
}
namespace
{
struct Shine : Engine {
    double sr = 48000; struct Band { Biquad in[2], post[2]; Over4 os; float env = 0, bend = 0; }; Band b[2][3];
    Delay dry[2]; Smooth sA[3], sMix, sOE, sW; float tune = -1; Spy spy;
    int latency() const override { return Over4::latency; }
    void prepare(double r, int) override { sr = r; for (auto &d : dry) d.prepare(Over4::latency); for (auto &s : sA) s.prepare(sr); sMix.prepare(sr); sOE.prepare(sr); sW.prepare(sr); spy.prepare(sr); reset(); }
    void reset() override { for (auto &c : b) for (auto &q : c) { for (int k = 0; k < 2; k++) { q.in[k].reset(); q.post[k].reset(); } q.os.reset(); q.env = q.bend = 0; } for (auto &d : dry) d.reset(); tune = -1; for (auto &s : sA) s.first = true; sMix.first = sOE.first = sW.first = true; }
    void process(float *L, float *R, int n, const float *p, const Host &) override
    {
        static const float lo[] = {70, 900, 3800}, hi[] = {260, 2600, 9000}, cut[] = {150, 1900, 7500};
        if (p[TUNE] != tune) { tune = p[TUNE]; for (auto &c : b) for (int k = 0; k < 3; k++) { c[k].in[0].hp(lo[k] * tune, 0.7071, sr); c[k].in[1].lp(std::min(sr * 0.45, (double)hi[k] * tune), 0.7071, sr); c[k].post[0].hp(cut[k] * tune, 0.7071, sr); c[k].post[1].hp(cut[k] * tune, 0.7071, sr); } }
        const float kA = coef(2, sr), kR = coef(60, sr), amt[] = {p[WARMTH] * p[SHINE] * 1.6f, p[PRESENCE] * p[SHINE] * 1.3f, p[AIR] * p[SHINE] * 2.6f};
        float h2 = 0, h3 = 0, add = 0, base = 0;
        for (int i = 0; i < n; i++) {
            float *io[2] = {L, R}, wet[2] = {}; const float oe = sOE(p[ODDEVEN]), ev = 0.5f + 0.5f * oe, od = 0.5f - 0.5f * oe; float g[3]; for (int k = 0; k < 3; k++) g[k] = sA[k](amt[k]);
            for (int c = 0; c < 2; c++)
                for (int k = 0; k < 3; k++) {
                    auto &q = b[c][k]; const float x = q.in[1](q.in[0](io[c][i])), a = std::fabs(x);
                    q.env = a > q.env ? a + kA * (q.env - a) : a + kR * (q.env - a);
                    const float e = q.env + 1e-5f, s = clamp(x / e, -1.6f, 1.6f);
                    /* the second and the third harmonic alone (Chebyshev), on the level of the band itself */
                    const float y = q.os(s, [&](float v) { v = clamp(v, -1.25f, 1.25f); return ev * (2 * v * v - 1) + od * (4 * v * v * v - 3 * v); });
                    q.bend += 0.02f * (e - q.bend);
                    const float o = q.post[1](q.post[0](y * q.bend)) * g[k] * 0.55f; wet[c] += o;
                    if (c == 0) { h2 = std::max(h2, ev * g[k]); h3 = std::max(h3, od * g[k]); }
                }
            /* WIDTH: the new harmonics are pushed apart, the original stays where it is */
            const float w = sW(p[WIDTH]), mid = 0.5f * (wet[0] + wet[1]), sd = 0.5f * (wet[0] - wet[1]) * (1 + 2 * w), mx = sMix(p[MIX]);
            const float d0 = dry[0](L[i]), d1 = dry[1](R[i]); add = std::max(add, std::fabs(wet[0])); base = std::max(base, std::fabs(d0));
            L[i] = d0 + mx * (mid + sd); R[i] = d1 + mx * (mid - sd);
            spy(0.5f * (L[i] + R[i]), m.data() + 8, 80);
        }
        m[0] = h2; m[1] = h3; m[2] = add; m[3] = base;
    }
};
} // namespace
std::unique_ptr<Engine> fxMakeEngine() { return std::make_unique<Shine>(); }
