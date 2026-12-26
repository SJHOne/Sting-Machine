// The engine against the measurements. No JUCE.
#include "Sting.h"
#include <chrono>
#include <cstdio>
#include <limits>
#include <string>
using namespace sting;
static int failures = 0;
static void check (bool ok, const std::string& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.c_str()); failures += ! ok; }
static std::string num (double v, int p = 1) { char b[40]; std::snprintf (b, sizeof b, "%.*f", p, v); return b; }
/** The strongest pitch, or the middle of the energy, in a stretch. */
static double pitch (const std::vector<double>& y, double rate, double from, double len, double lo, double hi, bool middle)
{
    const size_t n = 65536; std::vector<std::complex<double>> a (n); const size_t s = (size_t) (from * rate), m = std::min (n, (size_t) (len * rate)); for (size_t i = 0; i < m && s + i < y.size(); ++i) a[i] = y[s + i] * (0.5 - 0.5 * std::cos (2 * pi * i / m)); fourier (a);
    double top = 0, best = 0, e = 0, c = 0; for (size_t k = (size_t) (lo * n / rate); k < hi * n / rate; ++k) { const double p = std::norm (a[k]); e += p; c += p * k; if (p > top) { top = p; best = (double) k; } } return (middle ? c / e : best) * rate / n;
}
static double rms (const std::vector<double>& y, size_t a, size_t n) { double e = 0; for (size_t i = a; i < a + n && i < y.size(); ++i) e += y[i] * y[i]; return std::sqrt (e / n); }
int main()
{
    for (double rate : { 44100.0, 48000.0, 96000.0 })
    {   // The shifter alone: one tone in, one tone out, and no image.
        Dome d; d.prepare (rate); std::vector<double> y; double p = 0; for (int i = 0; i < rate * 1.5; ++i) { const double x = std::sin (2 * pi * 1000 * i / rate), a = d.chain (x, 0), b = d.chain (x, 6); p -= 90.3 / rate; const double o = a * std::cos (2 * pi * p) + b * std::sin (2 * pi * p); if (i > rate / 2) y.push_back (o); }
        const double f = pitch (y, rate, 0, 0.9, 500, 1500, false); auto line = [&] (double hz) { double c = 0, s = 0; for (size_t i = 0; i < y.size(); ++i) { const double w = 0.5 - 0.5 * std::cos (2 * pi * i / y.size()); c += w * y[i] * std::cos (2 * pi * hz * i / rate); s += w * y[i] * std::sin (2 * pi * hz * i / rate); } return std::hypot (c, s); };
        const double image = 20 * std::log10 (line (1090.3) / line (909.7)); check (std::abs (f - 909.7) < 1 && image < -45, "at " + num (rate, 0) + " a shift of -90.3 takes 1000 c/s to " + num (f) + ", its image at dB " + num (image));
    }
    for (double rate : { 44100.0, 48000.0, 96000.0 })
    {   // One turn takes as long as it says.
        Machine m; m.prepare (rate); Turn t; t.shift = 0; t.feedback = 1; t.drive = 0.33; std::vector<double> y; for (int i = 0; i < rate * 2.2; ++i) { const double u = i / rate - 0.03; y.push_back (m.next (0.2 * std::sin (2 * pi * 1500 * u) * std::exp (-std::pow (u / 0.008, 2)), t)); }
        auto centre = [&] (double at) { double e = 0, c = 0; for (int i = (int) ((at - 0.06) * rate); i < (at + 0.06) * rate; ++i) if (i >= 0) { e += y[(size_t) i] * y[(size_t) i]; c += y[(size_t) i] * y[(size_t) i] * i / rate; } return c / e; };
        const double one = (centre (0.03 + 1.48) - centre (0.03 + 0.148)) / 9; check (std::abs (one - 0.148) < 0.0005, "a turn takes ms " + num (one * 1000, 2) + " of 148 at " + num (rate, 0));
    }
    Settings s; s.haze = 0; Shelf none; s.part[1].on = 0; s.part[0].a = 1;
    { auto q = s; q.part[0].a = 0; const auto y = runOf (q, q.part[0], none); const double a = pitch (y, 48000, 0.25, 0.3, 1200, 3300, true), b = pitch (y, 48000, 2.25, 0.3, 700, 2300, true); check (std::abs ((b - a) / 2 + 610) < 25, "the scream falls c/s each second: " + num ((b - a) / 2) + " (measured 589, predicted 610)"); }
    {   // It lands on the note, from either side.
        for (int note : { 60, 71, 83 }) { Settings q = s; q.note = note; q.part[0].a = 3; q.part[0].feed = 0.3; q.part[0].round = 1; q.part[0].shift = -50; q.part[0].feedback = 0.9; const auto y = runOf (q, q.part[0], none); const double f = pitch (y, 48000, 3.02, 0.25, hertz (note) * 0.8, hertz (note) * 1.2, false), cents = 1200 * std::log2 (f / hertz (note)); check (std::abs (cents) < 5, "the rise lands on note " + std::to_string (note) + ", cents out " + num (cents)); const double early = rms (y, 24000, 24000), late = rms (y, 120000, 24000); check (early < 0.5 * late, "growing as it comes, dB " + num (20 * std::log10 (late / early))); }
        Settings q = s; q.part[0].a = 3; for (double land : { 1.0, 3.0, 5.92 }) { q.landing = land; const auto y = runOf (q, q.part[0], none); const double f = pitch (y, 48000, land - 0.12, 0.24, 600, 1500, true); check (std::abs (f - home) < 100, "a scream landing at " + num (land) + " s is then near the note: " + num (f, 0)); }
        q.landing = 3; q.part[0].shift = 80; check (pathOf (q, q.part[0]).start == 40 && std::abs (40 + pathOf (q, q.part[0]).shift * 3 / 0.148 - home) < 0.01, "a rise too steep to fit is eased, and still lands");
    }
    {   // Feedback means what it says.
        Settings q = s; q.part[0].a = 0; q.tail = 3; for (double fb : { 0.8, 1.0 }) { q.part[0].feedback = fb; const auto y = runOf (q, q.part[0], none); const double dB = 20 * std::log10 (rms (y, 96000, 24000) / rms (y, 24000, 24000)) * 0.148 / 1.5; check (std::abs (dB - 20 * std::log10 (fb)) < 0.35, "feedback " + num (fb * 100, 0) + "% changes each turn by dB " + num (dB, 2)); }
    }
    {   // The crescendo: as much as the feedback promises, right up to the landing.
        for (double fb : { 1.03, 1.08, 1.15, 1.2 }) { Settings q = s; q.part[0].a = 0; q.part[0].feedback = fb; const auto y = runOf (q, q.part[0], none); const double got = 20 * std::log10 (rms (y, 127000, 14000) / rms (y, 14000, 14000)), want = 20 * std::log10 (fb) * (127000 - 14000) / 48000 / 0.148; check (std::abs (got - want) < 0.12 * want + 1.5, "feedback " + num (fb * 100, 0) + "% swells by dB " + num (got) + ", promised " + num (want)); check (rms (y, 130000, 14000) > rms (y, 110000, 14000), "and is still growing as it lands"); }
    }
    {   // Nothing runs away or breaks, at any setting.
        Random r; double most = 0; bool sane = true; for (int k = 0; k < 60; ++k) { Machine m; m.prepare (48000); Turn t; for (int i = 0; i < 48000; ++i) { if (i % 6000 == 0) t = { (r.even() - 0.5) * 2000, 0.02 + r.even() * 0.98, r.even() * 1.2, 0.33 * std::pow (36, r.even()), 500 + r.even() * 15000 }; const double y = m.next (i < 24000 ? 0.2 * r.bell() : 0, t); sane = sane && std::isfinite (y); most = std::max (most, std::abs (y)); } } check (sane && most < 3, "sixty wild loops stay in bounds: " + num (most, 2));
        auto l = std::make_unique<Live>(); l->prepare (48000); Settings q; std::array<Turn, 2> t; for (auto& v : t) v.feedback = 1.2; std::vector<double> in (24000); for (auto& v : in) v = r.bell(); most = 0; for (int i = 0; i < 48000 * 6; ++i) most = std::max (most, std::abs (l->next (q, t, { true, true }, { &in, &in }))); check (most < 0.96, "a runaway howl is held at " + num (most, 2)); l->stop(); double left = 0; for (int i = 0; i < 48000; ++i) { const double y = l->next (q, t, { false, false }, { &in, &in }); if (i > 1500) left = std::max (left, std::abs (y)); } check (left == 0, "and Stop silences it");
    }
    {   // Every loop, on time. The user's own come out at the pitch asked for.
        Settings q; q.part[0] = {}; q.part[1] = {}; q.part[1].round = 1; q.part[1].shift = -50; q.part[1].feedback = 0.92; for (int i = 0; i < ours; ++i) { q.part[0].a = q.part[1].a = i; const auto y = stingOf (q, none); float top = 0; bool ok = ! y.empty(); for (float v : y) { ok = ok && std::isfinite (v); top = std::max (top, std::abs (v)); } check (ok && top > 0.3f && top <= 0.901f, std::string (loopName (i)) + ", peak " + num (top, 2)); }
        auto own = std::make_shared<Loop>(); own->rate = 44100; for (int i = 0; i < 44100; ++i) own->y.push_back ((float) (0.3 * std::sin (2 * pi * 311 * i / 44100.0) + 0.05 * std::sin (2 * pi * 622 * i / 44100.0))); own->root = strongest (*own); check (std::abs (own->root - 311) < 0.5, "a loop's own pitch is found: " + num (own->root, 2)); Shelf sh; sh[8] = own; q = s; q.part[0].a = 8; q.part[0].round = 1; const auto y = feedOf (q, q.part[0], sh, 24000); const double f = pitch (y, 48000, 0, 0.5, 300, 3000, false); check (std::abs (f - home) < 3, "and brought to the note: " + num (f)); q.aim = 0; const auto z = feedOf (q, q.part[0], sh, 24000); check (std::abs (pitch (z, 48000, 0, 0.5, 100, 3000, false) - 311) < 1, "or left alone without Aim");
    }
    {
        Settings q; q.part[0].b = 1; q.part[0].blend = 0.5; q.part[1] = q.part[0]; q.part[1].round = 1; double best = 1e9; std::vector<float> a, b; for (int i = 0; i < 3; ++i) { const auto t0 = std::chrono::steady_clock::now(); auto y = stingOf (q, none); best = std::min (best, std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count()); (i ? b : a) = y; } check (a == b, "the same twice"); check (best < 250, "a whole sting is made in ms " + num (best, 0));
    }
    std::printf ("\n%d failure(s)\n", failures); return failures != 0;
}
