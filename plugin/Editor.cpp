#include "Editor.h"
using namespace juce;
template <typename T> static T* put (Component& on, T* c) { on.addAndMakeVisible (c); return c; }
static void setTo (StingProcessor& p, const char* id, float v) { auto* q = p.state.getParameter (id); const float n = q->convertTo0to1 (v); if (std::abs (n - q->getValue()) < 1e-6f) return; q->beginChangeGesture(); q->setValueNotifyingHost (n); q->endChangeGesture(); }
static float valueOf (const StingProcessor& p, const char* id) { return p.state.getRawParameterValue (id)->load(); }

// The shelf.
LoopBox::LoopBox (StingProcessor& p, int i) : processor (p), index (i) { refresh(); }
void LoopBox::refresh() { shape = processor.outline (index, 56); setTooltip (index < sting::ours ? "Click to hear it. Drag it on to a machine." : processor.filled (index) ? "Click to hear it, or drag it on to a machine. Drag along the foot to choose where it starts. Right-click to clear it." : "Click to choose a sound file, or drag one here from File Explorer."); repaint(); }
static void paper (Graphics& g, Rectangle<float> r, bool bright) { for (int k = 3; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.16f)); g.fillRoundedRectangle (r.translated (0.6f * (float) k, 0.8f * (float) k), 1.5f); } g.setColour (bright ? Colour (0xfffbf2d8) : Colour (0xffe6dcc2)); g.fillRect (r); }
static constexpr float tagLeft = 50, tagWide = 78, wave = 53;
void LoopBox::paint (Graphics& g)
{
    const bool full = processor.filled (index), own = index >= sting::ours; if (over) { g.setColour (art::gilt.withAlpha (0.25f)); g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1, 3), 5); g.setColour (art::gilt); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (2, 4), 5, 1.5f); }
    if (! full) { g.setFont (art::face (10.5f, false, true)); g.setColour (Colour (0xff1c0f06).withAlpha (0.8f)); g.drawFittedText (isMouseOver() ? "Click to choose a file" : "Drop a sound here", Rectangle<float> (tagLeft - 6, 10, tagWide, 62).toNearestInt(), Justification::centred, 3); return; }
    art::piece (g, art::loopPicture (own), { 25, 41 }); const Rectangle<float> r (tagLeft, 9, tagWide, 63); paper (g, r, isMouseOver()); g.setFont (art::face (10.5f)); g.setColour (own ? art::red : art::ink); g.drawFittedText (processor.nameOf (index), r.reduced (4, 2).removeFromTop (27).toNearestInt(), Justification::centred, 2, 0.8f);
    const float w = (r.getWidth() - 10) / (float) shape.size(), x0 = r.getX() + 5; const float start = own ? (float) processor.startOf (index) : 0; for (size_t k = 0; k < shape.size(); ++k) { g.setColour (art::pencil.withAlpha ((float) k / (float) shape.size() < start - 0.001f ? 0.3f : 1.0f)); g.fillRect (x0 + w * (float) k, wave - 10 * shape[k], jmax (0.6f, w * 0.75f), jmax (0.8f, 20 * shape[k])); }
    if (own) { const float x = x0 + (r.getWidth() - 10) * start; g.setColour (art::red); g.fillRect (x - 0.6f, wave - 12, 1.2f, 25.0f); Path t; t.addTriangle (x - 4.5f, 71, x + 4.5f, 71, x, 64); g.fillPath (t); }
}
void LoopBox::mouseDown (const MouseEvent& e)
{
    carried = false; trimming = false; if (! processor.filled (index)) return; if (index >= sting::ours && e.mods.isPopupMenu()) { carried = true; PopupMenu m; m.addItem (1, "Clear this loop"); m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<LoopBox> (this)] (int k) { if (k == 1 && safe != nullptr) safe->processor.clear (safe->index); }); return; }
    trimming = index >= sting::ours && e.position.y > 58 && e.position.x > tagLeft - 4; if (trimming) mouseDrag (e);
}
void LoopBox::mouseDrag (const MouseEvent& e)
{
    if (! processor.filled (index)) return; if (trimming) { processor.startAt (index, (e.position.x - tagLeft - 5) / (tagWide - 10)); repaint(); return; }
    if (! carried && e.getDistanceFromDragStart() > 5) { carried = true; if (auto* c = DragAndDropContainer::findParentDragContainerFor (this)) c->startDragging (index, this); }
}
void LoopBox::mouseUp (const MouseEvent& e)
{
    if (! processor.filled (index) && getLocalBounds().contains (e.getPosition()))
    {
        chooser = std::make_unique<FileChooser> ("Choose a sound for the shelf", File::getSpecialLocation (File::userDocumentsDirectory), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [safe = SafePointer<LoopBox> (this)] (const FileChooser& c) { if (safe != nullptr && c.getResult() != File()) if (auto* w = safe->findParentComponentOfClass<StingEditor>()) w->hang ({ c.getResult().getFullPathName() }, safe->index); }); return;
    }
    if (processor.filled (index) && ! carried) processor.hear (index); trimming = false;
}
static bool sounds (const StringArray& f) { for (auto& n : f) if (File (n).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg")) return true; return false; }
bool LoopBox::isInterestedInFileDrag (const StringArray& f) { return index >= sting::ours && sounds (f); }
void LoopBox::filesDropped (const StringArray& f, int, int) { over = false; if (auto* w = findParentComponentOfClass<StingEditor>()) w->hang (f, index); repaint(); }

// A machine's two places for loops.
Slot::Slot (StingProcessor& p, int w, bool s) : processor (p), part (w), second (s) { setTooltip ("Drop a loop here from the shelf, or click to choose one."); setMouseCursor (MouseCursor::PointingHandCursor); }
int Slot::place() const { return (int) valueOf (processor, StingProcessor::id (part, second ? "b" : "a")) - (second ? 1 : 0); }
void Slot::choose (int i) { setTo (processor, StingProcessor::id (part, second ? "b" : "a"), (float) (i + (second ? 1 : 0))); repaint(); }
void Slot::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2); const int i = place(); if (i >= 0) paper (g, r.reduced (1.5f), over || isMouseOver()); if (over) { g.setColour (art::gilt); g.drawRect (r, 2); }
    g.setFont (art::face (12, true)); const auto letter = r.removeFromLeft (20); if (i < 0) art::gold (g, second ? "B" : "A", letter, Justification::centred); else { g.setColour (art::red); g.drawText (second ? "B" : "A", letter, Justification::centred); }
    const bool gone = i >= 0 && ! processor.filled (i); g.setFont (art::face (11, false, i < 0 || gone)); g.setColour (i < 0 ? art::cream.withAlpha (0.6f) : gone ? art::pencil : art::ink); g.drawFittedText (i < 0 ? "Drop a loop here" : gone ? "Own loop " + String (i - sting::ours + 1) + ", empty" : processor.nameOf (i), r.reduced (2, 1).toNearestInt(), Justification::centredLeft, 2, 0.85f);
}
void Slot::mouseDown (const MouseEvent&) { PopupMenu m; if (second) m.addItem (100, "None", true, place() < 0); for (int i = 0; i < sting::places; ++i) if (processor.filled (i)) m.addItem (i + 1, processor.nameOf (i), true, place() == i); m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<Slot> (this)] (int k) { if (k > 0 && safe != nullptr) safe->choose (k == 100 ? -1 : k - 1); }); }
bool Slot::isInterestedInDragSource (const SourceDetails& d) { return d.description.isInt(); }
void Slot::itemDropped (const SourceDetails& d) { over = false; const int i = d.description; if (isPositiveAndBelow (i, sting::places)) choose (i); repaint(); }

