#include "Processor.h"
#include "Editor.h"
using namespace juce;

const char* StingProcessor::id (int part, const char* what)
{
    static const auto all = [] { std::map<std::pair<int, std::string>, std::string> m; for (const char* w : { "on", "a", "b", "blend", "shift", "time", "feed", "feedback", "overload", "top", "tune", "level", "round" }) for (int p : { 0, 1 }) m[{ p, w }] = std::string (p == 0 ? "s_" : "r_") + w; return m; }();
    return all.at ({ part, what }).c_str();
}
static const double beatsOf[] = { 0, 1, 2, 3, 4, 6, 8, 12, 16 };
static AudioProcessorValueTreeState::ParameterLayout makeParameters()
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    auto number = [&] (const char* id, const String& name, float lo, float hi, float def, const char* unit, int places, float middle = 0)
    {
        NormalisableRange<float> range (lo, hi); if (middle > 0) range.setSkewForCentre (middle);
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID (id, 1), name, range, def, AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction ([places] (float v, int) { return places > 0 ? String (v, places) : String (roundToInt (v)); })));
    };
    auto toggle = [&] (const char* id, const String& name, bool on) { layout.add (std::make_unique<AudioParameterBool> (ParameterID (id, 1), name, on)); };
    auto choice = [&] (const char* id, const String& name, StringArray of, int def) { layout.add (std::make_unique<AudioParameterChoice> (ParameterID (id, 1), name, of, def)); };
    StringArray loops; for (int i = 0; i < sting::ours; ++i) loops.add (sting::loopName (i)); for (int i = 1; i <= sting::places - sting::ours; ++i) loops.add ("Own loop " + String (i)); StringArray second (loops); second.insert (0, "None");
    choice ("mode", "Playing", { "Sting", "Hands on" }, 0);
    for (int p : { 0, 1 })
    {
        const String n = p == 0 ? "Scream " : "Rise "; const auto id = [p] (const char* w) { return StingProcessor::id (p, w); };
        toggle (id ("on"), n + "On", true); choice (id ("a"), n + "Loop A", loops, p == 0 ? 0 : 3); choice (id ("b"), n + "Loop B", second, p == 0 ? 2 : 1); number (id ("blend"), n + "Blend", 0, 10, p == 0 ? 5 : 3.5f, "", 1);
        number (id ("shift"), n + "Shift", -400, 400, p == 0 ? -90.3f : -50, "c/s", 1); number (id ("time"), n + "Loop Time", 20, 800, 148, "ms", 0, 200); number (id ("feed"), n + "Feed", 20, 2000, 420, "ms", 0, 400); number (id ("feedback"), n + "Feedback", 0, 120, p == 0 ? 103.0f : 92.0f, "%", 0, 90);
        number (id ("overload"), n + "Overload", 0, 10, 5, "", 1); number (id ("top"), n + "Tone", 500, 16000, 7000, "c/s", 0, 4000); number (id ("tune"), n + "Tune", -24, 24, 0, "semitones", 1); number (id ("level"), n + "Level", 0, 10, 7, "", 1); toggle (id ("round"), n + "Turn Round", p == 1);
    }
    number ("landing", "Landing", 0.3f, 10, 3, "s", 2, 3); choice ("beats", "Landing Beats", { "Free", "1 beat", "2 beats", "3 beats", "4 beats", "6 beats", "8 beats", "12 beats", "16 beats" }, 0); number ("tail", "Tail", 20, 4000, 280, "ms", 0, 400); number ("haze", "Haze", 0, 10, 5, "", 1);
    toggle ("aim", "Aim", true); toggle ("follow", "Shift Follows The Key", true); toggle ("cut", "Cut At Release", false); number ("output", "Output", -24, 12, 0, "dB", 1);
    return layout;
}
StingProcessor::StingProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo())), Thread ("Sting maker"), state (*this, nullptr, "StingMachine", makeParameters()), recent ((size_t) (longest * 48000))
{
    const char* w[] = { "on", "a", "b", "blend", "shift", "time", "feed", "feedback", "overload", "top", "tune", "level", "round" }; for (int i : { 0, 1 }) for (size_t k = 0; k < 13; ++k) knob[(size_t) i][k] = state.getRawParameterValue (id (i, w[k]));
    startThread (Thread::Priority::normal); }
