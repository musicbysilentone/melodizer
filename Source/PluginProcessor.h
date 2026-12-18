#pragma once

#include <JuceHeader.h>
#include "Engine/Engine.h"

namespace ids
{
#define MEL_ID(name) inline const juce::String name { #name };
MEL_ID (mood) MEL_ID (family) MEL_ID (amount) MEL_ID (mapOn) MEL_ID (octave) MEL_ID (pitch)
MEL_ID (ceilingOn) MEL_ID (ceiling) MEL_ID (chromaticOn) MEL_ID (snap) MEL_ID (lift) MEL_ID (endings)
MEL_ID (sigh) MEL_ID (stretch) MEL_ID (doubling) MEL_ID (pedal) MEL_ID (pulse) MEL_ID (sync)
MEL_ID (sound) MEL_ID (midiOut) MEL_ID (view) MEL_ID (active) MEL_ID (inputOn)
#undef MEL_ID
}

class MelodizerProcessor : public juce::AudioProcessor,
                           public juce::ChangeBroadcaster,
                           private juce::AudioProcessorValueTreeState::Listener,
                           private juce::AsyncUpdater
{
public:
    MelodizerProcessor();
    ~MelodizerProcessor() override;

    // AudioProcessor
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---------------------------------------------------------------- model (message thread)
    juce::AudioProcessorValueTreeState apvts;

    struct TrackInfo { juce::String name; int noteCount = 0; int index = 0; };

    bool loadMidiFile (const juce::File& file, juce::String& error);
    bool hasClip() const { return ! sourceNotes.empty(); }
    const juce::String& getClipName() const { return clipName; }
    const std::vector<TrackInfo>& getTracks() const { return tracks; }
    int getTrackIndex() const { return trackIndex; }
    void setTrackIndex (int index);
    double getClipBpm() const { return clipBpm; }
    double getClipLength() const { return mel::clipLengthBeats (sourceNotes); }

    const std::vector<mel::Note>& getSourceNotes() const { return sourceNotes; }
    const mel::Result& getResult() const { return result; }
    mel::Settings currentSettings() const;

    // Key
    const std::vector<mel::KeyCandidate>& getKeyCandidates() const { return keyCandidates; }
    int getRoot() const { return root; }
    int getScale() const { return scale; }
    bool isKeyConfirmed() const { return keyConfirmed; }
    void confirmKey (int newRoot, int newScale);
    void reopenKeyPrompt() { keyPromptRequested = true; sendChangeMessage(); }
    bool consumeKeyPromptRequest() { auto r = keyPromptRequested; keyPromptRequested = false; return r; }

    // Pitch suggestion
    const mel::Suggestion& getShownSuggestion() const { return shownSuggestion; }
    bool isPreviewingSuggestion() const { return previewingSuggestion; }
    void previewSuggestion (bool on);
    void applySuggestion();
    void dismissSuggestion();

    // Transport
    void setInternalPlay (bool shouldPlay);
    bool isInternalPlaying() const { return internalPlaying.load(); }
    double getPlayheadBeat() const { return playheadBeat.load(); }
    bool isPlayheadActive() const { return playheadActive.load(); }

    // Export
    juce::File writeExportFile() const;      // temp file for drag & drop
    bool saveExportTo (const juce::File& target) const;
    juce::String exportFileName() const;
    void setFinished (bool shouldBeFinished);
    bool isFinished() const { return finished.load(); }

    // UI language (0 = EN, 1 = CZ)
    int getLanguage() const { return language; }
    void setLanguage (int lang) { language = lang; sendChangeMessage(); }

    void recompute();

private:
    void parameterChanged (const juce::String&, float) override;
    void handleAsyncUpdate() override;
    bool parseMidi (const juce::MemoryBlock& data, juce::String& error);
    void extractTrack();
    void publishPlayback();
    juce::MidiFile buildMidiFile() const;

    // clip
    juce::MemoryBlock midiData;
    juce::String clipName;
    std::vector<TrackInfo> tracks;
    int trackIndex = 0;
    juce::MidiFile parsedFile;
    double ticksPerQuarter = 960.0;
    double clipBpm = 120.0;
    std::vector<mel::Note> sourceNotes;
    int loadCounter = 0;

    // key + result
    std::vector<mel::KeyCandidate> keyCandidates;
    int root = 0, scale = mel::Ionian;
    bool keyConfirmed = false;
    bool keyPromptRequested = false;
    mel::Result result;

    mel::Suggestion shownSuggestion;
    bool previewingSuggestion = false;
    juce::String dismissedFor;

    int language = 0;

    // ---------------------------------------------------------------- audio thread
    struct Event { double beat; int pitch; int velocity; int channel; bool on; };
    struct PlayData { std::vector<Event> processed, original; double loopLength = 16.0; };
    std::shared_ptr<const PlayData> playData;
    juce::SpinLock playLock;

    std::atomic<bool> internalPlaying { false };
    std::atomic<bool> finished { false };
    std::atomic<double> playheadBeat { 0.0 };
    std::atomic<bool> playheadActive { false };
    std::atomic<bool> resetRequested { false };

    double sampleRateHz = 44100.0;
    double internalBeat = 0.0;
    double lastHostBpm = 120.0;
    double expectedNextBeat = -1.0;
    double hostAnchor = 0.0;       // host position where the clip's beat 0 sits
    double lastHostEnd = -1.0;
    std::atomic<bool> restartInternal { false };
    bool wasPlaying = false;
    std::array<std::array<bool, 128>, 17> sounding {};

    juce::Synthesiser synth;

    void allNotesOff (juce::MidiBuffer& out, int sampleOffset);
    void emitRange (const std::vector<Event>& events, double loopLen, double fromBeat, double toBeat,
                    double samplesPerBeat, juce::MidiBuffer& out, int numSamples);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MelodizerProcessor)
};
