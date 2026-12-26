#pragma once
#include "Common.h"
#include <complex>
#include <memory>

/** The shelf. Eight loops of ours, calculated at whatever pitch is wanted, and eight places for the user's own. */
namespace sting
{
constexpr int ours = 8, places = 16; constexpr double home = 987.767;       // the note the measured sting lands on
inline const char* loopName (int i) { static const char* n[] = { "Noise burst", "Low buzz", "Gliding tone", "Organ note", "Struck metal", "Plucked string", "Voice", "Scraped wire" }; return i >= 0 && i < ours ? n[i] : ""; }

/** A loop of the user's own: its sound, where it is fed in from, and its strongest pitch there. */
struct Loop { std::vector<float> y; double rate = 48000, root = 440; int start = 0; };
using Shelf = std::array<std::shared_ptr<const Loop>, places>;

inline void fourier (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1) { const auto w = std::polar (1.0, -2 * pi / (double) len); for (size_t i = 0; i < n; i += len) { std::complex<double> v = 1; for (size_t k = 0; k < len / 2; ++k, v *= w) { const auto p = a[i + k], q = a[i + k + len / 2] * v; a[i + k] = p + q; a[i + k + len / 2] = p - q; } } }
}
/** The strongest pitch in the third of a second from its start. */
inline double strongest (const Loop& l)
{
    const size_t n = 32768, have = std::min ({ l.y.size() - (size_t) std::min ((size_t) l.start, l.y.size()), n / 2, (size_t) (l.rate * 0.34) }); if (have < 64) return 440;
    std::vector<std::complex<double>> a (n); for (size_t i = 0; i < have; ++i) a[i] = l.y[(size_t) l.start + i] * (0.5 - 0.5 * std::cos (2 * pi * (double) i / (double) have)); fourier (a);
    size_t best = 1; double top = 0; for (size_t k = (size_t) (40 * n / l.rate); k < (size_t) (8000 * n / l.rate) && k + 1 < n / 2; ++k) if (const double p = std::norm (a[k]); p > top) { top = p; best = k; }
    if (top < 1e-12) return 440; const double A = std::log (std::norm (a[best - 1]) + 1e-30), B = std::log (std::norm (a[best]) + 1e-30), C = std::log (std::norm (a[best + 1]) + 1e-30), d = A - 2 * B + C;
    return ((double) best + (std::abs (d) > 1e-9 ? 0.5 * (A - C) / d : 0)) * l.rate / (double) n;
}

/** Noise with only a band let through: second-order, twice. */
inline void band (std::vector<double>& y, double lo, double hi, double rate)
{
    const double f = std::sqrt (lo * hi), w = 2 * pi * std::min (f, rate * 0.4) / rate, q = std::clamp (f / (hi - lo), 0.3, 40.0), a = std::sin (w) / (2 * q), c = std::cos (w);
    for (int pass = 0; pass < 2; ++pass) { double z1 = 0, z2 = 0; for (auto& v : y) { const double o = (a * v) / (1 + a) + z1; z1 = 2 * c / (1 + a) * o + z2; z2 = -a * v / (1 + a) - (1 - a) / (1 + a) * o; v = o; } }
}