StingProcessor::~StingProcessor() { stopThread (4000); }
bool StingProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto& s = l.getMainOutputChannelSet(); return l.inputBuses.isEmpty() && (s == AudioChannelSet::mono() || s == AudioChannelSet::stereo()); }
void StingProcessor::prepareToPlay (double sampleRate, int)
{
    rate = sampleRate; live.prepare (sampleRate); for (auto& v : voices) v = {}; single = {}; keysHeld = {}; keysDown = 0; wheel = 1; liveTape.reset(); askedPlay = askedStop = false; askedLoop = -1; recentAt = recentFull = 0;
    if (recent.size() != (size_t) (longest * sampleRate)) recent = std::vector<std::atomic<float>> ((size_t) (longest * sampleRate)); notify();
}

sting::Settings StingProcessor::settings (int note) const
{
    sting::Settings s; for (int i : { 0, 1 }) { auto& p = s.part[i]; const auto v = [&] (size_t k) { return (double) knob[(size_t) i][k]->load(); }; p.on = v (0) > 0.5; p.a = v (1); p.b = v (2) - 1; p.blend = v (3) / 10; p.shift = v (4); p.time = v (5) / 1000; p.feed = v (6) / 1000; p.feedback = v (7) / 100; p.overload = v (8); p.top = v (9); p.tune = v (10); p.level = v (11) <= 0 ? 0 : std::pow (10, (v (11) - 7) * 0.15); p.round = v (12) > 0.5; }
    const int b = (int) value ("beats"); s.landing = b == 0 ? value ("landing") : jlimit (0.3, 10.0, beatsOf[b] * 60 / tempo); s.tail = value ("tail") / 1000; s.haze = value ("haze") / 10; s.aim = value ("aim") > 0.5f; s.follow = value ("follow") > 0.5f; s.note = note; s.rate = rate; s.shelf = shelfCount.load(); return s;
}
std::shared_ptr<const Tape> StingProcessor::make (const sting::Settings& s, bool forLive) const
{
    auto t = std::make_shared<Tape>(); t->made = s; t->live = forLive; const auto loops = shelfNow();
    if (forLive) for (int i : { 0, 1 })
    {   // Long enough for the longest of the loops to go round whole.
        auto p = s.part[i]; p.round = 0; double sec = 0.5; for (double k : { p.a, p.b }) if (k >= sting::ours && loops[(size_t) k] != nullptr) sec = jmax (sec, jmin (4.0, ((double) loops[(size_t) k]->y.size() - loops[(size_t) k]->start) / loops[(size_t) k]->rate));
        t->feed[i] = sting::feedOf (s, p, loops, (int) (sec * s.rate));
    }
    else t->y = sting::stingOf (s, loops);
    return t;
}
std::shared_ptr<const Tape> StingProcessor::find (const sting::Settings& s, bool forLive) { for (auto& t : tapes) if (t->live == forLive && sting::same (t->made, s)) return t; return {}; }
void StingProcessor::store (std::shared_ptr<const Tape> t)
{
    std::vector<std::shared_ptr<const Tape>> dropped; { const SpinLock::ScopedLockType l (tapesLock); if (find (t->made, t->live) != nullptr) return; tapes.push_back (std::move (t)); for (size_t i = 0; tapes.size() > 16 && i + 2 < tapes.size();) if (tapes[i].use_count() == 1) { dropped.push_back (std::move (tapes[i])); tapes.erase (tapes.begin() + (long) i); } else ++i; } ++made;
}
bool StingProcessor::want (const sting::Settings& s, bool forLive) { { const SpinLock::ScopedTryLockType l (wantLock); if (! l.isLocked()) return false; wants[(size_t) nextWant] = { s, forLive, true }; nextWant = (nextWant + 1) % (int) wants.size(); } notify(); return true; }
void StingProcessor::run()
{
    while (! threadShouldExit())
    {   // First what a key is waiting for, then the last key with the present settings, so that it is ready before it is asked for.
        bool did = false; for (;;) { Want w; { const SpinLock::ScopedLockType l (wantLock); for (size_t k = 0; k < wants.size(); ++k) if (auto& x = wants[((size_t) nextWant + k) % wants.size()]; x.open) { w = x; x.open = false; break; } } if (! w.open || threadShouldExit()) break; bool have; { const SpinLock::ScopedLockType l (tapesLock); have = find (w.s, w.live) != nullptr; } if (! have) store (make (w.s, w.live)); did = true; }
        const auto s = settings (lastNote); const bool forLive = value ("mode") > 0.5f; bool have; { const SpinLock::ScopedLockType l (tapesLock); have = find (s, forLive) != nullptr; } if (! have) { store (make (s, forLive)); did = true; }
        if (! did) wait (30);
    }
}
void StingProcessor::start (int note, double gain)
{
    Voice* v = nullptr; for (auto& x : voices) if (! x.on) { v = &x; break; } if (v == nullptr) { v = &voices[0]; for (auto& x : voices) if (x.at > v->at) v = &x; }
    v->on = true; v->falling = v->asked = false; v->note = note; v->at = 0; v->gain = gain; v->in = 0; v->out = 1; v->tape = nullptr; v->s = settings (note);
    // An export waits for its tape. Live, the voice keeps its place and joins in as soon as the tape is ready, so it still lands on time.
    if (isNonRealtime()) { { const SpinLock::ScopedLockType l (tapesLock); v->tape = find (v->s, false); } if (v->tape == nullptr) { v->tape = make (v->s, false); store (v->tape); } v->in = 1; }
    else { { const SpinLock::ScopedTryLockType l (tapesLock); if (l.isLocked()) v->tape = find (v->s, false); } if (v->tape == nullptr) v->asked = want (v->s, false); else v->in = 1; }
}
void StingProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& messages)
{
    ScopedNoDenormals noDenormals; const int total = buffer.getNumSamples(); if (total == 0) return; const bool hands = value ("mode") > 0.5f;
    if (auto* h = getPlayHead()) if (const auto p = h->getPosition()) if (const auto b = p->getBpm()) if (*b > 1) tempo = *b;
    if (hands != wasLive) { live.stop(); keysDown = 0; wasLive = hands; } if (askedStop.exchange (false) || stopLive) { live.stop(); for (auto& v : voices) v.falling = true; single.falling = true; stopLive = false; keysDown = 0; }
    if (askedPlay.exchange (false) && ! hands) start (lastNote, 0.9);
    if (const int k = askedLoop.exchange (-1); k >= 0) { single = {}; single.s = settings (lastNote); auto& s = single.s; s.part[1].on = 0; s.part[0] = {}; s.part[0].a = k; s.aim = 0; single.note = k; single.on = true; }
    auto s = settings (lastNote); std::array<sting::Turn, 2> turn; for (size_t i = 0; i < 2; ++i) { auto p = s.part[i]; p.round = 0; turn[i] = sting::turnOf (p, p.shift * (s.follow > 0.5 ? sting::hertz (s.note) / sting::home : 1)); }
    if (hands) { if (isNonRealtime()) { std::shared_ptr<const Tape> t; { const SpinLock::ScopedLockType l (tapesLock); t = find (s, true); } if (t == nullptr) { t = make (s, true); store (t); } liveTape = t; } else { const SpinLock::ScopedTryLockType l (tapesLock); if (l.isLocked()) if (auto t = find (s, true)) liveTape = t; } }
    for (auto& v : voices) if (v.on && v.tape == nullptr) { const SpinLock::ScopedTryLockType l (tapesLock); if (l.isLocked()) v.tape = find (v.s, false); if (v.tape == nullptr && ! v.asked) v.asked = want (v.s, false); }
    if (single.on && single.tape == nullptr) { const SpinLock::ScopedTryLockType l (tapesLock); if (l.isLocked()) single.tape = find (single.s, true); if (single.tape == nullptr && ! single.asked) single.asked = want (single.s, true); }
    const double r = rate, rise = 1 / (0.004 * r), fall = 1 / (0.03 * r); const float out = Decibels::decibelsToGain (value ("output")); auto* y = buffer.getWritePointer (0); auto next = messages.begin(); float peak = 0; const bool cut = value ("cut") > 0.5f; int at = recentAt; const int ring = (int) recent.size();
    for (int i = 0; i < total; ++i)
    {
        for (; next != messages.end() && (*next).samplePosition <= i; ++next)
        {
            const auto m = (*next).getMessage();
            if (m.isNoteOn()) { lastNote = m.getNoteNumber(); if (hands) { ++keysDown; s.note = lastNote; } else start (lastNote, 0.25 + 0.75 * m.getFloatVelocity()); }
            else if (m.isNoteOff()) { if (hands) keysDown = jmax (0, keysDown - 1); else if (cut) for (auto& v : voices) if (v.on && v.note == m.getNoteNumber()) v.falling = true; }
            else if (m.isPitchWheel()) wheel = std::pow (2.0, (m.getPitchWheelValue() - 8192) / 8192.0 / 6); else if (m.isAllNotesOff() || m.isAllSoundOff()) { for (auto& v : voices) v.falling = true; keysDown = 0; if (hands) live.stop(); }
        }
        double sum = 0; for (auto& v : voices) if (v.on)
        {
            const double p = v.at; v.at += wheel; if (v.falling) { v.out -= fall; if (v.out <= 0) { v.on = false; continue; } } if (v.tape == nullptr) { if (p > 5 * r) v.on = false; continue; }
            const auto& t = v.tape->y; const auto k = (size_t) p; if (k + 1 >= t.size()) { v.on = false; continue; } const double f = p - (double) k; v.in = jmin (1.0, v.in + rise); sum += v.gain * v.in * v.out * (t[k] + f * (t[k + 1] - t[k]));
        }
        if (single.on && single.tape != nullptr) { const auto& t = single.tape->feed[0]; if (single.falling && (single.out -= fall) <= 0) single.on = false; else if (single.at >= (double) t.size()) single.on = false; else sum += 1.2 * single.out * jmin (1.0, ((double) t.size() - single.at) * rise) * t[(size_t) single.at++]; }
        if (hands || live.loud (0) > 1e-6 || live.loud (1) > 1e-6) { const bool k = hands && keysDown > 0; const Tape* t = liveTape.get(); sum += live.next (s, turn, { hands && (k || held[0]), hands && (k || held[1]) }, { t != nullptr ? &t->feed[0] : nullptr, t != nullptr ? &t->feed[1] : nullptr }); }
        const double a = std::abs (sum); y[i] = out * (float) (a < 0.8 ? sum : std::copysign (0.8 + 0.18 * std::tanh ((a - 0.8) / 0.18), sum)); peak = jmax (peak, std::abs (y[i])); recent[(size_t) at].store ((float) sum, std::memory_order_relaxed); if (++at >= ring) at = 0;
    }
    recentAt = at; recentFull = jmin (ring, recentFull + total); messages.clear(); for (int ch = 1; ch < buffer.getNumChannels(); ++ch) buffer.copyFrom (ch, 0, buffer, 0, 0, total);
    level = peak; for (size_t i = 0; i < 2; ++i) loud[i] = (float) live.loud (i); const Voice* newest = nullptr; for (auto& v : voices) if (v.on && (newest == nullptr || v.at < newest->at)) newest = &v; heardAt = newest != nullptr ? (float) (newest->at / r) : -1.0f;
}

