// The approved trials, made by the engine. Usage: trial folder
#include "Sting.h"
#include <cstdio>
#include <string>
using namespace sting;
static void write (const std::string& f, const std::vector<float>& y)
{
    std::FILE* o = std::fopen (f.c_str(), "wb"); if (o == nullptr) return; const uint32_t n = (uint32_t) y.size() * 2, rate = 48000; const auto u = [&] (uint32_t v, int b) { std::fwrite (&v, 1, (size_t) b, o); }; std::fwrite ("RIFF", 1, 4, o); u (36 + n, 4); std::fwrite ("WAVEfmt ", 1, 8, o); u (16, 4); u (1, 2); u (1, 2); u (rate, 4); u (rate * 2, 4); u (2, 2); u (16, 2); std::fwrite ("data", 1, 4, o); u (n, 4); for (float v : y) { const int16_t s = (int16_t) std::lround (v * 32767); std::fwrite (&s, 2, 1, o); } std::fclose (o);
}
int main (int argc, char** argv)
{
    const std::string to = argc > 1 ? argv[1] : "."; Shelf none; Settings s; auto& scream = s.part[0]; auto& rise = s.part[1];
    scream.a = 0; rise = {}; rise.a = 0; rise.shift = 43; rise.feedback = 1; write (to + "/E5 noise, softened.wav", stingOf (s, none));
    scream.a = 1; scream.feed = 0.35; rise = {}; rise.a = 3; rise.b = 0; rise.blend = 0.35; rise.shift = -50; rise.feedback = 0.92; rise.round = 1; s.haze = 0.35; write (to + "/E8 low buzz.wav", stingOf (s, none));
    scream.a = 0; scream.b = 1; scream.blend = 0.5; scream.feed = 0.42; s.haze = 0.5; write (to + "/E9 noise and buzz.wav", stingOf (s, none)); return 0;
}