bool Slot::isInterestedInFileDrag (const StringArray& f) { return sounds (f); }
void Slot::filesDropped (const StringArray& f, int, int) { over = false; if (auto* w = findParentComponentOfClass<StingEditor>()) if (const int i = w->hang (f, -1); i >= 0) choose (i); repaint(); }

// The picture of what will be heard.
double Trace::shown() const { const auto s = processor.settings (processor.lastNote); return jlimit (1.0, 12.0, s.landing * 1.2 + 0.3); }
void Trace::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); g.setGradientFill (ColourGradient (Colour (0xff1b1813), 0, 0, Colour (0xff100e0c), 0, r.getHeight(), false)); g.fillRoundedRectangle (r, 4); const auto s = processor.settings (processor.lastNote); if (! held) span = shown(); const bool hands = valueOf (processor, "mode") > 0.5f; const double f = sting::hertz (s.note); double top = f * 1.5;
    for (auto& p : s.part) if (p.on > 0.5) { const auto w = sting::pathOf (s, p); top = jmax (top, 1.08 * jmax (w.start, std::abs (w.start + w.shift * s.landing / p.time))); } top = jmin (top, 16000.0);
    const float x0 = 46, bottom = r.getHeight() - 22; const auto X = [&] (double t) { return x0 + width() * (float) (t / span); }; const auto Y = [&] (double hz) { return bottom - (bottom - 10) * (float) (hz / top); };
    g.setFont (art::face (10.5f)); const double step = top > 6000 ? 2000 : top > 3000 ? 1000 : top > 1200 ? 500 : top > 500 ? 200 : 100; for (double h = 0; h < top; h += step) { g.setColour (art::cream.withAlpha (0.1f)); g.drawHorizontalLine ((int) Y (h), x0, r.getWidth() - 8); g.setColour (art::cream.withAlpha (0.55f)); g.drawText (String (roundToInt (h)), 2, (int) Y (h) - 7, 40, 14, Justification::right); }
    for (double t = 0; t <= span; t += span > 5 ? 1 : 0.5) { g.setColour (art::cream.withAlpha (0.55f)); g.drawText (String (t, span > 5 ? 0 : 1), (int) X (t) - 15, (int) bottom + 3, 30, 14, Justification::centred); }
    g.saveState(); g.reduceClipRegion (Rectangle<float> (x0, 4, width() + 6, bottom - 4).toNearestInt());
    for (int i : { 0, 1 }) if (const auto& p = s.part[i]; p.on > 0.5 && p.level > 0)
    {
        auto q = p; if (hands) q.round = 0; const auto w = sting::pathOf (s, q); const int turns = jmin (400, (int) (s.landing / p.time) + (q.round > 0.5 ? 1 : 3)); const float up = valueOf (processor, StingProcessor::id (i, "level")) / 10;
        for (int k = 0; k <= turns; ++k)
        {
            const double t = q.round > 0.5 ? s.landing - k * p.time : k * p.time, hz = std::abs (w.start + w.shift * k), was = std::pow (p.feedback, p.feedback > 1 ? k - s.landing / p.time : k), after = t > s.landing ? std::exp ((s.landing - t) / s.tail) : 1; const float a = (float) jlimit (0.06, 1.0, std::sqrt (was) * after) * (0.35f + 0.65f * up); if (t + p.feed < 0) continue;
            g.setColour (partColour (i).withAlpha (0.25f * a)); g.fillRoundedRectangle (X (t), Y (hz) - 7, X (t + p.feed) - X (t), 14, 7); g.setColour (partColour (i).withAlpha (a)); g.fillRoundedRectangle (X (t), Y (hz) - 1.6f, X (t + p.feed * 0.8) - X (t), 3.2f, 1.6f);
        }
    }
    g.restoreState(); g.setFont (art::face (11.5f, false, true)); g.setColour (art::gilt); g.drawText (said, r.reduced (hands ? 44.0f : 12.0f, 7).removeFromTop (16), Justification::right);
    if (! hands) { const float x = X (s.landing); g.setColour (art::cream.withAlpha (held ? 1.0f : 0.7f)); g.fillRect (x - 0.75f, 6.0f, 1.5f, bottom - 6); Path t; t.addTriangle (x - 6, 4, x + 6, 4, x, 14); g.fillPath (t); if (const float at = processor.heardAt; at >= 0 && at < span) { g.setColour (Colours::white); g.fillRect (X (at), 6.0f, 1.5f, bottom - 6); } }
    else for (int i : { 0, 1 }) { const float v = jmin (1.0f, processor.loud[(size_t) i].load() * 3); g.setColour (partColour (i)); g.fillRect (r.getWidth() - 34 + 13 * (float) i, bottom - (bottom - 14) * v, 9.0f, (bottom - 14) * v); }
}
void Trace::mouseDown (const MouseEvent& e) { if (valueOf (processor, "mode") > 0.5f || valueOf (processor, "beats") > 0.5f) return; held = true; processor.state.getParameter ("landing")->beginChangeGesture(); mouseDrag (e); }
void Trace::mouseDrag (const MouseEvent& e) { if (! held) return; auto* p = processor.state.getParameter ("landing"); p->setValueNotifyingHost (p->convertTo0to1 ((float) jlimit (0.3, 10.0, (e.position.x - 46) / width() * span))); repaint(); }
void Trace::mouseUp (const MouseEvent&) { if (held) processor.state.getParameter ("landing")->endChangeGesture(); held = false; repaint(); }

