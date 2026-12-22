#include "fxtest.h"
enum { SHINE, WARMTH, PRESENCE, AIR, TUNE, ODDEVEN, WIDTH, MIX };
/* everything that stands between the tones of the pad's chord (their harmonics, the sums the bands may make, all left out): distortion and noise */
static double dirt(const Take &t)
{
    const double f[] = {130.81, 164.81, 196.0, 246.94, 293.66}; const int N = 16384; double s = 0; int cnt = 0;
    std::vector<double> tones; for (double q : f) for (int h = 1; h < 70; h++) for (double d : {1.0013, 0.9987}) tones.push_back(q * h * d);
    std::vector<double> win((size_t)N); for (int i = 0; i < N; i++) { const double x = 6.283185307179586 * i / N; win[(size_t)i] = 0.35875 - 0.48829 * std::cos(x) + 0.14128 * std::cos(2 * x) - 0.01168 * std::cos(3 * x); }
    for (double z = 70; z < 16000; z *= 1.013) { double near = 1e9; for (double q : tones) near = std::min(near, std::fabs(q - z)); if (near < 15) continue;
        double re = 0, im = 0; const double c = 2 * std::cos(6.283185307179586 * z / 48000); double s1 = 0, s2 = 0; for (int i = 0; i < N; i++) { const double y = win[(size_t)i] * t.L[(size_t)(48000 + i)] + c * s1 - s2; s2 = s1; s1 = y; } re = s1 * s1 + s2 * s2 - c * s1 * s2; (void)im; s = std::max(s, re); cnt++; }
    return 10 * std::log10(s) - 20 * std::log10(0.35875 * N / 2);
}
void pluginTests()
{
    struct { double f; int k; } c[] = {{150, WARMTH}, {1500, PRESENCE}, {4600, AIR}};
    for (auto &q : c) for (double dB : {-12.0, -36.0}) { auto v = values(); v[WARMTH] = v[PRESENCE] = v[AIR] = 0; v[SHINE] = 1; v[(size_t)q.k] = 1; v[ODDEVEN] = 0; auto o = run(v, sine(48000, 2, q.f, dB), 48000); const double b = toneDb(o.L, q.f, 48000, 48000), h2 = toneDb(o.L, 2 * q.f, 48000, 48000) - b, h3 = toneDb(o.L, 3 * q.f, 48000, 48000) - b, h4 = toneDb(o.L, 4 * q.f, 48000, 48000) - b; std::printf("  %.0f Hz at %.0f dB: %+.1f dB, 2nd %.0f, 3rd %.0f, 4th %.0f dB\n", q.f, dB, b - dB, h2, h3, h4); CHECK(h2 > -42 && h2 < -14 && h3 > -45 && h3 < -14 && h4 < -50, "%.0f Hz: harmonics", q.f); CHECK(b - dB > -1.0 && b - dB < 7, "the tone changes by %.1f dB", b - dB); }
    { auto v = values(); v[SHINE] = 0; auto in = drums(48000, 1), o = run(v, in, 48000); double d = 0; for (size_t i = 0; i < in.L.size(); i++) d = std::max(d, (double)std::fabs(o.L[i] - in.L[i])); CHECK(d < 1e-5, "SHINE 0 is not the original"); }
    /* the report "it only adds noise and distortion": a chord stays a chord, quiet noise stays quiet */
    const auto in = pad(48000, 2); const double ref = rms(in.L);
    for (int pr = 0; pr < 5; pr++) { auto v = values(pr < 4 ? pr : 0); if (pr == 4) { v[SHINE] = v[WARMTH] = v[PRESENCE] = v[AIR] = 1; v[ODDEVEN] = 0; } auto o = run(v, in, 48000); const double x = dirt(o) - ref; std::printf("  program %d%s: between the tones %.0f dB (before %.0f)\n", pr, pr == 4 ? " (everything up)" : "", x, dirt(in) - ref); /* (the bass program and the maximum: the soft sum of two neighbouring notes is all there is) */ CHECK(x < (pr == 4 ? -36 : pr == 2 ? -40 : -53), "program %d: distortion or noise between the tones (%.0f dB)", pr, x); }
    { Take h; std::mt19937 g(8); std::uniform_real_distribution<float> u(-1, 1); for (int i = 0; i < 96000; i++) { h.L.push_back(u(g) * 2.0e-4f); h.R.push_back(u(g) * 2.0e-4f); } for (int pr = 0; pr < 4; pr++) { const double x = rms(run(values(pr), h, 48000).L, 48000) - rms(h.L, 48000); std::printf("  noise at -79 dB: %+.1f dB\n", x); CHECK(x < 1.5, "raises the noise floor"); } }
    /* and it does shine */
    { fx::Biquad f; f.hp(6000, 0.7, 48000); fx::Biquad f2 = f; auto a = drums(48000, 3), o = run(values(), a, 48000); for (auto &x : a.L) x = f(x); for (auto &x : o.L) x = f2(x); const double d = rms(o.L) - rms(a.L); std::printf("  INIT: %+.1f dB of air\n", d); CHECK(d > 1.5 && d < 7, "INIT does not shine (%.1f dB)", d); }
}