// The shelf.
String StingProcessor::nameOf (int i) const { return i < sting::ours ? String (sting::loopName (i)) : names[(size_t) i]; }
int StingProcessor::firstEmpty() const { for (int i = sting::ours; i < sting::places; ++i) if (! filled (i)) return i; return -1; }
void StingProcessor::take (std::vector<float> y, double r, const String& name, int i)
{
    if (i < sting::ours || i >= sting::places || y.size() < 256) return; if (y.size() > (size_t) (longest * r)) y.resize ((size_t) (longest * r)); float top = 0; for (float& v : y) { if (! std::isfinite (v)) v = 0; top = jmax (top, std::abs (v)); } if (top < 1e-5f) return; for (float& v : y) v *= 0.9f / top;
    auto l = std::make_shared<sting::Loop>(); l->y = std::move (y); l->rate = r; while (l->start < (int) l->y.size() - 256 && std::abs (l->y[(size_t) l->start]) < 0.02f) ++l->start; l->root = sting::strongest (*l); { const ScopedLock k (shelfLock); shelf[(size_t) i] = l; } names[(size_t) i] = name.isEmpty() ? "Loop" : name.substring (0, 40); changed();
}
bool StingProcessor::takeFile (const File& f, int i)
{
    AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<AudioFormatReader> in (m.createReaderFor (f)); if (in == nullptr || in->sampleRate < 4000 || in->lengthInSamples < 256 || i < sting::ours) return false;
    const int n = (int) jmin (in->lengthInSamples, (int64) (in->sampleRate * longest)); AudioBuffer<float> b (jmin (2, (int) in->numChannels), n); if (! in->read (&b, 0, n, 0, true, true)) return false; std::vector<float> y ((size_t) n); for (int c = 0; c < b.getNumChannels(); ++c) for (int k = 0; k < n; ++k) y[(size_t) k] += b.getSample (c, k) / (float) b.getNumChannels();
    const int was = changes; take (std::move (y), in->sampleRate, f.getFileNameWithoutExtension(), i); return changes != was;
}
void StingProcessor::clear (int i) { if (i < sting::ours || i >= sting::places) return; { const ScopedLock k (shelfLock); shelf[(size_t) i] = nullptr; } names[(size_t) i] = {}; changed(); }
void StingProcessor::startAt (int i, double where) { const auto l = shelfNow()[(size_t) i]; if (l == nullptr) return; auto n = std::make_shared<sting::Loop> (*l); n->start = jlimit (0, jmax (0, (int) n->y.size() - 256), (int) (where * (double) n->y.size())); n->root = sting::strongest (*n); { const ScopedLock k (shelfLock); shelf[(size_t) i] = n; } changed(); }
double StingProcessor::startOf (int i) const { const auto l = shelfNow()[(size_t) i]; return l == nullptr ? 0 : (double) l->start / (double) l->y.size(); }
double StingProcessor::secondsOf (int i) const { const auto l = shelfNow()[(size_t) i]; return l == nullptr ? 0.5 : (double) l->y.size() / l->rate; }
int StingProcessor::keepAsLoop()
{
    const int i = firstEmpty(); if (i < 0) return -1; const double r = rate; auto y = present (r); const int was = changes; int count = 1; for (int k = sting::ours; k < sting::places; ++k) if (names[(size_t) k].startsWith ("Kept ")) count = jmax (count, names[(size_t) k].substring (5).getIntValue() + 1); take (std::move (y), r, "Kept " + String (count), i); return changes != was ? i : -1;
}
std::vector<float> StingProcessor::present (double r) const
{
    if (value ("mode") < 0.5f) { auto s = settings (lastNote); s.rate = r; return sting::stingOf (s, shelfNow()); }
    std::vector<float> y; const int n = recentFull, size = (int) recent.size(), from = recentAt; for (int k = 0; k < n; ++k) y.push_back (recent[(size_t) ((from - n + k + size) % size)].load (std::memory_order_relaxed)); size_t a = 0; while (a < y.size() && std::abs (y[a]) < 0.003f) ++a; y.erase (y.begin(), y.begin() + (long) a); while (! y.empty() && std::abs (y.back()) < 0.003f) y.pop_back();
    const size_t f = jmin (y.size() / 2, (size_t) (0.005 * r)); for (size_t k = 0; k < f; ++k) { y[k] *= (float) k / (float) f; y[y.size() - 1 - k] *= (float) k / (float) f; } return y;
}
bool StingProcessor::writeWav (const File& f) const
{
    const double r = value ("mode") > 0.5f ? rate.load() : 48000; auto y = present (r); if (y.empty() || ! f.getParentDirectory().createDirectory() || ! f.deleteFile()) return false; const float g = Decibels::decibelsToGain (value ("output")); for (float& v : y) { v *= g; if (std::abs (v) > 0.8f) v = std::copysign (0.8f + 0.18f * std::tanh ((std::abs (v) - 0.8f) / 0.18f), v); }
    std::unique_ptr<OutputStream> out = f.createOutputStream(); if (out == nullptr) return false; WavAudioFormat wav; auto w = wav.createWriterFor (out, AudioFormatWriterOptions().withSampleRate (r).withNumChannels (1).withBitsPerSample (24)); if (w == nullptr) return false; const float* const d[] = { y.data() }; return w->writeFromFloatArrays (d, 1, (int) y.size());
}