void Deck::run (double seconds, bool going)
{
    const float now = processor.state.getParameter (StingProcessor::id (part, "time"))->getValue(); if (going) { turn += seconds / (valueOf (processor, StingProcessor::id (part, "time")) / 1000); turn -= std::floor (turn); } if (going || std::abs (now - seen) > 1e-4f) { seen = now; repaint(); }
}
void Deck::paint (Graphics& g)
{
    // From above the tape is seen on its edge. The places are those of art/bench.py.
    const float time = processor.state.getParameter (StingProcessor::id (part, "time"))->getValue(), r = 21.5f, y = 56, x0 = 186, x1 = 394 + 98 * time; const double straight = x1 - x0, bend = MathConstants<double>::pi * r, all = 2 * (straight + bend);
    art::piece (g, art::picture (artdata::pulley_png, artdata::pulley_pngSize), { x1, y });
    const auto point = [&] (double d) -> Point<float> { d = std::fmod (d, all); if (d < straight) return { x0 + (float) d, y - r }; d -= straight; if (d < bend) return { x1 + r * (float) std::sin (d / r), y - r * (float) std::cos (d / r) }; d -= bend; if (d < straight) return { x1 - (float) d, y + r }; d -= straight; return { x0 - r * (float) std::sin (d / r), y + r * (float) std::cos (d / r) }; };
    const auto stretch = [&] (double from, double to) { Path p; p.startNewSubPath (point (from)); for (double d = from + 2; d < to; d += 2) p.lineTo (point (d)); p.lineTo (point (to)); return p; };
    Path tape = stretch (0, all - 0.01); tape.closeSubPath(); g.setColour (Colours::black.withAlpha (0.3f)); g.strokePath (tape, PathStrokeType (2.6f), AffineTransform::translation (2, 3)); g.setColour (Colour (0xff2e150a)); g.strokePath (tape, PathStrokeType (2.6f)); g.setColour (Colour (0xff7a4a2c)); g.strokePath (tape, PathStrokeType (0.7f), AffineTransform::translation (-0.4f, -0.7f));
    g.setColour (Colour (0xfff1ead8)); g.strokePath (stretch (turn * all, turn * all + 15), PathStrokeType (2.8f));
}

