#include "Editor.h"
using namespace juce;
template <typename T> static T* put (Component& on, T* c) { on.addAndMakeVisible (c); return c; }
static void setTo (StingProcessor& p, const char* id, float v) { auto* q = p.state.getParameter (id); const float n = q->convertTo0to1 (v); if (std::abs (n - q->getValue()) < 1e-6f) return; q->beginChangeGesture(); q->setValueNotifyingHost (n); q->endChangeGesture(); }
static float valueOf (const StingProcessor& p, const char* id) { return p.state.getRawParameterValue (id)->load(); }

// The shelf.
LoopBox::LoopBox (StingProcessor& p, int i) : processor (p), index (i) { refresh(); }
void LoopBox::refresh() { shape = processor.outline (index, 56); setTooltip (index < sting::ours ? "Click to hear it. Drag it on to a machine." : processor.filled (index) ? "Click to hear it, or drag it on to a machine. Drag along the foot to choose where it starts. Right-click to clear it." : "Drop a sound file here, or press Keep as loop."); repaint(); }
void LoopBox::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1); const bool full = processor.filled (index); g.setColour (full ? look::tape.withMultipliedBrightness (index < sting::ours ? 1.0f : 1.25f) : look::back.brighter (0.04f)); g.fillRoundedRectangle (r, 5); g.setColour (over ? look::text : look::line); g.drawRoundedRectangle (r, 5, over ? 2.0f : 1.0f);
    g.setFont (FontOptions (13.0f)); g.setColour (full ? look::text : look::dim.withAlpha (0.6f)); g.drawFittedText (full ? processor.nameOf (index) : "Own loop " + String (index - sting::ours + 1), getLocalBounds().reduced (7, 4).removeFromTop (17), Justification::left, 1); if (! full) return;
    const float w = (r.getWidth() - 12) / (float) shape.size(), mid = 40; g.setColour (look::text.withAlpha (0.75f)); for (size_t k = 0; k < shape.size(); ++k) g.fillRect (r.getX() + 6 + w * (float) k, mid - 13 * shape[k], jmax (1.0f, w - 0.8f), jmax (1.0f, 26 * shape[k]));
    if (index >= sting::ours) { const float x = r.getX() + 6 + (r.getWidth() - 12) * (float) processor.startOf (index); g.setColour (look::back.withAlpha (0.55f)); g.fillRect (r.getX() + 6, mid - 14, x - r.getX() - 6, 28.0f); g.setColour (look::scream); g.fillRect (x - 1, mid - 15, 2.0f, 32.0f); Path t; t.addTriangle (x - 5, 63, x + 5, 63, x, 56); g.fillPath (t); }
}
void LoopBox::mouseDown (const MouseEvent& e)
{
    carried = false; trimming = false; if (! processor.filled (index)) return; if (index >= sting::ours && e.mods.isPopupMenu()) { carried = true; PopupMenu m; m.addItem (1, "Clear this loop"); m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<LoopBox> (this)] (int k) { if (k == 1 && safe != nullptr) safe->processor.clear (safe->index); }); return; }
    trimming = index >= sting::ours && e.position.y > 53; if (trimming) mouseDrag (e);
}
void LoopBox::mouseDrag (const MouseEvent& e)
{
    if (! processor.filled (index)) return; if (trimming) { processor.startAt (index, (e.position.x - 7) / ((float) getWidth() - 14)); repaint(); return; }
    if (! carried && e.getDistanceFromDragStart() > 5) { carried = true; if (auto* c = DragAndDropContainer::findParentDragContainerFor (this)) c->startDragging (index, this); }
}
void LoopBox::mouseUp (const MouseEvent&) { if (processor.filled (index) && ! carried) processor.hear (index); trimming = false; }
bool LoopBox::isInterestedInFileDrag (const StringArray& f) { return index >= sting::ours && f.size() > 0 && File (f[0]).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg"); }
void LoopBox::filesDropped (const StringArray& f, int, int) { over = false; int at = index; for (auto& n : f) { if (at < 0) break; processor.takeFile (File (n), at); at = processor.firstEmpty(); } repaint(); }

// A machine's two places for loops.
Slot::Slot (StingProcessor& p, int w, bool s) : processor (p), part (w), second (s) { setTooltip ("Drop a loop here from the shelf, or click to choose one."); setMouseCursor (MouseCursor::PointingHandCursor); }
int Slot::place() const { return (int) valueOf (processor, StingProcessor::id (part, second ? "b" : "a")) - (second ? 1 : 0); }
void Slot::choose (int i) { setTo (processor, StingProcessor::id (part, second ? "b" : "a"), (float) (i + (second ? 1 : 0))); repaint(); }
void Slot::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1); const int i = place(); g.setColour (i < 0 ? look::back : look::tape); g.fillRoundedRectangle (r, 5); g.setColour (over ? look::text : look::part (part)); g.drawRoundedRectangle (r, 5, over ? 2.5f : 1.2f);
    g.setColour (look::part (part)); g.setFont (FontOptions (14.0f, Font::bold)); g.drawText (second ? "B" : "A", 7, 0, 14, getHeight(), Justification::centred); g.setColour (i < 0 ? look::dim : look::text); g.setFont (FontOptions (13.0f)); const bool gone = i >= 0 && ! processor.filled (i); g.drawFittedText (i < 0 ? "None" : gone ? "Own loop " + String (i - sting::ours + 1) + " (empty)" : processor.nameOf (i), getLocalBounds().withTrimmedLeft (26).reduced (3), Justification::centredLeft, 2);
}
void Slot::mouseDown (const MouseEvent&) { PopupMenu m; if (second) m.addItem (100, "None", true, place() < 0); for (int i = 0; i < sting::places; ++i) if (processor.filled (i)) m.addItem (i + 1, processor.nameOf (i), true, place() == i); m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<Slot> (this)] (int k) { if (k > 0 && safe != nullptr) safe->choose (k == 100 ? -1 : k - 1); }); }
bool Slot::isInterestedInDragSource (const SourceDetails& d) { return d.description.isInt(); }
void Slot::itemDropped (const SourceDetails& d) { over = false; const int i = d.description; if (isPositiveAndBelow (i, sting::places)) choose (i); repaint(); }

