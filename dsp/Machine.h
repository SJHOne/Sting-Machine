#pragma once
#include "Loops.h"
#include "Treatment.h"

namespace sting
{
/** Two chains of all-pass filters whose outputs stay a quarter turn apart, from 15 c/s up. The poles are the published ones for an analogue
    frequency shifter's dome filter, so its slight smearing of low sounds is the real one's too. */
struct Dome
{
    std::array<double, 12> c {}, x {}, y {};
    void prepare (double rate) { const double p[] = { 0.3609, 2.7412, 11.1573, 44.7581, 179.6242, 798.4578, 1.2524, 5.5671, 22.3423, 89.6271, 364.7914, 2770.1114 }; for (size_t i = 0; i < 12; ++i) { const double a = 2 * pi * p[i] * 15 / (2 * rate); c[i] = -(1 - a) / (1 + a); } clear(); }
    void clear() { x.fill (0); y.fill (0); }
    double chain (double v, size_t from) { for (size_t i = from; i < from + 6; ++i) { const double o = c[i] * (v - y[i]) + x[i]; x[i] = v; y[i] = o; v = o; } return v; }
};
/** What a turn round the loop does. */
struct Turn { double shift = -90.3, seconds = 0.148, feedback = 1.03, drive = 2, top = 7000; };

/** The loop: record head, tape, playback head, frequency shifter, overload, and back to the record head. */
class Machine
{
public:
    static constexpr double longest = 1.0;
    void prepare (double r) { rate = r; line.assign ((size_t) (longest * r) + 16, 0.0); dome.prepare (r); ease = towards (0.05, r); quick = towards (0.012, r); lag = 0.00016 * r; clear(); }
    void clear() { std::fill (line.begin(), line.end(), 0.0); dome.clear(); at = 0; back = 0; phase = 0; in = out = 0; low.y = high.y = 0; shift = 0; fresh = true; top = 0; }
    double next (double x, const Turn& t)
    {
        const double want = std::clamp (t.seconds, 0.02, longest) * rate - lag; if (fresh) { back = want; shift = t.shift; fresh = false; } back += ease * (want - back); if (std::abs (want - back) < 0.01) back = want; shift += ease * (t.shift - shift);
        if (top != t.top) { top = t.top; high.at (top, rate); low.at (45, rate); }
        const double v = read(); phase += shift / rate; phase -= std::floor (phase);
        const double a = dome.chain (v, 0), b = dome.chain (v, 6), w = 2 * pi * phase; double y = a * std::cos (w) + b * std::sin (w);
        y = high.low (low.high (std::tanh (y * t.drive) / t.drive));
        // The howl holds itself: what the turn has lost is made up, so that feedback means what it says. It never grows past the tape's limit.
        in += quick * (v * v - in); out += quick * (y * y - out); const double was = std::sqrt (in), is = std::sqrt (out), aim = std::min (was * t.feedback, 0.35);
        y *= was < 1e-5 ? 0.5 * std::min (1.0, t.feedback) : std::clamp (aim / std::max (is, 1e-7), 0.0, 2.0); y = std::clamp (y, -1.5, 1.5);
        const double sum = x + y; line[at] = sum; if (++at >= line.size()) at = 0; return sum;
    }
    double loud() const { return std::sqrt (in); }
private:
    double read() const
    {
        const double n = (double) line.size(); double p = (double) at - back; if (p < 0) p += n; const auto i = (size_t) p; const double f = p - (double) i; const size_t s = line.size(); const double b = line[i % s]; if (f < 1e-6) return b;
        const double a = line[(i + s - 1) % s], c = line[(i + 1) % s], d = line[(i + 2) % s]; return b + 0.5 * f * (c - a + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a)));
    }
    std::vector<double> line; size_t at = 0; Dome dome; OnePole low, high; double rate = 48000, back = 0, shift = 0, phase = 0, ease = 0, quick = 0, in = 0, out = 0, lag = 0, top = 0; bool fresh = true;
};
}