// Cards.
bool StingProcessor::kept (int i) const { return isPositiveAndBelow (i, (int) stores) && card[(size_t) i].isValid(); }
void StingProcessor::keep (int i)
{
    if (! isPositiveAndBelow (i, (int) stores)) return; ValueTree t ("CARD"); t.setProperty ("place", i, nullptr); t.setProperty ("note", lastNote.load(), nullptr);
    for (auto* raw : getParameters()) if (auto* p = dynamic_cast<RangedAudioParameter*> (raw)) if (p->getParameterID() != "output") t.setProperty ("p_" + p->getParameterID(), p->convertFrom0to1 (p->getValue()), nullptr); card[(size_t) i] = t; ++changes;
}
void StingProcessor::recall (int i)
{
    if (! kept (i)) return; const auto t = card[(size_t) i]; lastNote = jlimit (0, 127, (int) t["note"]);
    for (auto* raw : getParameters()) if (auto* p = dynamic_cast<RangedAudioParameter*> (raw)) if (const Identifier name ("p_" + p->getParameterID()); t.hasProperty (name)) if (const float v = p->convertTo0to1 ((float) t[name]); std::abs (v - p->getValue()) > 1e-6f) { p->beginChangeGesture(); p->setValueNotifyingHost (v); p->endChangeGesture(); }
}
void StingProcessor::forget (int i) { if (kept (i)) { card[(size_t) i] = {}; ++changes; } }
float StingProcessor::stored (int i, const char* name) const { return kept (i) ? (float) card[(size_t) i].getProperty (Identifier ("p_" + String (name)), 0.0f) : 0; }
int StingProcessor::storedNote (int i) const { return kept (i) ? (int) card[(size_t) i]["note"] : 0; }
String StingProcessor::describe (int i) const
{
    if (! kept (i)) return "Empty"; StringArray s; for (int p : { 0, 1 }) if (stored (i, id (p, "on")) > 0.5f) { const auto name = [&] (int k) { return filled (k) ? nameOf (k) : "own loop " + String (k - sting::ours + 1) + " (gone)"; }; const int a = jlimit (0, sting::places - 1, roundToInt (stored (i, id (p, "a")))), b = jlimit (0, sting::places, roundToInt (stored (i, id (p, "b")))) - 1; s.add ((p == 0 ? "Scream: " : "Rise: ") + name (a) + (b >= 0 && stored (i, id (p, "blend")) > 0.05f ? " and " + name (b) : String())); } return s.isEmpty() ? "Both machines off" : s.joinIntoString (". ");
}
std::vector<float> StingProcessor::outline (int i, int steps) const
{
    std::vector<float> o ((size_t) steps, 0.0f); const auto l = shelfNow()[(size_t) i]; std::vector<double> mine; if (i < sting::ours) mine = sting::ourLoop (i, 400, 0.5, 12000); else if (l == nullptr) return o; const size_t n = i < sting::ours ? mine.size() : l->y.size();
    for (int k = 0; k < steps; ++k) for (size_t j = n * (size_t) k / (size_t) steps; j < n * (size_t) (k + 1) / (size_t) steps; ++j) o[(size_t) k] = jmax (o[(size_t) k], std::abs (i < sting::ours ? (float) mine[j] : l->y[j])); float top = 1e-6f; for (float v : o) top = jmax (top, v); for (float& v : o) v /= top; return o;
}

