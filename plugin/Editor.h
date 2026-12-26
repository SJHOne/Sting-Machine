#pragma once
#include "Processor.h"

namespace look { const juce::Colour back (0xff2a2723), panel (0xff3a3630), line (0xff5a544a), text (0xffe8dfcc), dim (0xffa89f8c), scream (0xffe2703a), rise (0xff5fb3a8), tape (0xff6b4a32); inline juce::Colour part (int p) { return p == 0 ? scream : rise; } }

/** One loop on the shelf. Click to hear it, drag it on to a machine, or drop a sound file on an empty one. */
class LoopBox : public juce::Component, public juce::FileDragAndDropTarget, public juce::SettableTooltipClient
{
public:
    LoopBox (StingProcessor&, int); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void refresh();
    bool isInterestedInFileDrag (const juce::StringArray&) override; void filesDropped (const juce::StringArray&, int, int) override; void fileDragEnter (const juce::StringArray&, int, int) override { over = true; repaint(); } void fileDragExit (const juce::StringArray&) override { over = false; repaint(); }
private: StingProcessor& processor; const int index; std::vector<float> shape; bool over = false, trimming = false, carried = false;
};
/** Where a loop goes on a machine: drop one here, or click to choose. */
class Slot : public juce::Component, public juce::DragAndDropTarget, public juce::SettableTooltipClient
{
public:
    Slot (StingProcessor&, int part, bool second); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void choose (int place);      // -1 for none
    bool isInterestedInDragSource (const SourceDetails&) override; void itemDragEnter (const SourceDetails&) override { over = true; repaint(); } void itemDragExit (const SourceDetails&) override { over = false; repaint(); } void itemDropped (const SourceDetails&) override; int place() const;
private: StingProcessor& processor; const int part; const bool second; bool over = false;
};
/** Draws every turn of both machines, crossing at the landing. Drag the landing line to move it. */
class Trace : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Trace (StingProcessor& p) : processor (p) { setTooltip ("Each dash is one turn round a loop. Drag the upright line to set when they land on the note."); } void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
private: float width() const { return (float) getWidth() - 60; } StingProcessor& processor; double span = 4; bool held = false; double shown() const;
};
struct Knob : juce::Component
{
    Knob (StingProcessor&, const char* id, const juce::String& name, const juce::String& tip); void resized() override; void paint (juce::Graphics&) override; juce::Slider slider; juce::String title; juce::AudioProcessorValueTreeState::SliderAttachment link;
};
struct Switch : juce::ToggleButton { Switch (StingProcessor&, const char* id, const juce::String& name, const juce::String& tip); juce::AudioProcessorValueTreeState::ButtonAttachment link; };
struct Choice : juce::ComboBox { Choice (StingProcessor&, const char* id, const juce::String& tip); std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> link; };
/** Feeds the machine for as long as it is held. */
struct Feeder : juce::TextButton { std::function<void (bool)> hold; void buttonStateChanged() override { if (const bool d = isDown(); d != was) { was = d; if (hold) hold (d); } } bool was = false; };

class StingEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, public juce::Timer
{
public:
    static constexpr int width = 1100, height = 748;
    explicit StingEditor (StingProcessor&); ~StingEditor() override; void paint (juce::Graphics&) override; void resized() override; void timerCallback() override;
    juce::OwnedArray<LoopBox> loops; juce::OwnedArray<Slot> slots; Trace trace; juce::TextButton play { "Play" }, stop { "Stop" }, keep { "Keep as loop" }; juce::OwnedArray<Feeder> feeders;
private:
    juce::Component all; StingProcessor& processor; juce::LookAndFeel_V4 looks; juce::ComboBox presets; Choice mode, beats; juce::OwnedArray<Knob> knobs; juce::OwnedArray<Switch> switches; juce::TooltipWindow tips { this, 600 }; juce::Label note, swell[2]; int seen = -1; bool wasHands = false; int saying = 0;
};