// The cards.
Card::Card (StingProcessor& p, int i) : processor (p), index (i) { setRepaintsOnMouseActivity (true); setMouseCursor (MouseCursor::PointingHandCursor); refresh(); }
void Card::refresh() { setTitle ("Store " + String (index + 1) + ": " + processor.describe (index)); setTooltip (processor.kept (index) ? processor.describe (index) + ". Click to bring it back and hear it. Right-click to replace or clear it" : "Empty. Click to keep the present sting here"); repaint(); }
void Card::choose (int what) { if (what == 1) processor.keep (index); else if (what == 2) processor.forget (index); else if (what == 3) { processor.recall (index); processor.play(); } }
void Card::mouseDown (const MouseEvent& e)
{
    if (! e.mods.isPopupMenu()) return; PopupMenu m; const bool full = processor.kept (index); m.addItem (3, "Use and play", full); m.addItem (1, full ? "Replace with the present sting" : "Keep the present sting here"); m.addItem (2, "Clear", full);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<Card> (this)] (int r) { if (safe != nullptr) safe->choose (r); });
}
void Card::mouseUp (const MouseEvent& e) { if (! e.mods.isPopupMenu() && getLocalBounds().contains (e.getPosition())) choose (processor.kept (index) ? 3 : 1); }
void Card::paint (Graphics& g)
{
    // Laid down by hand: never quite straight.
    const float turned[] = { -0.7f, 0.8f, -0.3f, 0.6f, -0.9f, 0.3f, 0.9f, -0.5f }; const auto r = getLocalBounds().toFloat().reduced (2.5f, 2); g.addTransform (AffineTransform::rotation (degreesToRadians (turned[index]), r.getCentreX(), r.getCentreY())); const bool full = processor.kept (index); paper (g, r, isMouseOver());
    g.setFont (art::face (11, true)); g.setColour (full ? art::red : art::ink.withAlpha (0.5f)); g.drawText (String (index + 1), r.reduced (4, 2).removeFromTop (13), Justification::left); if (! full) { g.setFont (art::face (9.5f, false, true)); g.drawText ("Keep", r.reduced (4, 2), Justification::centred); return; }
    g.setFont (art::face (10)); g.setColour (art::pencil); g.drawText (MidiMessage::getMidiNoteName (processor.storedNote (index), true, true, 3), r.reduced (4, 2).removeFromTop (13), Justification::right);
    // Which way each machine goes. Two strokes meet at the landing.
    const auto a = r.reduced (8, 0).withTop (r.getY() + 16).withBottom (r.getBottom() - 5); for (int p : { 0, 1 }) if (processor.stored (index, StingProcessor::id (p, "on")) > 0.5f) { const bool turnedRound = processor.stored (index, StingProcessor::id (p, "round")) > 0.5f; const float way = processor.stored (index, StingProcessor::id (p, "shift")) * (turnedRound ? -1.0f : 1.0f); g.setColour (partColour (p).darker (0.35f)); g.drawLine ({ { a.getX(), way == 0 ? a.getCentreY() : way < 0 ? a.getY() : a.getBottom() }, { a.getRight() - 4, a.getCentreY() } }, 2.2f); }
    g.setColour (art::ink); g.fillEllipse (Rectangle<float> (4.5f, 4.5f).withCentre ({ a.getRight() - 3, a.getCentreY() }));
}