// Saving. The user's loops go inside the song, as FLAC.
void StingProcessor::getStateInformation (MemoryBlock& block)
{
    auto t = state.copyState(); t.setProperty ("lastnote", lastNote.load(), nullptr); const auto loops = shelfNow();
    for (int i = sting::ours; i < sting::places; ++i) if (const auto& l = loops[(size_t) i]; l != nullptr)
    {
        MemoryBlock b; { std::unique_ptr<OutputStream> o = std::make_unique<MemoryOutputStream> (b, false); FlacAudioFormat flac; auto w = flac.createWriterFor (o, AudioFormatWriterOptions().withSampleRate (l->rate).withNumChannels (1).withBitsPerSample (16)); if (w == nullptr) continue; const float* const d[] = { l->y.data() }; w->writeFromFloatArrays (d, 1, (int) l->y.size()); }
        ValueTree c ("LOOP"); c.setProperty ("place", i, nullptr); c.setProperty ("name", names[(size_t) i], nullptr); c.setProperty ("start", l->start, nullptr); c.setProperty ("sound", b.toBase64Encoding(), nullptr); t.appendChild (c, nullptr);
    }
    for (auto& c : card) if (c.isValid()) t.appendChild (c.createCopy(), nullptr);
    if (auto xml = t.createXml()) copyXmlToBinary (*xml, block);
}
void StingProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size); if (xml == nullptr || ! xml->hasTagName (state.state.getType())) return; auto t = ValueTree::fromXml (*xml); sting::Shelf loops; std::array<String, sting::places> called; for (auto& c : card) c = {};
    for (int k = t.getNumChildren(); --k >= 0;) if (auto c = t.getChild (k); c.hasType ("CARD")) { t.removeChild (k, nullptr); if (const int i = c["place"]; isPositiveAndBelow (i, (int) stores)) card[(size_t) i] = c; }
    for (int k = t.getNumChildren(); --k >= 0;) if (auto c = t.getChild (k); c.hasType ("LOOP"))
    {
        t.removeChild (k, nullptr); const int i = c["place"]; MemoryBlock b; if (i < sting::ours || i >= sting::places || ! b.fromBase64Encoding (c["sound"].toString())) continue; FlacAudioFormat flac; std::unique_ptr<AudioFormatReader> in (flac.createReaderFor (new MemoryInputStream (b, true), true)); if (in == nullptr || in->sampleRate < 4000 || in->lengthInSamples < 256) continue;
        const int n = (int) jmin (in->lengthInSamples, (int64) (in->sampleRate * longest)); AudioBuffer<float> a (1, n); in->read (&a, 0, n, 0, true, false); auto l = std::make_shared<sting::Loop>(); l->y.assign (a.getReadPointer (0), a.getReadPointer (0) + n); l->rate = in->sampleRate; l->start = jlimit (0, n - 256, (int) c["start"]); l->root = sting::strongest (*l); loops[(size_t) i] = l; called[(size_t) i] = c["name"].toString();
    }
    { const ScopedLock k (shelfLock); shelf = loops; } names = called; lastNote = jlimit (0, 127, (int) t.getProperty ("lastnote", 83)); state.replaceState (t); changed();
}

