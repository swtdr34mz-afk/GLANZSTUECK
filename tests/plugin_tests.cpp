#include "fxtest.h"
enum { SHINE, WARMTH, PRESENCE, AIR, TUNE, ODDEVEN, WIDTH, MIX };
void pluginTests()
{
    struct { double f; int k; } c[] = {{150, WARMTH}, {1500, PRESENCE}, {5500, AIR}};
    for (auto &q : c) for (double dB : {-12.0, -36.0}) { auto v = values(); v[WARMTH] = v[PRESENCE] = v[AIR] = 0; v[SHINE] = 1; v[(size_t)q.k] = 1; v[ODDEVEN] = 0; auto o = run(v, sine(48000, 2, q.f, dB), 48000); const double b = toneDb(o.L, q.f, 48000, 48000), h2 = toneDb(o.L, 2 * q.f, 48000, 48000) - b, h3 = toneDb(o.L, 3 * q.f, 48000, 48000) - b; std::printf("  %.0f Hz at %.0f dB: 2nd %.0f, 3rd %.0f dB\n", q.f, dB, h2, h3); CHECK(h2 > -28 && h2 < -3 && h3 > -30, "%.0f Hz: harmonics", q.f); CHECK(std::fabs(b - dB) < 1.5, "the original changes (%.1f dB)", b - dB); }
    { auto v = values(); v[SHINE] = 0; auto in = drums(48000, 1), o = run(v, in, 48000); double d = 0; for (size_t i = 28; i < in.L.size(); i++) d = std::max(d, (double)std::fabs(o.L[i] - in.L[i - 28])); CHECK(d < 1e-5, "SHINE 0 is not the original"); }
    { auto v = values(); v[SHINE] = v[AIR] = 1; auto o = run(v, sine(48000, 2, 9500, -10), 48000); const double al = std::max(toneDb(o.L, 48000 - 3 * 9500, 48000, 48000), toneDb(o.L, 1000, 48000, 48000)); std::printf("  aliases of 9.5 kHz: %.0f dB\n", al); CHECK(al < -44, "aliasing"); }
}