void Handle::paint (Graphics& g)
{
    // A luggage label.
    g.addTransform (AffineTransform::rotation (-0.008f, (float) getWidth() / 2, (float) getHeight() / 2)); const auto r = getLocalBounds().toFloat().reduced (2, 2.5f); Path p; p.startNewSubPath (r.getX() + 11, r.getY()); p.lineTo (r.getTopRight()); p.lineTo (r.getBottomRight()); p.lineTo (r.getX() + 11, r.getBottom()); p.lineTo (r.getX(), r.getBottom() - 8); p.lineTo (r.getX(), r.getY() + 8); p.closeSubPath();
    for (int k = 3; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.16f)); g.fillPath (p, AffineTransform::translation (0.6f * (float) k, 0.7f * (float) k)); } g.setColour (Colour (isMouseOver() ? 0xffdcb87c : 0xffceaa70)); g.fillPath (p);
    const Point<float> eye (r.getX() + 11, r.getCentreY()); g.setColour (art::red); g.fillEllipse (Rectangle<float> (10, 10).withCentre (eye)); g.setColour (Colour (0xff1e140e)); g.fillEllipse (Rectangle<float> (4, 4).withCentre (eye)); g.setColour (art::ink); g.setFont (art::face (11.5f)); g.drawText ("Drag as WAV", r.withTrimmedLeft (15), Justification::centred);
}
void Handle::mouseDrag (const MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6 || make == nullptr) return;
    dragging = true; if (const auto f = make(); f.existsAsFile()) DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}
void Tag::paintButton (Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (1); g.setColour (paper ? Colour (over ? 0xffd9c9a0 : 0xffe6dcc2) : Colours::black.withAlpha (over ? 0.2f : 0.45f)); g.fillRoundedRectangle (r, 4); g.setColour (paper ? art::red : art::gilt.withAlpha (over ? 1.0f : 0.75f)); g.drawRoundedRectangle (r, 4, hasKeyboardFocus (true) ? 2.0f : 1.0f);
    g.setFont (art::face (12)); const auto t = r.translated (0, down ? 1.0f : 0.0f); if (paper) { g.setColour (art::ink); g.drawText (getButtonText(), t, Justification::centred); } else art::gold (g, getButtonText(), t, Justification::centred);
}

About::About() { setTitle ("About Sting Machine"); setDescription ("Inspired by the tape loops of Delia Derbyshire and Brian Hodgson at the BBC Radiophonic Workshop."); setWantsKeyboardFocus (true); setFocusContainerType (FocusContainerType::keyboardFocusContainer); addAndMakeVisible (done); done.onClick = [this] { close(); }; }
void About::show() { setVisible (true); toFront (false); if (isShowing()) done.grabKeyboardFocus(); }
bool About::keyPressed (const KeyPress& k) { if (k == KeyPress::escapeKey) close(); return true; }
void About::resized() { done.setBounds (card().toNearestInt().removeFromBottom (84).withSizeKeepingCentre (96, 28)); }
void About::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.62f)); auto r = card(); for (int k = 6; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.1f)); g.fillRoundedRectangle (r.translated (0, 1.5f * (float) k).expanded ((float) k), 5); }
    g.setColour (Colour (0xfff6ecd2)); g.fillRoundedRectangle (r, 3); g.setColour (art::red); g.drawRect (r.reduced (10), 1.5f); g.drawRect (r.reduced (14), 0.6f); r = r.reduced (56, 30); auto line = [&] (const String& t, float high, Font f, Colour c) { g.setFont (f); g.setColour (c); g.drawFittedText (t, r.removeFromTop (high).toNearestInt(), Justification::centred, 5, 1.0f); };
    line ("Sting Machine", 40, art::face (27, true), art::ink); line ("Version " JucePlugin_VersionString, 20, art::face (11.5f), art::pencil); r.removeFromTop (18); line ("Inspired by the tape loops of Delia Derbyshire and Brian Hodgson at the BBC Radiophonic Workshop", 50, art::face (15, false, true), art::ink); r.removeFromTop (14);
    line (String::fromUTF8 ("Copyright \xc2\xa9 2026 Stephen Hobley.\nFree software, with no warranty, under the GNU Affero General Public License, version 3.\nAn independent project, not made or endorsed by the BBC."), 48, art::face (10.5f), art::pencil);
}

