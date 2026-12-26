#pragma once
#include "Processor.h"
#include "Art.h"

inline juce::Colour partColour (int p) { return juce::Colour (p == 0 ? 0xffe8743c : 0xff62bfb2); }

/** One loop on the shelf. Click to hear it, drag it on to a machine, or drop a sound file on an empty one. */
class LoopBox : public juce::Component, public juce::FileDragAndDropTarget, public juce::SettableTooltipClient
{
public:
    LoopBox (StingProcessor&, int); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void refresh();
    bool isInterestedInFileDrag (const juce::StringArray&) override; void filesDropped (const juce::StringArray&, int, int) override; void fileDragEnter (const juce::StringArray&, int, int) override { over = true; repaint(); } void fileDragExit (const juce::StringArray&) override { over = false; repaint(); }
private: StingProcessor& processor; const int index; std::vector<float> shape; bool over = false, trimming = false, carried = false; std::unique_ptr<juce::FileChooser> chooser;
};
/** Where a loop goes on a machine: drop one here, or click to choose. */
class Slot : public juce::Component, public juce::DragAndDropTarget, public juce::FileDragAndDropTarget, public juce::SettableTooltipClient
{
public:
    Slot (StingProcessor&, int part, bool second); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void choose (int place);      // -1 for none
    bool isInterestedInDragSource (const SourceDetails&) override; void itemDragEnter (const SourceDetails&) override { over = true; repaint(); } void itemDragExit (const SourceDetails&) override { over = false; repaint(); } void itemDropped (const SourceDetails&) override; int place() const; int shown = -2;
    bool isInterestedInFileDrag (const juce::StringArray&) override; void filesDropped (const juce::StringArray&, int, int) override; void fileDragEnter (const juce::StringArray&, int, int) override { over = true; repaint(); } void fileDragExit (const juce::StringArray&) override { over = false; repaint(); }
private: StingProcessor& processor; const int part; const bool second; bool over = false;
};
/** Draws every turn of both machines, crossing at the landing. Drag the landing line to move it. */
class Trace : public juce::Component, public juce::SettableTooltipClient
{
public:
    juce::String said; explicit Trace (StingProcessor& p) : processor (p) { setTooltip ("Each dash is one turn round a loop. Drag the upright line to set when they land on the note."); } void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
private: float width() const { return (float) getWidth() - 60; } StingProcessor& processor; double span = 4; bool held = false; double shown() const;
};
/** A machine's deck: the tape running round its heads. The far pulley moves with the loop time. */
class Deck : public juce::Component
{
public:
    Deck (StingProcessor& p, int w) : processor (p), part (w) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; /** Moves the tape on. */ void run (double seconds, bool going);
private: StingProcessor& processor; const int part; double turn = 0.1; float seen = -1;
};
/** Feeds the machine for as long as it is held. */
struct Feeder : juce::TextButton { std::function<void (bool)> hold; void buttonStateChanged() override { if (const bool d = isDown(); d != was) { was = d; if (hold) hold (d); } } bool was = false; };

/** One of the eight stores: a card with a small sketch of its sting. */
class Card : public juce::Component, public juce::SettableTooltipClient
{
public:
    Card (StingProcessor&, int); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void refresh();
    void choose (int);              // 1 keep, 2 clear, 3 use and play
private: StingProcessor& processor; const int index;
};

/** Drag it out of the window to take the sound along as a WAV file. */
class Handle : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override { dragging = false; } std::function<juce::File()> make;
private: bool dragging = false;
};

class Tag : public juce::Button
{
public:
    explicit Tag (const juce::String& t, bool onPaper = false) : juce::Button (t), paper (onPaper) { setMouseCursor (juce::MouseCursor::PointingHandCursor); } void paintButton (juce::Graphics&, bool, bool) override;
private: const bool paper;
};

class About : public juce::Component
{
public:
    About(); void show(); void close() { setVisible (false); } void paint (juce::Graphics&) override; void resized() override; bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent& e) override { if (! card().contains (e.position)) close(); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override {}
    Tag done { "Close", true };
private: juce::Rectangle<float> card() const { return getLocalBounds().toFloat().withSizeKeepingCentre (600, 350); }
};

class StingEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, public juce::FileDragAndDropTarget, public juce::Timer
{
public:
    static constexpr int width = 1100, height = 866;
    explicit StingEditor (StingProcessor&); ~StingEditor() override; void paint (juce::Graphics&) override; void resized() override; void timerCallback() override;
    /** Hangs sound files on the shelf: the first at a place, or on the first empty peg if that is -1. Gives where the first went, or -1, and says what happened. */
    int hang (const juce::StringArray& files, int at); bool isInterestedInFileDrag (const juce::StringArray&) override; void filesDropped (const juce::StringArray& f, int, int) override { hang (f, -1); } void fileDragEnter (const juce::StringArray&, int, int) override; void say (const juce::String&);
    juce::OwnedArray<LoopBox> loops; juce::OwnedArray<Slot> slots; Trace trace; juce::TextButton play { "Play" }, stop { "Stop" }, keep { "Keep as loop" }; juce::OwnedArray<Feeder> feeders; juce::OwnedArray<Deck> decks; juce::OwnedArray<Card> cards; Tag help { "Help" }, about { "About" }; About card; Handle handle; juce::TextButton saver { "Save as..." };
    /** The PDF: inside the plugin's own folder, or beside the program that runs alone. A program is given to test this. */
    static juce::File manualFor (const juce::File& program);
private:
    using State = juce::AudioProcessorValueTreeState;
    struct Control { std::unique_ptr<juce::Component> part; juce::String label; std::unique_ptr<State::SliderAttachment> slider; std::unique_ptr<State::ButtonAttachment> button; std::unique_ptr<State::ComboBoxAttachment> box; };
    void common (juce::Component&, juce::SettableTooltipClient&, const char* id, const char* tip); juce::Slider* knob (int x, int y, const char* id, const char* text, const char* tip); void lever (int x, int y, int w, const char* id, const char* text, const char* tip); juce::ComboBox* choice (int x, int y, int w, const char* id, const char* text, const char* tip);
    void openManual(); void save(); juce::File inDocuments() const; std::unique_ptr<juce::FileChooser> chooser;
    art::Look style; art::Backdrop backdrop; juce::Component all; StingProcessor& processor; juce::ComboBox presets; std::vector<Control> controls; juce::Slider* landing = nullptr; juce::TooltipWindow tips { this, 600 }; int seen = -1, saying = 0, bar = 0; bool wasHands = false; double last = 0; juce::String swell[2][2];
};