// Each lists only what differs from the standard settings, which are trials 5 and 8 blended.
struct Preset { const char* name; std::vector<std::pair<const char*, double>> values; };
static const std::vector<Preset>& presets()
{
    static const std::vector<Preset> all {
        { "Noise and buzz", {} },
        { "Noise, softened", { { "s_b", 0 }, { "r_a", 0 }, { "r_b", 0 }, { "r_shift", 43 }, { "r_feedback", 100 }, { "r_round", 0 } } },
        { "Low buzz", { { "s_a", 1 }, { "s_b", 0 }, { "s_feed", 350 }, { "haze", 3.5 }, { "r_b", 1 } } },
        { "Gliding scream", { { "s_a", 2 }, { "s_b", 0 }, { "s_feed", 350 }, { "r_on", 0 } } },
        { "Rising flood", { { "s_on", 0 }, { "r_blend", 4 }, { "r_feedback", 96 }, { "haze", 6 } } },
        { "Crescendo", { { "s_feedback", 113 }, { "s_overload", 7 }, { "r_feedback", 85 }, { "haze", 6 } } },
        { "Struck metal", { { "s_a", 4 }, { "s_b", 0 }, { "r_a", 4 }, { "r_b", 0 } } },
        { "Voices", { { "s_a", 6 }, { "s_b", 0 }, { "r_a", 6 }, { "r_b", 0 }, { "haze", 6 } } },
        { "Scraped wire", { { "s_a", 7 }, { "s_b", 0 }, { "r_a", 7 }, { "r_b", 0 } } },
        { "Hands on: slow spiral", { { "mode", 1 }, { "s_shift", -12 }, { "s_time", 260 }, { "s_feedback", 97 }, { "r_shift", 12 }, { "r_time", 310 }, { "r_feedback", 97 }, { "r_round", 0 }, { "aim", 0 }, { "s_a", 3 }, { "s_b", 0 }, { "r_a", 5 }, { "r_b", 0 }, { "follow", 0 } } } };
    return all;
}
StringArray StingProcessor::presetNames() { StringArray n; for (auto& p : presets()) n.add (p.name); return n; }
void StingProcessor::usePreset (int index)
{
    if (! isPositiveAndBelow (index, (int) presets().size())) return;
    for (auto* raw : getParameters()) if (auto* p = dynamic_cast<RangedAudioParameter*> (raw))
    {
        if (p->getParameterID() == "output") continue; float v = p->getDefaultValue(); for (auto& [name, plain] : presets()[(size_t) index].values) if (p->getParameterID() == name) v = p->convertTo0to1 ((float) plain);
        if (std::abs (v - p->getValue()) > 1e-6f) { p->beginChangeGesture(); p->setValueNotifyingHost (v); p->endChangeGesture(); }
    }
}
AudioProcessorEditor* StingProcessor::createEditor() { return new StingEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StingProcessor(); }