// The window.
File StingEditor::inDocuments() const { return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Sting Machine").getNonexistentChildFile ("Sting " + Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S"), ".wav"); }
File StingEditor::manualFor (const File& program)
{
    const String name ("Sting Machine Manual.pdf"); for (auto& f : { program.getSiblingFile (name), program.getParentDirectory().getSiblingFile ("Resources").getChildFile (name) }) if (f.existsAsFile()) return f;
    return {};
}
void StingEditor::openManual()
{
    const auto f = manualFor (File::getSpecialLocation (File::currentExecutableFile));
    if (f == File() || ! f.startAsProcess()) AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "Sting Machine", "The manual could not be opened. It is \"Sting Machine Manual.pdf\", which came with the plugin.");
}
void StingEditor::save()
{
    chooser = std::make_unique<FileChooser> ("Save this sting", inDocuments(), "*.wav");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [this] (const FileChooser& c) { const auto f = c.getResult(); if (f != File() && ! processor.writeWav (f.withFileExtension ("wav"))) AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Sting Machine", "There was nothing to save, or that file could not be written."); });
}
void StingEditor::common (Component& c, SettableTooltipClient& t, const char* id, const char* tip) { c.setTitle (processor.state.getParameter (id)->getName (64)); t.setTooltip (tip); all.addAndMakeVisible (c); }
Slider* StingEditor::knob (int x, int y, const char* id, const char* text, const char* tip)
{
    Control c; auto* p = processor.state.getParameter (id); auto s = std::make_unique<Slider> (Slider::RotaryHorizontalVerticalDrag, Slider::TextBoxBelow); s->setTextBoxStyle (Slider::TextBoxBelow, false, 66, 15); s->setColour (Slider::textBoxTextColourId, Colour (0xff15171a)); s->setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack); s->setBounds (x - 33, y + 34, 66, 73); common (*s, *s, id, tip); c.slider = std::make_unique<State::SliderAttachment> (processor.state, id, *s);
    const auto unit = p->getLabel(); if (unit == "c/s" || unit == "ms" || unit == "dB" || unit == "s") s->setTextValueSuffix (" " + unit); else if (unit == "%") s->setTextValueSuffix ("%"); s->setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue())); c.label = text; auto* made = s.get(); c.part = std::move (s); controls.push_back (std::move (c)); return made;
}
void StingEditor::lever (int x, int y, int w, const char* id, const char* text, const char* tip) { Control c; auto b = std::make_unique<ToggleButton> (text); b->setBounds (x - 9, y - 14, w + 9, 62); common (*b, *b, id, tip); c.button = std::make_unique<State::ButtonAttachment> (processor.state, id, *b); c.part = std::move (b); controls.push_back (std::move (c)); }
ComboBox* StingEditor::choice (int x, int y, int w, const char* id, const char* text, const char* tip) { Control c; auto b = std::make_unique<ComboBox>(); b->addItemList (processor.state.getParameter (id)->getAllValueStrings(), 1); b->setBounds (x, y, w, 24); common (*b, *b, id, tip); c.box = std::make_unique<State::ComboBoxAttachment> (processor.state, id, *b); c.label = text; auto* made = b.get(); c.part = std::move (b); controls.push_back (std::move (c)); return made; }

