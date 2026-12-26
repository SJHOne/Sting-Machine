#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Sting.h"

/** A finished sting for one key and one group of settings, or the loops ready to be fed in live. */
struct Tape { sting::Settings made; std::vector<float> y; std::vector<double> feed[2]; bool live = false; };

class StingProcessor : public juce::AudioProcessor, private juce::Thread
{
public:
    StingProcessor(); ~StingProcessor() override;
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override { for (auto& v : voices) v.on = false; stopLive = true; }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return std::numeric_limits<double>::infinity(); }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::StringArray presetNames(); void usePreset (int);
    static const char* id (int part, const char* what);         // "s_shift", "r_shift"

    // From the window.
    void play() { askedPlay = true; } void hear (int place) { askedLoop = place; } void stop() { askedStop = true; }
    void hold (int part, bool on) { held[(size_t) part] = on; }
    // The shelf. From the message thread only.
    juce::String nameOf (int) const; bool filled (int i) const { return i < sting::ours || shelfNow()[(size_t) i] != nullptr; }
    bool takeFile (const juce::File&, int place); void take (std::vector<float>, double rate, const juce::String& name, int place); void clear (int place); void startAt (int place, double where); double startOf (int) const; double secondsOf (int) const;
    int firstEmpty() const; /** Puts the present sting, or the last seconds of a live howl, on the shelf. Gives its place, or -1. */ int keepAsLoop();
    // Eight cards, each a whole sting with its settings and key. From the message thread only.
    static constexpr int stores = 8; bool kept (int) const; void keep (int); void recall (int); void forget (int); juce::String describe (int) const; float stored (int, const char* id) const; int storedNote (int) const;
    /** The present sting, or the last seconds of a live howl, as a WAV file. */
    bool writeWav (const juce::File&) const;
    /** For the window: how high the loop stands, 0 to 1, in so many steps. */
    std::vector<float> outline (int place, int steps) const;
    sting::Settings settings (int note) const; sting::Shelf shelfNow() const { const juce::ScopedLock l (shelfLock); return shelf; }

    juce::AudioProcessorValueTreeState state;
    std::atomic<int> changes { 0 }, lastNote { 83 }, made { 0 }; std::atomic<float> level { 0 }, heardAt { -1 }; std::array<std::atomic<float>, 2> loud {};
    static constexpr double longest = 6;     // seconds in a loop of the user's
private:
    float value (const char* i) const { return state.getRawParameterValue (i)->load(); }
    std::array<std::array<std::atomic<float>*, 13>, 2> knob {};     // in the order of sting::Part
    void run() override; std::shared_ptr<const Tape> make (const sting::Settings&, bool live) const; std::shared_ptr<const Tape> find (const sting::Settings&, bool live); void store (std::shared_ptr<const Tape>); bool want (const sting::Settings&, bool live);
    std::vector<float> present (double rate) const; std::array<juce::ValueTree, stores> card;
    struct Voice { bool on = false, falling = false, asked = false; int note = 0; double at = 0, gain = 0, in = 0, out = 1; std::shared_ptr<const Tape> tape; sting::Settings s; };
    void start (int note, double gain); void changed() { ++changes; ++shelfCount; notify(); }

    std::array<Voice, 6> voices; sting::Live live; std::shared_ptr<const Tape> liveTape; std::array<bool, 2> keysHeld {}; int keysDown = 0; bool stopLive = false, wasLive = false; double wheel = 1;
    std::vector<std::atomic<float>> recent; std::atomic<int> recentAt { 0 }, recentFull { 0 };
    // Tapes already made. Dropped only by the maker, never while a sound is playing from them on the audio thread.
    juce::SpinLock tapesLock; std::vector<std::shared_ptr<const Tape>> tapes; juce::SpinLock wantLock; struct Want { sting::Settings s; bool live = false, open = false; }; std::array<Want, 8> wants; int nextWant = 0;
    juce::CriticalSection shelfLock; sting::Shelf shelf; std::array<juce::String, sting::places> names; std::atomic<int> shelfCount { 0 };
    std::atomic<bool> askedPlay { false }, askedStop { false }; std::atomic<int> askedLoop { -1 }; std::array<std::atomic<bool>, 2> held {}; std::atomic<double> tempo { 120 }, rate { 48000 };
    Voice single;                       // one loop, heard by itself
};