/** One of our loops, half a second long and brought to f. wide: how broad its noise and buzz are, 1 as measured. */
inline std::vector<double> ourLoop (int kind, double f, double wide, double rate)
{
    f = std::clamp (f, 30.0, rate * 0.3); const double sec = 0.5, join = kind == 4 || kind == 5 || kind == 2 ? 0 : 0.04; const int n = (int) (sec * rate), m = (int) (join * rate), all = n + m; std::vector<double> y ((size_t) all, 0.0); Random r; r.s = 1970 + (uint32_t) kind;
    const auto sine = [&] (double hz, double amp, double die, double phase = 0) { if (hz > rate * 0.45) return; for (int i = 0; i < all; ++i) { const double t = i / rate; y[(size_t) i] += amp * std::exp (-t * die) * std::sin (2 * pi * hz * t + phase); } };
    const double width = std::min (340 * wide, f * 0.8);
    switch (kind)
    {
        case 0: { std::vector<double> z ((size_t) (all + (int) (0.1 * rate))); for (auto& v : z) v = r.bell(); band (z, std::max (25.0, f - width / 2), f + width / 2, rate); std::copy (z.end() - all, z.end(), y.begin()); break; }
        case 1:     // every other harmonic of a low hum, as a square wave has them, inside a flat band; one of them is the note itself
        {
            const double hum = f / std::max (1.0, std::round (f / (90.3 * wide))), half = std::max (0.81 * width, 1.1 * hum); const int own = (int) std::lround (f / hum);
            for (int h = own % 2 == 0 ? 2 : 1; h * hum < rate * 0.4 && h * hum < f + 4 * half; h += 2) if (const double a = 1 / (1 + std::pow ((h * hum - f) / half, 4)) * own / h; h * hum > f - 4 * half) sine (h * hum, a, 0); break;
        }
        case 2: { double p = 0; for (int i = 0; i < all; ++i) { p += 2 * pi * f * (1.012 - 0.047 * i / all) / rate; y[(size_t) i] = std::tanh (4 * std::sin (p)); } break; }
        case 3: sine (f, 1, 0); sine (2 * f, 0.35, 0); sine (3 * f, 0.15, 0); sine (f / 2, 0.25, 0); break;
        case 4: { const double ratio[] = { 1, 1.19, 1.51, 2, 2.74, 3.2 }; for (int i = 0; i < 6; ++i) sine (f * ratio[i], 1 / (1 + 0.4 * i), 5 + 3 * i, i); break; }
        case 5: { const double amp[] = { 0.5, 0.7, 0.5, 1, 0.4, 0.5, 0, 0.3 }; for (int h = 1; h <= 8; ++h) if (amp[h - 1] > 0) sine (f * h / 4, amp[h - 1], 4 + h); break; }
        case 6: { const double g = 130, e = std::max (60.0, 0.06 * f); double p = 0; const int most = (int) (std::min (rate * 0.4, 9000.0) / g);
                  std::vector<double> amp; for (int h = 1; h <= most; ++h) amp.push_back (std::exp (-std::pow ((g * h - f) / (e + 40), 2)) + 0.4 * std::exp (-std::pow ((g * h - 1.5 * f) / (e + 60), 2)));
                  for (int i = 0; i < all; ++i) { const double t = i / rate; p = 2 * pi * g * t + 0.5 * std::sin (2 * pi * 6 * t); double v = 0; for (int h = 0; h < most; ++h) if (amp[(size_t) h] > 1e-3) v += amp[(size_t) h] * std::sin ((h + 1) * p); y[(size_t) i] = v; } break; }
        case 7: { std::vector<double> z ((size_t) (all + (int) (0.1 * rate))); double p = 0; for (size_t i = 0; i < z.size(); ++i) { p += (70 - 25.0 * i / z.size()) / rate; z[i] = 0.02 * r.bell(); if (p >= 1) { p -= 1; z[i] += 1; } } band (z, f * 0.8, f * 1.35, rate); std::copy (z.end() - all, z.end(), y.begin()); break; }
        default: break;
    }
    for (int i = 0; i < m; ++i) { const double x = (double) i / m; y[(size_t) i] = y[(size_t) i] * std::sqrt (x) + y[(size_t) (n + i)] * std::sqrt (1 - x); }      // the splice
    y.resize ((size_t) n); double e = 0; for (double v : y) e += v * v; e = std::sqrt (e / n); if (e > 1e-9) for (auto& v : y) v *= 0.2 / e; return y;
}
/** A loop of the user's, played at another speed, as tape. Goes round as often as it is asked to. */
inline std::vector<double> atSpeed (const Loop& l, double speed, int n, double rate)
{
    std::vector<double> y ((size_t) n, 0.0); const int from = std::clamp (l.start, 0, std::max (0, (int) l.y.size() - 64)), len = (int) l.y.size() - from; if (len < 64) return y;
    const double step = std::clamp (speed, 1 / 32.0, 32.0) * l.rate / rate, cut = std::min (1.0, 1 / step), reach = std::min (8 / cut, 128.0); const int splice = std::min (len / 8, (int) (0.005 * l.rate));
    double p = 0; for (int i = 0; i < n; ++i, p += step)
    {
        while (p >= len) p -= len; double sum = 0, all = 0;
        for (int k = (int) std::ceil (p - reach); k <= (int) std::floor (p + reach); ++k)
        {
            const double d = k - p, x = pi * d * cut, w = (std::abs (x) < 1e-9 ? 1 : std::sin (x) / x) * (0.5 + 0.5 * std::cos (pi * d / reach)); all += w; int j = k; while (j < 0) j += len; while (j >= len) j -= len;
            const double edge = std::min (1.0, (double) std::min (j, len - 1 - j) / std::max (1, splice)); sum += w * edge * l.y[(size_t) (from + j)];
        }
        y[(size_t) i] = sum / std::max (1e-9, all);
    }
    double e = 0; for (double v : y) e += v * v; e = std::sqrt (e / n); if (e > 1e-6) for (auto& v : y) v *= 0.2 / e; return y;
}
}