// The picture of what will be heard.
double Trace::shown() const { const auto s = processor.settings (processor.lastNote); return jlimit (1.0, 12.0, s.landing * 1.2 + 0.3); }
void Trace::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); g.setColour (Colour (0xff171513)); g.fillRoundedRectangle (r, 6); const auto s = processor.settings (processor.lastNote); if (! held) span = shown(); const bool hands = valueOf (processor, "mode") > 0.5f; const double f = sting::hertz (s.note); double top = f * 1.5;
    for (auto& p : s.part) if (p.on > 0.5) { const auto w = sting::pathOf (s, p); top = jmax (top, 1.08 * jmax (w.start, std::abs (w.start + w.shift * s.landing / p.time))); } top = jmin (top, 16000.0);
    const float x0 = 46, bottom = r.getHeight() - 22; const auto X = [&] (double t) { return x0 + width() * (float) (t / span); }; const auto Y = [&] (double hz) { return bottom - (bottom - 10) * (float) (hz / top); };
    g.setFont (FontOptions (12.0f)); const double step = top > 6000 ? 2000 : top > 3000 ? 1000 : top > 1200 ? 500 : top > 500 ? 200 : 100; for (double h = 0; h < top; h += step) { g.setColour (look::line.withAlpha (0.35f)); g.drawHorizontalLine ((int) Y (h), x0, r.getWidth() - 8); g.setColour (look::dim); g.drawText (String (roundToInt (h)), 2, (int) Y (h) - 7, 40, 14, Justification::right); }
    for (double t = 0; t <= span; t += span > 5 ? 1 : 0.5) { g.setColour (look::dim); g.drawText (String (t, span > 5 ? 0 : 1), (int) X (t) - 15, (int) bottom + 3, 30, 14, Justification::centred); }
    g.saveState(); g.reduceClipRegion (Rectangle<float> (x0, 4, width() + 6, bottom - 4).toNearestInt());
    for (int i : { 0, 1 }) if (const auto& p = s.part[i]; p.on > 0.5 && p.level > 0)
    {
        auto q = p; if (hands) q.round = 0; const auto w = sting::pathOf (s, q); const int turns = jmin (400, (int) (s.landing / p.time) + (q.round > 0.5 ? 1 : 3)); const float up = valueOf (processor, StingProcessor::id (i, "level")) / 10;
        for (int k = 0; k <= turns; ++k)
        {
            const double t = q.round > 0.5 ? s.landing - k * p.time : k * p.time, hz = std::abs (w.start + w.shift * k), was = std::pow (p.feedback, p.feedback > 1 ? k - s.landing / p.time : k), after = t > s.landing ? std::exp ((s.landing - t) / s.tail) : 1; const float a = (float) jlimit (0.06, 1.0, std::sqrt (was) * after) * (0.35f + 0.65f * up); if (t + p.feed < 0) continue;
            g.setColour (look::part (i).withAlpha (0.25f * a)); g.fillRoundedRectangle (X (t), Y (hz) - 7, X (t + p.feed) - X (t), 14, 7); g.setColour (look::part (i).withAlpha (a)); g.fillRoundedRectangle (X (t), Y (hz) - 1.6f, X (t + p.feed * 0.8) - X (t), 3.2f, 1.6f);
        }
    }
    g.restoreState();
    if (! hands) { const float x = X (s.landing); g.setColour (look::text.withAlpha (held ? 1.0f : 0.7f)); g.fillRect (x - 0.75f, 6.0f, 1.5f, bottom - 6); Path t; t.addTriangle (x - 6, 4, x + 6, 4, x, 14); g.fillPath (t); if (const float at = processor.heardAt; at >= 0 && at < span) { g.setColour (Colours::white); g.fillRect (X (at), 6.0f, 1.5f, bottom - 6); } }
    else for (int i : { 0, 1 }) { const float v = jmin (1.0f, processor.loud[(size_t) i].load() * 3); g.setColour (look::part (i)); g.fillRect (r.getWidth() - 34 + 13 * (float) i, bottom - (bottom - 14) * v, 9.0f, (bottom - 14) * v); }
}
void Trace::mouseDown (const MouseEvent& e) { if (valueOf (processor, "mode") > 0.5f || valueOf (processor, "beats") > 0.5f) return; held = true; processor.state.getParameter ("landing")->beginChangeGesture(); mouseDrag (e); }
void Trace::mouseDrag (const MouseEvent& e) { if (! held) return; auto* p = processor.state.getParameter ("landing"); p->setValueNotifyingHost (p->convertTo0to1 ((float) jlimit (0.3, 10.0, (e.position.x - 46) / width() * span))); repaint(); }
void Trace::mouseUp (const MouseEvent&) { if (held) processor.state.getParameter ("landing")->endChangeGesture(); held = false; repaint(); }

