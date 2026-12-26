#pragma once
#include "Machine.h"

namespace sting
{
/** One machine's settings. Only doubles, so that two can be compared whole. a and b are places on the shelf, -1 for none. */
struct Part { double on = 1, a = 0, b = -1, blend = 0, shift = -90.3, time = 0.148, feed = 0.42, feedback = 1.03, overload = 5, top = 7000, tune = 0, level = 1, round = 0; };
struct Settings { Part part[2]; double landing = 3, tail = 0.28, haze = 0.5, aim = 1, follow = 1, note = 83, rate = 48000, shelf = 0; };   // shelf: counts its changes
inline bool same (const Settings& a, const Settings& b) { static_assert (sizeof (Settings) == sizeof (double) * 34); const auto* p = reinterpret_cast<const double*> (&a); const auto* q = reinterpret_cast<const double*> (&b); return std::equal (p, p + 34, q); }

/** Where a machine's loops start and how far each turn takes them, so that it lands on the note. */
struct Path { double start, shift, wide; };
inline Path pathOf (const Settings& s, const Part& p)
{
    const double f = hertz (s.note), wide = s.follow > 0.5 ? f / home : 1, turns = s.landing / p.time; double shift = p.shift * wide; if (p.round > 0.5) return { f, shift, wide };
    double start = f - shift * turns; if (start < 40 || start > 12000) { start = std::clamp (start, 40.0, 12000.0); shift = (f - start) / turns; } return { start, shift, wide };     // eased, so that it still lands
}
inline Turn turnOf (const Part& p, double shift) { return { shift, p.time, p.feedback, 2 * std::pow (6.0, (p.overload - 5) / 5), p.top }; }

/** How much louder the landing is than the start, in dB. Turned round, it is the dying away that becomes the swell. */
inline double swellOf (const Settings& s, const Part& p) { return (p.round > 0.5 ? -20 : 20) * std::log10 (std::max (0.01, p.feedback)) * s.landing / p.time; }

/** What is fed in: both loops, blended, for n samples. Without Aim they go in at their own pitch. */
inline std::vector<double> feedOf (const Settings& s, const Part& p, const Shelf& shelf, int n)
{
    const auto path = pathOf (s, p); const double tune = std::pow (2.0, p.tune / 12);
    const auto one = [&] (int i) -> std::vector<double>
    {
        if (i < 0 || i >= places) return std::vector<double> ((size_t) n, 0.0); if (i < ours) { static const double own[] = { 1000, 1000, 1000, home, 800, 440, 900, 1500 }; const auto y = ourLoop (i, (s.aim > 0.5 ? path.start : own[i]) * tune, path.wide, s.rate); std::vector<double> z ((size_t) n); for (int k = 0; k < n; ++k) z[(size_t) k] = y[(size_t) k % y.size()]; return z; }
        const auto& l = shelf[(size_t) i]; return l == nullptr ? std::vector<double> ((size_t) n, 0.0) : atSpeed (*l, (s.aim > 0.5 ? path.start / std::max (20.0, l->root) : 1) * tune, n, s.rate);
    };
    auto y = one ((int) p.a); if (p.b >= 0 && p.blend > 0) { const auto z = one ((int) p.b); const double a = std::cos (p.blend * pi / 2), b = std::sin (p.blend * pi / 2); for (int i = 0; i < n; ++i) y[(size_t) i] = a * y[(size_t) i] + b * z[(size_t) i]; } return y;
}

/** The loudest half second. */
inline double loudest (const std::vector<double>& y, double rate) { const size_t w = std::min (y.size(), (size_t) (rate / 2)); double e = 0, most = 0; for (size_t i = 0; i < y.size(); ++i) { e += y[i] * y[i]; if (i >= w) e -= y[i - w] * y[i - w]; most = std::max (most, e); } return w == 0 ? 0 : std::sqrt (most / (double) w); }

/** One machine's whole tape, with the landing at s.landing. */
inline std::vector<double> runOf (const Settings& s, const Part& p, const Shelf& shelf)
{
    const int feed = std::max (16, (int) (p.feed * s.rate)), land = (int) (s.landing * s.rate); auto in = feedOf (s, p, shelf, feed); const int a = std::min (feed / 2, (int) (0.004 * s.rate)), r = feed * 6 / 10;
    // A loop that grows is fed quietly, so that it is still growing when it lands and not already at the tape's limit.
    const double grown = std::pow (p.feedback, s.landing / p.time), quiet = std::clamp (1.4 / std::max (1.0, grown), 0.002, 1.0); for (auto& v : in) v *= quiet;
    for (int i = 0; i < a; ++i) in[(size_t) i] *= (double) i / a; for (int i = 0; i < r; ++i) in[(size_t) (feed - 1 - i)] *= (double) i / r;
    const bool round = p.round > 0.5; const int n = land + (round ? feed : (int) (std::min (6 * s.tail, 12.0) * s.rate)); if (round) std::reverse (in.begin(), in.end());
    Machine m; m.prepare (s.rate); const auto t = turnOf (p, pathOf (s, p).shift); std::vector<double> y ((size_t) n); for (int i = 0; i < n; ++i) y[(size_t) i] = m.next (i < feed ? in[(size_t) i] : 0, t); if (round) std::reverse (y.begin(), y.end());
    const double fall = std::exp (-1 / (s.tail * s.rate)); double g = 1; for (int i = land; i < n; ++i) y[(size_t) i] *= g *= fall; const int soft = std::min (n / 4, (int) (0.004 * s.rate)); for (int i = 0; i < soft; ++i) { y[(size_t) i] *= (double) i / soft; y[(size_t) (n - 1 - i)] *= (double) i / soft; }
    if (const double e = loudest (y, s.rate); e > 1e-6) for (auto& v : y) v *= 0.14 * p.level / e; return y;
}

/** The whole sting, as a finished tape. */
inline std::vector<float> stingOf (const Settings& s, const Shelf& shelf)
{
    std::vector<double> y; for (auto& p : s.part) if (p.on > 0.5 && p.level > 0) { const auto z = runOf (s, p, shelf); if (z.size() > y.size()) y.resize (z.size(), 0.0); for (size_t i = 0; i < z.size(); ++i) y[i] += z[i]; }
    if (y.empty()) return {}; const double e = loudest (y, s.rate); if (e < 1e-6) return {};
    if (s.haze > 0)
    {
        Plate plate; plate.prepare (s.rate); y.resize (y.size() + (size_t) (2.5 * s.rate), 0.0); std::vector<double> wet (y.size()); Random r; r.s = 77; OnePole thin; thin.at (600, s.rate); const int burst = (int) (0.15 * s.rate);
        double early = 0; const size_t some = std::min (y.size(), (size_t) (0.3 * s.rate)); for (size_t i = 0; i < some; ++i) early += y[i] * y[i]; const double hiss = 1.2 * std::min (e, 2 * std::sqrt (early / (double) std::max ((size_t) 1, some)));      // no louder than the start deserves
        for (size_t i = 0; i < y.size(); ++i) wet[i] = plate.next (y[i] + (i < (size_t) burst ? hiss * thin.high (r.bell()) * (1 - (double) i / burst) : 0)); const double w = loudest (wet, s.rate); if (w > 1e-9) for (size_t i = 0; i < y.size(); ++i) y[i] += wet[i] * s.haze * e / w;
    }
    double top = 0; for (double v : y) top = std::max (top, std::abs (v)); const double g = top > 0.9 ? 0.9 / top : 1; std::vector<float> o (y.size()); for (size_t i = 0; i < y.size(); ++i) o[i] = (float) (y[i] * g);
    size_t n = o.size(); while (n > 1 && std::abs (o[n - 1]) < 0.0002f) --n; o.resize (n); const size_t f = std::min (n, (size_t) (0.02 * s.rate)); for (size_t i = 0; i < f; ++i) o[n - 1 - i] *= (float) i / (float) f; return o;
}

/** Both machines running live, for hands on. */
class Live
{
public:
    void prepare (double r) { rate = r; for (auto& m : machine) m.prepare (r); plate.prepare (r); gate = {}; hold = {}; at = {}; edge = towards (0.006, r); stopping = 0; }
    void stop() { stopping = (int) (0.03 * rate); }
    double next (const Settings& s, const std::array<Turn, 2>& t, const std::array<bool, 2>& fed, const std::array<const std::vector<double>*, 2>& loop)
    {
        double y = 0; for (size_t i = 0; i < 2; ++i)
        {
            const bool can = loop[i] != nullptr && ! loop[i]->empty(); gate[i] += edge * ((fed[i] && can ? 1.0 : 0.0) - gate[i]); double x = 0; if (can && gate[i] > 1e-5) { x = gate[i] * (*loop[i])[at[i] % loop[i]->size()]; ++at[i]; } else at[i] = 0;
            hold[i] += edge * ((s.part[i].on > 0.5 ? s.part[i].level : 0) - hold[i]); y += hold[i] * machine[i].next (0.6 * x, t[i]);
        }
        const double wet = plate.next (y); y = 0.6 * (y + 0.35 * s.haze * wet); if (stopping > 0) { y *= stopping / (0.03 * rate); if (--stopping == 0) { for (auto& m : machine) m.clear(); plate.prepare (rate); gate = {}; } }
        const double a = std::abs (y); return a < 0.6 ? y : std::copysign (0.6 + 0.35 * std::tanh ((a - 0.6) / 0.35), y);
    }
    double loud (size_t i) const { return machine[i].loud(); }
private: std::array<Machine, 2> machine; Plate plate; std::array<double, 2> gate {}, hold {}; std::array<size_t, 2> at {}; double rate = 48000, edge = 0; int stopping = 0;
};
}
