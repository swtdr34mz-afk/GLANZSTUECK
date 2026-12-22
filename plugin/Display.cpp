/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (GLANZSTÜCK) */
/* A cut diamond over the spectrum: the more harmonics are added, the more it sparkles - on the highs of the sound itself. */
#include "FxCanvas.h"
using juce::Colour;

namespace
{
struct Pic : FxDisplay {
    struct Star { float x, y, r, life; }; std::vector<Star> st; juce::Random r{5}; float l[80] = {}, h2 = 0, h3 = 0, add = 0, shown = -1; int still = 0; float t = 0;
    bool advance(const fx::View &v) override
    {
        float s = 0, hi = 0; for (int i = 0; i < 80; i++) { const float w = v.meter(i + 8); l[i] += (w - l[i]) * (w > l[i] ? 0.6f : 0.18f); s += l[i] * 5; if (i > 48) hi += l[i]; }
        h2 += (v.meter(0) - h2) * 0.2f; h3 += (v.meter(1) - h3) * 0.2f; const float a = juce::jlimit(0.0f, 1.0f, (fx::lin2db(v.meter(2)) + 60) / 50); add += (a - add) * (a > add ? 0.7f : 0.12f); t += v.dt * (0.2f + add);
        if (r.nextFloat() < add * 0.55f * juce::jmin(1.0f, hi / 8) && st.size() < 26) st.push_back({0.52f + 0.45f * r.nextFloat(), 16 + 54 * r.nextFloat(), 1.5f + 4 * r.nextFloat(), 1});
        for (auto &q : st) q.life -= v.dt * 1.6f; st.erase(std::remove_if(st.begin(), st.end(), [](const Star &q) { return q.life <= 0; }), st.end());
        s += add * 40 + (h2 + h3) * 20 + (float)st.size(); still = std::abs(s - shown) < 0.02f && st.empty() ? still + 1 : 0; shown = s; return still < 3;
    }
    static void star(fx::Canvas &c, float X, float Y, float q, float al)
    {
        for (int k = 0; k < 2; k++) { juce::Path p; p.startNewSubPath(-q, 0); p.quadraticTo(-q * 0.05f, -q * 0.02f, 0, -q * 0.05f); p.quadraticTo(q * 0.05f, -q * 0.02f, q, 0); p.quadraticTo(q * 0.05f, q * 0.02f, 0, q * 0.05f); p.quadraticTo(-q * 0.05f, q * 0.02f, -q, 0); p.closeSubPath(); c.g.setColour(juce::Colours::white.withAlpha(al)); c.g.fillPath(p, juce::AffineTransform::rotation(k ? fx::PI / 2 : 0).translated(X, Y)); }
        c.dot(X, Y, q * 0.07f, juce::Colours::white.withAlpha(al));
    }
    void draw(const fx::View &, const fx::Layer &layer) override
    {
        layer([this](fx::Canvas &c) { juce::ColourGradient g(c.a.withMultipliedBrightness(0.16f + 0.16f * add), c.A / 2, 47, Colour(0xff020304), c.A, 47, true); g.addColour(0.45, c.a.withMultipliedBrightness(0.07f)); c.g.setGradientFill(g); c.g.fillAll(); }, 0);
        layer([this](fx::Canvas &c) { for (int i = 0; i < 80; i++) { const float q = (float)i / 79, h = 58 * l[i]; c.rect(6 + (c.A - 12) * q - 0.5f, 92 - h, 1.0f, h, c.a.withMultipliedBrightness(0.45f).interpolatedWith(c.hi, q).withAlpha(0.45f + 0.5f * q)); } }, 0.6f);
        layer([this](fx::Canvas &c) {
            struct F { float p[6]; float s; }; static const F fac[] = {{{-17, -22, -31, -6, -12, -6}, .55f}, {{-17, -22, -12, -6, 0, -22}, .95f}, {{0, -22, -12, -6, 12, -6}, .72f}, {{0, -22, 12, -6, 17, -22}, 1}, {{17, -22, 12, -6, 31, -6}, .45f}, {{-31, -6, -12, -6, 0, 33}, .35f}, {{-12, -6, 12, -6, 0, 33}, .85f}, {{12, -6, 31, -6, 0, 33}, .22f}, {{-31, -6, -21.5f, -6, 0, 33}, .62f}, {{12, -6, 20, -6, 0, 33}, .5f}};
            const float cx = c.A / 2, cy = 47, k = 1.13f; int n = 0;
            for (auto &f : fac) { const float s = juce::jlimit(0.12f, 1.0f, f.s * (0.62f + 0.38f * add) + 0.16f * std::sin(t * 2.2f + (float)n++ * 1.9f)); juce::Path p; p.addTriangle(cx + f.p[0] * k, cy + f.p[1] * k, cx + f.p[2] * k, cy + f.p[3] * k, cx + f.p[4] * k, cy + f.p[5] * k);
                c.g.setGradientFill({Colour(0xff081418).interpolatedWith(c.hi, s), cx + f.p[0] * k, cy + f.p[1] * k, Colour(0xff040a0c).interpolatedWith(c.a, s * 0.75f), cx + f.p[4] * k, cy + f.p[5] * k, false}); c.g.fillPath(p); c.stroke(p, 0.35f, c.hi.withAlpha(0.75f)); }
        }, 0.5f);
        layer([this](fx::Canvas &c) { const float cx = c.A / 2, cy = 47, k = 1.13f, z = 0.35f + 0.65f * add; star(c, cx + 17 * k, cy - 22 * k, 19 * z, 1); star(c, cx - 29 * k, cy - 7 * k, 10 * z, 0.9f); star(c, cx + 6, cy + 17, 7 * z, 0.8f); for (auto &q : st) star(c, 6 + (c.A - 12) * q.x, q.y, q.r * 1.4f, std::sin(fx::PI * q.life)); }, 1.2f);
        layer([this](fx::Canvas &c) { c.text("HARMONICS", 7, 13, 7.0f, c.a); c.text("2nd  " + juce::String(juce::roundToInt(h2 * 60)) + " %", 7, 22, 6.4f, c.hi); c.text("3rd  " + juce::String(juce::roundToInt(h3 * 60)) + " %", 7, 30, 6.4f, c.hi); }, 0.4f);
    }
};
} // namespace
std::unique_ptr<FxDisplay> fxMakeDisplay() { return std::make_unique<Pic>(); }