Knob::Knob (StingProcessor& p, const char* id, const String& n, const String& tip) : title (n), link (p.state, id, slider)
{
    slider.setSliderStyle (Slider::RotaryVerticalDrag); slider.setTextBoxStyle (Slider::TextBoxBelow, false, 62, 17); slider.setTooltip (tip); slider.setTitle (n); slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack); slider.setColour (Slider::textBoxTextColourId, look::text);
    auto* q = p.state.getParameter (id); slider.setDoubleClickReturnValue (true, q->convertFrom0to1 (q->getDefaultValue())); addAndMakeVisible (slider);
}
void Knob::resized() { slider.setBounds (getLocalBounds().withTrimmedTop (15)); }
void Knob::paint (Graphics& g) { g.setColour (look::dim); g.setFont (FontOptions (12.5f)); g.drawText (title, getLocalBounds().removeFromTop (15), Justification::centred); }
Switch::Switch (StingProcessor& p, const char* id, const String& n, const String& tip) : ToggleButton (n), link (p.state, id, *this) { setTooltip (tip); }
Choice::Choice (StingProcessor& p, const char* id, const String& tip) { addItemList (p.state.getParameter (id)->getAllValueStrings(), 1); setTooltip (tip); link = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (p.state, id, *this); }

StingEditor::StingEditor (StingProcessor& p) : AudioProcessorEditor (p), trace (p), processor (p), mode (p, "mode", "Sting: a key plays the whole thing, finished. Hands on: hold a key or a Feed button, and turn the knobs while it howls."), beats (p, "beats", "Landing in beats of the song, or free")
{
    looks.setColourScheme ({ look::back, look::panel, look::back, look::line, look::text, look::scream.darker (0.3f), look::text, look::scream, look::text }); setLookAndFeel (&looks); looks.setColour (Slider::rotarySliderFillColourId, look::dim); looks.setColour (Slider::thumbColourId, look::text); looks.setColour (Slider::rotarySliderOutlineColourId, look::back.darker (0.4f));
    addAndMakeVisible (all); for (int i = 0; i < sting::places; ++i) put (all, loops.add (new LoopBox (p, i)))->setBounds (12 + (i % 8) * 135, 50 + (i / 8) * 71, 131, 67);
    all.addAndMakeVisible (trace); trace.setBounds (12, 198, 1076, 206);
    presets.setTextWhenNothingSelected ("Choose a sound"); presets.addItemList (StingProcessor::presetNames(), 1); presets.setTooltip ("Starting points"); presets.onChange = [this] { if (const int i = presets.getSelectedItemIndex(); i >= 0) { processor.usePreset (i); presets.setSelectedId (0, dontSendNotification); note.setText (StingProcessor::presetNames()[i], dontSendNotification); saying = 60; } };
    all.addAndMakeVisible (presets); presets.setBounds (170, 11, 190, 27); all.addAndMakeVisible (mode); mode.setBounds (370, 11, 110, 27); all.addAndMakeVisible (play); play.setBounds (490, 11, 60, 27); play.setTooltip ("Plays the sting on the last key you played"); play.onClick = [this] { processor.play(); }; all.addAndMakeVisible (stop); stop.setBounds (556, 11, 60, 27); stop.setTooltip ("Stops everything, and empties the loops"); stop.onClick = [this] { processor.stop(); };
    all.addAndMakeVisible (keep); keep.setBounds (622, 11, 110, 27); keep.setTooltip ("Puts the sting on the shelf as a new loop, to feed in again. In Hands on, it keeps the last six seconds you heard."); keep.onClick = [this] { const int i = processor.keepAsLoop(); note.setText (i >= 0 ? "Kept in own loop " + String (i - sting::ours + 1) : processor.firstEmpty() < 0 ? "The shelf is full: right-click a loop to clear it" : "Nothing to keep yet", dontSendNotification); saying = 90; };
    all.addAndMakeVisible (note); note.setBounds (742, 11, 346, 27); note.setColour (Label::textColourId, look::dim); note.setFont (FontOptions (13.5f)); note.setMinimumHorizontalScale (0.7f);
    struct K { const char *id, *name, *tip; }; const K row[] = { { "blend", "Blend", "From loop A to loop B" }, { "shift", "Shift", "Cycles a second added at every turn; below 0 takes them away" }, { "time", "Loop time", "How long one turn takes, in thousandths of a second" }, { "feed", "Feed", "How much of the loop goes in, in thousandths of a second. Longer than the loop time, turns overlap and blur" }, { "feedback", "Feedback", "How loud each turn is beside the last. Over 100 it swells. With Turn round, below 100 swells" }, { "overload", "Overload", "How hard each turn is pushed. Rougher and hazier" }, { "top", "Tone", "Treble above this is lost a little at every turn" }, { "tune", "Tune", "Moves what is fed in, in semitones" }, { "level", "Level", "Loudness of this machine" } };
    for (int part : { 0, 1 })
    {
        const int x = 12 + part * 542, y = 412; auto* on = put (all, switches.add (new Switch (p, StingProcessor::id (part, "on"), part == 0 ? "Scream" : "Rise", "Switches this machine on"))); on->setBounds (x + 8, y + 6, 96, 26); auto* round = put (all, switches.add (new Switch (p, StingProcessor::id (part, "round"), "Turn round", "Plays this machine's tape backwards, so that a fall becomes a rise that grows. Not in Hands on"))); round->setBounds (x + 108, y + 6, 112, 26);
        all.addAndMakeVisible (swell[part]); swell[part].setBounds (x + 226, y + 6, 180, 26); swell[part].setJustificationType (Justification::centred); swell[part].setColour (Label::textColourId, look::part (part)); swell[part].setFont (FontOptions (14.0f)); swell[part].setTooltip ("The crescendo from the start to the landing. Feedback sets it: over 100 swells. With Turn round it is the other way about: the lower the feedback, the steeper the swell");
        auto* f = put (all, feeders.add (new Feeder())); f->setButtonText ("Hold to feed"); f->setBounds (x + 424, y + 7, 102, 25); f->setTooltip ("Hands on: feeds the loop in for as long as you hold it"); f->hold = [this, part] (bool d) { processor.hold (part, d); };
        for (int k : { 0, 1 }) put (all, slots.add (new Slot (p, part, k == 1)))->setBounds (x + 8, y + 42 + k * 47, 128, 42);
        for (int k = 0; k < 9; ++k) { auto* n = put (all, knobs.add (new Knob (p, StingProcessor::id (part, row[k].id), row[k].name, row[k].tip))); n->slider.setColour (Slider::rotarySliderFillColourId, look::part (part)); if (k == 0) n->setBounds (x + 34, y + 140, 76, 92); else n->setBounds (x + 142 + ((k - 1) % 4) * 97, y + 38 + ((k - 1) / 4) * 98, 92, 94); }
    }
    const K last[] = { { "landing", "Landing", "Seconds from the key to the note" }, { "tail", "Tail", "How long it takes to die away after the landing, in thousandths of a second" }, { "haze", "Haze", "Metal plate and hiss round the sound" }, { "output", "Output", "Loudness, in dB" } }; const int xs[] = { 20, 226, 312, 1000 };
    for (int k = 0; k < 4; ++k) put (all, knobs.add (new Knob (p, last[k].id, last[k].name, last[k].tip)))->setBounds (xs[k], 656, 80, 86); all.addAndMakeVisible (beats); beats.setBounds (108, 686, 104, 26);
    const K tog[] = { { "aim", "Aim", "Brings each loop to the pitch from which its shifts lead to the note. Off, loops go in as they are" }, { "follow", "Shift follows the key", "Smaller steps on lower keys, so that the sting keeps its shape" }, { "cut", "Cut at release", "Letting go of the key stops the sting" } }; const int tx[] = { 420, 500, 690 }; for (int k = 0; k < 3; ++k) put (all, switches.add (new Switch (p, tog[k].id, tog[k].name, tog[k].tip)))->setBounds (tx[k], 686, k == 1 ? 184 : 130, 26);
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) width / height); setResizeLimits (width * 2 / 3, height * 2 / 3, width * 2, height * 2); setSize (width, height); startTimerHz (30); timerCallback();
}
StingEditor::~StingEditor() { for (int i : { 0, 1 }) processor.hold (i, false); setLookAndFeel (nullptr); }
void StingEditor::resized() { all.setBounds (0, 0, width, height); all.setTransform (AffineTransform::scale ((float) getWidth() / width)); }
void StingEditor::paint (Graphics& g)
{
    g.fillAll (look::back); g.addTransform (AffineTransform::scale ((float) getWidth() / width)); g.setColour (look::text); g.setFont (FontOptions (20.0f, Font::bold)); g.drawText ("Sting Machine", 14, 10, 150, 28, Justification::left);
    for (int part : { 0, 1 }) { const Rectangle<float> r (12.0f + 542.0f * (float) part, 412, 534, 238); g.setColour (look::panel); g.fillRoundedRectangle (r, 6); g.setColour (look::part (part)); g.fillRoundedRectangle (r.withHeight (3), 1.5f); }
}
void StingEditor::timerCallback()
{
    if (const int c = processor.changes; c != seen) { seen = c; for (auto* l : loops) l->refresh(); } for (auto* s : slots) s->repaint(); trace.repaint(); const bool hands = valueOf (processor, "mode") > 0.5f; if (hands != wasHands || play.isEnabled() == hands) { wasHands = hands; play.setEnabled (! hands); for (auto* f : feeders) f->setEnabled (hands); }
    { const auto s = processor.settings (processor.lastNote); for (int i : { 0, 1 }) { const auto& p = s.part[i]; const double dB = hands ? 20 * std::log10 (jmax (0.01, p.feedback)) : sting::swellOf (s, p); const String size (hands ? String (std::abs (dB), 1) : String (roundToInt (std::abs (dB)))); swell[i].setText (std::abs (dB) < (hands ? 0.05 : 0.5) ? String ("Steady") : (dB > 0 ? "Swells " : "Fades ") + size + (hands ? " dB a turn" : " dB"), dontSendNotification); } }
    knobs[18]->slider.setEnabled (valueOf (processor, "beats") < 0.5f); if (saying > 0) { --saying; return; } const auto s = processor.settings (processor.lastNote); const int n = processor.lastNote; const String key = MidiMessage::getMidiNoteName (n, true, true, 3) + ", " + String (roundToInt (sting::hertz (n))) + " c/s";
    note.setText (hands ? "Hold a key or a Feed button. Key: " + key : "Lands on " + key + ", after " + String (s.landing, 2) + " s", dontSendNotification);
}