StingEditor::StingEditor (StingProcessor& p) : AudioProcessorEditor (p), trace (p), processor (p)
{
    setLookAndFeel (&style); addAndMakeVisible (all); all.setInterceptsMouseClicks (false, true); for (int i = 0; i < sting::places; ++i) { auto* l = put (all, loops.add (new LoopBox (p, i))); l->setBounds (12 + (i % 8) * 135, 46 + (i / 8) * 82, 131, 80); l->setRepaintsOnMouseActivity (true); }
    all.addAndMakeVisible (trace); trace.setBounds (14, 226, 1072, 186);
    presets.getProperties().set ("framed", true); presets.setTextWhenNothingSelected ("Choose a sound"); presets.addItemList (StingProcessor::presetNames(), 1); presets.setTitle ("Presets"); presets.setTooltip ("Starting points"); all.addAndMakeVisible (presets); presets.setBounds (190, 9, 220, 24); presets.onChange = [this] { processor.usePreset (presets.getSelectedItemIndex()); };
    choice (424, 9, 104, "mode", "", "Sting: a key plays the whole thing, finished. Hands on: hold a key or Hold to feed, and turn the knobs while it howls")->getProperties().set ("framed", true);
    all.addAndMakeVisible (play); play.setBounds (542, 7, 62, 28); play.setTooltip ("Plays the sting on the last key you played"); play.onClick = [this] { processor.play(); }; all.addAndMakeVisible (stop); stop.setBounds (610, 7, 62, 28); stop.setTooltip ("Stops everything, and empties the loops"); stop.onClick = [this] { processor.stop(); };
    all.addAndMakeVisible (help); help.setBounds (802, 9, 48, 25); help.setTooltip ("Opens the manual, a PDF"); help.onClick = [this] { openManual(); }; all.addAndMakeVisible (about); about.setBounds (856, 9, 52, 25); about.setTooltip ("What this is"); about.onClick = [this] { card.show(); };
    for (int i = 0; i < StingProcessor::stores; ++i) put (all, cards.add (new Card (p, i)))->setBounds (696 + 72 * (i % 4), 757 + 50 * (i / 4), 70, 49);
    all.addAndMakeVisible (handle); handle.setBounds (988, 764, 100, 42); handle.setMouseCursor (MouseCursor::DraggingHandCursor); handle.setRepaintsOnMouseActivity (true); handle.setTooltip ("Drag from here to a track, a folder or another plugin. The file is kept in Documents, Sting Machine"); handle.make = [this] { const auto f = inDocuments(); return processor.writeWav (f) ? f : File(); };
    all.addAndMakeVisible (saver); saver.setBounds (990, 822, 96, 30); saver.setTooltip ("Saves the sting as a WAV file. In Hands on, the last six seconds you heard"); saver.onClick = [this] { save(); };
    all.addAndMakeVisible (keep); keep.setBounds (678, 7, 112, 28); keep.setTooltip ("Hangs the sting on the shelf as a new loop, to feed in again. In Hands on, it keeps the last six seconds you heard"); keep.onClick = [this] { const int i = processor.keepAsLoop(); say (i >= 0 ? "Kept as own loop " + String (i - sting::ours + 1) : processor.firstEmpty() < 0 ? "The shelf is full: right-click a loop to clear it" : "Nothing to keep yet"); };
    struct K { const char *id, *name, *tip; };
    for (int part : { 0, 1 })
    {
        const int x = 12 + part * 542; const auto id = [part] (const char* w) { return StingProcessor::id (part, w); }; put (all, decks.add (new Deck (p, part)))->setBounds (x, 424, 534, 112); for (int k : { 0, 1 }) { auto* s = put (all, slots.add (new Slot (p, part, k == 1))); s->setBounds (x + 24, 450 + k * 40, 126, 32); s->setRepaintsOnMouseActivity (true); }
        lever (x + 14, 556, 130, id ("on"), "Machine on", "Switches this machine on"); lever (x + 14, 600, 130, id ("round"), "Turn round", "Plays this machine's tape backwards, so that a fall becomes a rise, and dying away becomes a swell. Not in Hands on");
        auto* f = put (all, feeders.add (new Feeder())); f->setButtonText ("Hold to feed"); f->setBounds (x + 16, 702, 116, 30); f->setTooltip ("Hands on: feeds the loops in for as long as you hold it"); f->hold = [this, part] (bool d) { processor.hold (part, d); };
        int n = 0; for (const K& k : { K { "blend", "Blend", "From loop A to loop B" }, { "shift", "Shift", "Cycles a second added at every turn; below 0 takes them away" }, { "time", "Loop time", "How long one turn takes. The far pulley moves with it" }, { "feed", "Feed", "How much of the loop goes in. Longer than the loop time, turns overlap and blur" }, { "feedback", "Feedback", "How loud each turn is beside the last. Over 100% it swells. With Turn round it is the other way about: the lower, the steeper the swell" }, { "overload", "Overload", "How hard each turn is pushed. Rougher and hazier" }, { "top", "Tone", "Treble above this is lost a little at every turn" }, { "tune", "Tune", "Moves what is fed in, in semitones" }, { "level", "Level", "Loudness of this machine" } }) { knob (x + 206 + 69 * (n % 5), n < 5 ? 540 : 634, id (k.id), k.name, k.tip); ++n; }
    }
    landing = knob (62, 746, "landing", "Landing", "Seconds from the key to the note. The line in the glass moves it too"); choice (106, 800, 100, "beats", "In beats", "Landing in beats of the song, or free"); knob (262, 746, "tail", "Tail", "How long it takes to die away after the landing"); knob (334, 746, "haze", "Haze", "Metal plate and hiss round the sound");
    lever (450, 770, 90, "aim", "Aim", "Brings each loop to the pitch from which its shifts lead to the note. Off, loops go in as they are"); lever (552, 770, 124, "follow", "Shift by key", "Smaller steps on lower keys, so that the sting keeps its shape"); lever (450, 812, 140, "cut", "Cut at release", "Letting go of the key stops the sting"); knob (406, 746, "output", "Output", "Loudness");
    all.addChildComponent (card); card.setBounds (0, 0, width, height);
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) width / height); setResizeLimits (width * 2 / 3, height * 2 / 3, width * 2, height * 2); setSize (width, height); timerCallback(); startTimerHz (40);
}
bool StingEditor::isInterestedInFileDrag (const StringArray& f) { return sounds (f); }
void StingEditor::say (const String& t) { trace.said = t; saying = 120; trace.repaint(); }
void StingEditor::fileDragEnter (const StringArray&, int, int) { say (processor.firstEmpty() < 0 ? "The shelf is full: right-click a loop to clear it" : "Let go to hang it on the first empty peg"); }
int StingEditor::hang (const StringArray& files, int at)
{
    int first = -1; String bad; for (auto& n : files) { if (at < 0) at = processor.firstEmpty(); if (at < 0) { say ("The shelf is full: right-click a loop to clear it"); return first; } if (processor.takeFile (File (n), at)) { if (first < 0) first = at; at = -1; } else bad = File (n).getFileName(); }
    if (bad.isNotEmpty()) say (bad + " could not be read as a sound"); else if (first >= 0) say (processor.nameOf (first) + " is on the shelf. Drag its spool on to a machine"); return first;
}
StingEditor::~StingEditor() { for (int i : { 0, 1 }) processor.hold (i, false); setLookAndFeel (nullptr); }
void StingEditor::resized() { all.setBounds (0, 0, width, height); all.setTransform (AffineTransform::scale ((float) getWidth() / width)); }
void StingEditor::paint (Graphics& g)
{
    g.addTransform (AffineTransform::scale ((float) getWidth() / width)); g.setImageResamplingQuality (Graphics::mediumResamplingQuality); backdrop.draw (g); g.setFont (art::face (18.5f, true)); art::gold (g, "Sting Machine", { 30, 6, 156, 30 }, Justification::centredLeft); g.setColour (bar > 92 ? Colour (0xffe04a30) : Colour (0xffe2a03c)); g.fillRoundedRectangle (964.0f, 19.0f, (float) bar, 5.0f, 2);
    for (int part : { 0, 1 })
    {
        const float x = 12.0f + 542.0f * (float) part; g.setFont (art::face (13, true)); g.setColour (partColour (part)); g.fillEllipse (x + 25, 433, 8, 8); g.setColour (Colours::black.withAlpha (0.5f)); g.drawEllipse (x + 25, 433, 8, 8, 0.8f); art::engraved (g, part == 0 ? "The scream" : "The rise", { x + 39, 427, 120, 19 }, Justification::centredLeft);
        g.setFont (art::face (11)); art::engraved (g, "Swell", { x + 442, 648, 80, 15 }, Justification::centred); g.setColour (partColour (part)); g.setFont (art::face (15, true)); g.drawText (swell[part][0], Rectangle<float> (x + 446, 668, 72, 20), Justification::centred); g.setColour (art::cream.withAlpha (0.7f)); g.setFont (art::face (9.5f)); g.drawText (swell[part][1], Rectangle<float> (x + 446, 687, 72, 14), Justification::centred);
    }
    g.setFont (art::face (11)); for (auto& c : controls) if (c.label.isNotEmpty()) { const auto r = c.part->getBounds().toFloat(); art::engraved (g, c.label, { r.getX() - (c.slider ? 6.0f : -2.0f), r.getY() - (c.slider ? 14.0f : 17.0f), r.getWidth() + 12, 15 }, c.slider ? Justification::centred : Justification::centredLeft); }
}
void StingEditor::timerCallback()
{
    if (const int c = processor.changes; c != seen) { seen = c; for (auto* l : loops) l->refresh(); for (auto* s : slots) s->repaint(); for (auto* k : cards) k->refresh(); } const bool hands = valueOf (processor, "mode") > 0.5f; if (hands != wasHands || play.isEnabled() == hands) { wasHands = hands; play.setEnabled (! hands); for (auto* f : feeders) f->setEnabled (hands); }
    for (auto* s : slots) if (s->place() != s->shown) { s->shown = s->place(); s->repaint(); } const double now = Time::getMillisecondCounterHiRes() / 1000, gone = jlimit (0.0, 0.1, now - last); last = now; for (int i : { 0, 1 }) decks[i]->run (gone, valueOf (processor, StingProcessor::id (i, "on")) > 0.5f && (hands ? processor.loud[(size_t) i] > 0.002f : processor.heardAt >= 0));
    const auto s = processor.settings (processor.lastNote); bool fresh = false; for (int i : { 0, 1 }) { const auto& p = s.part[i]; const double dB = hands ? 20 * std::log10 (jmax (0.01, p.feedback)) : sting::swellOf (s, p); const String a = std::abs (dB) < (hands ? 0.05 : 0.5) ? String ("0 dB") : (dB > 0 ? "+" : String::fromUTF8 ("\xe2\x88\x92")) + (hands ? String (std::abs (dB), 1) : String (roundToInt (std::abs (dB)))) + " dB", b = hands ? "each turn" : "at the landing"; if (a != swell[i][0] || b != swell[i][1]) { swell[i][0] = a; swell[i][1] = b; fresh = true; } }
    const float db = Decibels::gainToDecibels (processor.level.load(), -50.0f); if (const int b = roundToInt (96 * jlimit (0.0f, 1.0f, (db + 50) / 50)); b != bar) { bar = b; repaint (0, 0, getWidth(), getHeight() * 44 / height); } if (fresh) { const float k = (float) getWidth() / width; for (int i : { 0, 1 }) repaint ((Rectangle<float> (458.0f + 542.0f * (float) i, 666, 72, 40) * k).getSmallestIntegerContainer()); }
    landing->setEnabled (valueOf (processor, "beats") < 0.5f); if (saying > 0) --saying; else { const int n = processor.lastNote; const String key = MidiMessage::getMidiNoteName (n, true, true, 3) + ", " + String (roundToInt (sting::hertz (n))) + " c/s"; trace.said = hands ? "Hold a key or Hold to feed. Key: " + key : "Lands on " + key + ", after " + String (s.landing, 2) + " s"; } trace.repaint();
}
