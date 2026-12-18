#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
// Simple soft preview voice: sine + a touch of 2nd harmonic, ADSR.
struct PreviewSound : juce::SynthesiserSound
{
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

struct PreviewVoice : juce::SynthesiserVoice
{
    bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<PreviewSound*> (s) != nullptr; }

    void startNote (int note, float velocity, juce::SynthesiserSound*, int) override
    {
        phase = 0.0;
        delta = juce::MathConstants<double>::twoPi * juce::MidiMessage::getMidiNoteInHertz (note) / getSampleRate();
        level = 0.16f * (0.35f + 0.65f * velocity);
        adsr.setSampleRate (getSampleRate());
        adsr.setParameters ({ 0.006f, 0.35f, 0.55f, 0.25f });
        adsr.noteOn();
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff) adsr.noteOff();
        else { adsr.reset(); clearCurrentNote(); }
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) override
    {
        if (! isVoiceActive()) return;
        while (--num >= 0)
        {
            const float env = adsr.getNextSample();
            const float v = level * env * (float) (std::sin (phase) + 0.25 * std::sin (2.0 * phase) + 0.08 * std::sin (3.0 * phase));
            for (int ch = 0; ch < out.getNumChannels(); ++ch)
                out.addSample (ch, start, v);
            phase += delta;
            if (phase > juce::MathConstants<double>::twoPi) phase -= juce::MathConstants<double>::twoPi;
            ++start;
            if (! adsr.isActive()) { clearCurrentNote(); break; }
        }
    }

    double phase = 0, delta = 0;
    float level = 0;
    juce::ADSR adsr;
};

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v * 100)) + " %"; });
    auto f01 = [&] (const String& id, const String& name, float def) {
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 1.0f, 0.01f), def, pct));
    };
    auto onoff = [&] (const String& id, const String& name, bool def) {
        l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
    };
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::mood, 1 }, "Mood", StringArray { "Dark", "Happy", "Melancholic", "Epic", "Hypnotic" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::family, 1 }, "Scale family", StringArray { "1", "2", "3", "4" }, 0));
    f01 (ids::amount, "Amount", 0.75f);
    onoff (ids::mapOn, "Mode mapping", true);
    l.add (std::make_unique<AudioParameterInt> (ParameterID { ids::octave, 1 }, "Octave transpose", -2, 2, 0));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { ids::pitch, 1 }, "Global pitch", -12, 12, 0));
    onoff (ids::ceilingOn, "Ceiling on", true);
    l.add (std::make_unique<AudioParameterInt> (ParameterID { ids::ceiling, 1 }, "Ceiling", 48, 96, 84));
    onoff (ids::chromaticOn, "Chromatic on", true);
    f01 (ids::snap, "Chromatic snap", 0.5f);
    f01 (ids::lift, "Lift", 0.4f);
    f01 (ids::endings, "Endings", 0.6f);
    f01 (ids::sigh, "Sigh", 0.4f);
    f01 (ids::stretch, "Stretch", 0.4f);
    f01 (ids::doubling, "Doubling", 0.5f);
    f01 (ids::pedal, "Pedal", 0.3f);
    f01 (ids::pulse, "Pulse", 0.5f);
    onoff (ids::sync, "Sync to host", true);
    onoff (ids::sound, "Preview sound", true);
    onoff (ids::midiOut, "MIDI out", true);
    onoff (ids::inputOn, "Input", true);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::view, 1 }, "Listen", StringArray { "Original", "Processed" }, 1));
    onoff (ids::active, "Active", true);
    return l;
}

const juce::StringArray& allParamIds()
{
    static juce::StringArray a { ids::mood, ids::family, ids::amount, ids::mapOn, ids::octave, ids::pitch, ids::ceilingOn,
                                 ids::ceiling, ids::chromaticOn, ids::snap, ids::lift, ids::endings, ids::sigh, ids::stretch,
                                 ids::doubling, ids::pedal, ids::pulse, ids::view, ids::inputOn };
    return a;
}

juce::String asciiName (juce::String s)
{
    return s.replace (juce::String::fromUTF8 ("\xE2\x99\xAD"), "b").replace (juce::String::fromUTF8 ("\xE2\x99\xAF"), "#");
}
} // namespace

MelodizerProcessor::MelodizerProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MELODIZER", createLayout())
{
    for (auto& id : allParamIds())
        apvts.addParameterListener (id, this);

    for (int i = 0; i < 8; ++i) synth.addVoice (new PreviewVoice());
    synth.addSound (new PreviewSound());

    playData = std::make_shared<PlayData>();
}

MelodizerProcessor::~MelodizerProcessor()
{
    for (auto& id : allParamIds())
        apvts.removeParameterListener (id, this);
}

bool MelodizerProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void MelodizerProcessor::prepareToPlay (double sr, int)
{
    sampleRateHz = sr;
    synth.setCurrentPlaybackSampleRate (sr);
    resetRequested = true;
}

// ---------------------------------------------------------------- parameters → recompute
void MelodizerProcessor::parameterChanged (const juce::String&, float) { triggerAsyncUpdate(); }
void MelodizerProcessor::handleAsyncUpdate() { recompute(); }

mel::Settings MelodizerProcessor::currentSettings() const
{
    auto get = [this] (const juce::String& id) { return apvts.getRawParameterValue (id)->load(); };
    mel::Settings s;
    s.mood = (mel::Mood) juce::roundToInt (get (ids::mood));
    s.family = juce::roundToInt (get (ids::family));
    s.amount = get (ids::amount);
    s.root = root;
    s.sourceScale = scale;
    s.mapOn = get (ids::mapOn) > 0.5f;
    s.octave = juce::roundToInt (get (ids::octave));
    s.pitch = juce::roundToInt (get (ids::pitch));
    s.ceilingOn = get (ids::ceilingOn) > 0.5f;
    s.ceiling = juce::roundToInt (get (ids::ceiling));
    s.chromaticOn = get (ids::chromaticOn) > 0.5f;
    s.snap = get (ids::snap);
    s.lift = get (ids::lift);
    s.endings = get (ids::endings);
    s.sigh = get (ids::sigh);
    s.stretch = get (ids::stretch);
    s.doubling = get (ids::doubling);
    s.pedal = get (ids::pedal);
    s.pulse = get (ids::pulse);
    return s;
}

void MelodizerProcessor::recompute()
{
    auto s = currentSettings();
    if (previewingSuggestion && shownSuggestion.valid)
        s.pitch = shownSuggestion.newPitch;
    if (apvts.getRawParameterValue (ids::inputOn)->load() < 0.5f)
        s.mapOn = false, s.octave = 0, s.pitch = 0;

    result = mel::process (sourceNotes, s);

    if (! previewingSuggestion)
    {
        const auto key = juce::String (loadCounter) + "/" + juce::String ((int) s.mood);
        if (keyConfirmed && result.suggestion.valid && dismissedFor != key)
            shownSuggestion = result.suggestion;
        else
            shownSuggestion = {};
    }

    publishPlayback();
    sendChangeMessage();
}

void MelodizerProcessor::publishPlayback()
{
    auto data = std::make_shared<PlayData>();
    data->loopLength = mel::clipLengthBeats (sourceNotes);

    auto add = [] (std::vector<Event>& v, const mel::Note& n) {
        const double end = n.start + std::max (0.02, n.length - 0.01);
        v.push_back ({ n.start, n.pitch, n.velocity, n.channel, true });
        v.push_back ({ end, n.pitch, 0, n.channel, false });
    };
    for (auto& n : sourceNotes) add (data->original, n);
    for (auto& o : result.notes) add (data->processed, o.note);
    auto sorter = [] (const Event& a, const Event& b) { return a.beat != b.beat ? a.beat < b.beat : (! a.on && b.on); };
    std::sort (data->original.begin(), data->original.end(), sorter);
    std::sort (data->processed.begin(), data->processed.end(), sorter);

    const juce::SpinLock::ScopedLockType sl (playLock);
    playData = std::move (data);
    resetRequested = true;
}

// ---------------------------------------------------------------- key + suggestion
void MelodizerProcessor::confirmKey (int newRoot, int newScale)
{
    root = juce::jlimit (0, 11, newRoot);
    scale = juce::jlimit (0, (int) mel::NumScales - 1, newScale);
    keyConfirmed = true;
    recompute();
}

void MelodizerProcessor::previewSuggestion (bool on)
{
    if (! shownSuggestion.valid) return;
    previewingSuggestion = on;
    recompute();
}

void MelodizerProcessor::applySuggestion()
{
    if (! shownSuggestion.valid) return;
    const int newPitch = shownSuggestion.newPitch;
    previewingSuggestion = false;
    dismissedFor = juce::String (loadCounter) + "/" + juce::String (juce::roundToInt (apvts.getRawParameterValue (ids::mood)->load()));
    shownSuggestion = {};
    if (auto* p = apvts.getParameter (ids::pitch))
        p->setValueNotifyingHost (p->convertTo0to1 ((float) newPitch));
    recompute();
}

void MelodizerProcessor::dismissSuggestion()
{
    previewingSuggestion = false;
    dismissedFor = juce::String (loadCounter) + "/" + juce::String (juce::roundToInt (apvts.getRawParameterValue (ids::mood)->load()));
    shownSuggestion = {};
    recompute();
}

// ---------------------------------------------------------------- MIDI file
bool MelodizerProcessor::loadMidiFile (const juce::File& file, juce::String& error)
{
    juce::MemoryBlock data;
    if (! file.loadFileAsData (data)) { error = "Could not read the file."; return false; }
    if (! parseMidi (data, error)) return false;

    midiData = std::move (data);
    clipName = file.getFileNameWithoutExtension();
    ++loadCounter;
    keyCandidates = mel::detectKey (sourceNotes);
    if (! keyCandidates.empty()) { root = keyCandidates[0].root; scale = keyCandidates[0].scale; }
    keyConfirmed = false;
    keyPromptRequested = true;
    previewingSuggestion = false;
    shownSuggestion = {};
    finished = false;
    recompute();
    return true;
}

bool MelodizerProcessor::parseMidi (const juce::MemoryBlock& data, juce::String& error)
{
    juce::MemoryInputStream in (data, false);
    juce::MidiFile mf;
    if (! mf.readFrom (in)) { error = "This is not a valid MIDI file."; return false; }

    const short tf = mf.getTimeFormat();
    if (tf <= 0)
    {
        // SMPTE timing: convert to seconds and treat as 120 BPM.
        mf.convertTimestampTicksToSeconds();
        ticksPerQuarter = -1.0;
    }
    else
        ticksPerQuarter = tf;

    clipBpm = 120.0;
    std::vector<TrackInfo> found;
    for (int t = 0; t < mf.getNumTracks(); ++t)
    {
        auto* seq = mf.getTrack (t);
        TrackInfo info;
        info.index = t;
        for (auto* e : *seq)
        {
            const auto& m = e->message;
            if (m.isNoteOn()) ++info.noteCount;
            if (m.isTrackNameEvent() && info.name.isEmpty()) info.name = m.getTextFromTextMetaEvent();
            if (m.isTempoMetaEvent() && clipBpm == 120.0 && m.getTempoSecondsPerQuarterNote() > 0)
                clipBpm = 60.0 / m.getTempoSecondsPerQuarterNote();
        }
        if (info.noteCount > 0)
        {
            if (info.name.isEmpty()) info.name = "Track " + juce::String (t + 1);
            found.push_back (info);
        }
    }
    if (found.empty()) { error = "The MIDI file has no notes."; return false; }

    parsedFile = mf;
    tracks = found;
    trackIndex = 0;
    for (size_t i = 1; i < tracks.size(); ++i)
        if (tracks[i].noteCount > tracks[(size_t) trackIndex].noteCount) trackIndex = (int) i;
    extractTrack();
    return true;
}

void MelodizerProcessor::extractTrack()
{
    sourceNotes.clear();
    if (tracks.empty()) return;
    juce::MidiMessageSequence seq (*parsedFile.getTrack (tracks[(size_t) trackIndex].index));
    seq.updateMatchedPairs();

    auto toBeats = [this] (double t) { return ticksPerQuarter > 0 ? t / ticksPerQuarter : t * clipBpm / 60.0; };
    double first = 1e12;
    for (int i = 0; i < seq.getNumEvents(); ++i)
    {
        auto* e = seq.getEventPointer (i);
        if (! e->message.isNoteOn()) continue;
        mel::Note n;
        n.start = toBeats (e->message.getTimeStamp());
        const double off = e->noteOffObject != nullptr ? toBeats (e->noteOffObject->message.getTimeStamp()) : n.start + 0.25;
        n.length = std::max (0.03, off - n.start);
        n.pitch = e->message.getNoteNumber();
        n.velocity = std::max (1, (int) e->message.getVelocity());
        n.channel = e->message.getChannel();
        sourceNotes.push_back (n);
        first = std::min (first, n.start);
    }
    // Start the clip at the bar that holds the first note.
    const double barStart = std::floor (first / 4.0) * 4.0;
    for (auto& n : sourceNotes) n.start -= barStart;
}

void MelodizerProcessor::setTrackIndex (int index)
{
    if (index < 0 || index >= (int) tracks.size() || index == trackIndex) return;
    trackIndex = index;
    extractTrack();
    keyCandidates = mel::detectKey (sourceNotes);
    ++loadCounter;
    keyConfirmed = false;
    keyPromptRequested = true;
    recompute();
}

// ---------------------------------------------------------------- export
juce::String MelodizerProcessor::exportFileName() const
{
    auto base = clipName.isNotEmpty() ? clipName : juce::String ("melody");
    auto name = base + " - " + asciiName (juce::String::fromUTF8 (result.resultName().c_str())) + ".mid";
    return juce::File::createLegalFileName (name);
}

juce::MidiFile MelodizerProcessor::buildMidiFile() const
{
    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::textMetaEvent (3, "MELODIZER"), 0);
    seq.addEvent (juce::MidiMessage::tempoMetaEvent ((int) std::lround (60000000.0 / clipBpm)), 0);
    seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0);
    const double tpq = 960.0;
    for (auto& o : result.notes)
    {
        const auto& n = o.note;
        seq.addEvent (juce::MidiMessage::noteOn (n.channel, n.pitch, (juce::uint8) juce::jlimit (1, 127, n.velocity)), n.start * tpq);
        seq.addEvent (juce::MidiMessage::noteOff (n.channel, n.pitch), (n.start + n.length) * tpq);
    }
    seq.updateMatchedPairs();
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (960);
    mf.addTrack (seq);
    return mf;
}

bool MelodizerProcessor::saveExportTo (const juce::File& target) const
{
    auto mf = buildMidiFile();
    target.deleteFile();
    juce::FileOutputStream out (target);
    return out.openedOk() && mf.writeTo (out);
}

juce::File MelodizerProcessor::writeExportFile() const
{
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("MELODIZER");
    dir.createDirectory();
    auto f = dir.getChildFile (exportFileName());
    saveExportTo (f);
    return f;
}

void MelodizerProcessor::setFinished (bool shouldBeFinished)
{
    finished = shouldBeFinished;
    if (shouldBeFinished) internalPlaying = false;
    resetRequested = true;
    sendChangeMessage();
}

void MelodizerProcessor::setInternalPlay (bool shouldPlay)
{
    restartInternal = true;   // the audio thread rewinds to the clip's start
    internalPlaying = shouldPlay;
    resetRequested = true;
    sendChangeMessage();
}

// ---------------------------------------------------------------- audio
void MelodizerProcessor::allNotesOff (juce::MidiBuffer& out, int offset)
{
    for (int ch = 1; ch <= 16; ++ch)
        for (int p = 0; p < 128; ++p)
            if (sounding[(size_t) ch][(size_t) p])
            {
                out.addEvent (juce::MidiMessage::noteOff (ch, p), offset);
                sounding[(size_t) ch][(size_t) p] = false;
            }
}

void MelodizerProcessor::emitRange (const std::vector<Event>& events, double loopLen, double from, double to,
                                    double samplesPerBeat, juce::MidiBuffer& out, int numSamples)
{
    // [from, to) may wrap around the loop end.
    auto emitWindow = [&] (double a, double b, double beatOffset) {
        auto it = std::lower_bound (events.begin(), events.end(), a, [] (const Event& e, double v) { return e.beat < v; });
        for (; it != events.end() && it->beat < b; ++it)
        {
            const int pos = juce::jlimit (0, numSamples - 1, (int) ((it->beat - a + beatOffset) * samplesPerBeat));
            const int ch = juce::jlimit (1, 16, it->channel);
            if (it->on)
            {
                if (sounding[(size_t) ch][(size_t) it->pitch]) out.addEvent (juce::MidiMessage::noteOff (ch, it->pitch), pos);
                out.addEvent (juce::MidiMessage::noteOn (ch, it->pitch, (juce::uint8) juce::jlimit (1, 127, it->velocity)), pos);
                sounding[(size_t) ch][(size_t) it->pitch] = true;
            }
            else if (sounding[(size_t) ch][(size_t) it->pitch])
            {
                out.addEvent (juce::MidiMessage::noteOff (ch, it->pitch), pos);
                sounding[(size_t) ch][(size_t) it->pitch] = false;
            }
        }
    };

    const double a = std::fmod (std::fmod (from, loopLen) + loopLen, loopLen);
    const double len = to - from;
    if (a + len <= loopLen)
        emitWindow (a, a + len, 0.0);
    else
    {
        emitWindow (a, loopLen, 0.0);
        allNotesOff (out, juce::jlimit (0, numSamples - 1, (int) ((loopLen - a) * samplesPerBeat)));
        emitWindow (0.0, a + len - loopLen, loopLen - a);
    }
}

void MelodizerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    midi.clear();   // incoming notes are not used: the plugin plays its own clip

    juce::MidiBuffer out;

    std::shared_ptr<const PlayData> data;
    {
        const juce::SpinLock::ScopedTryLockType sl (playLock);
        if (sl.isLocked()) data = playData;
    }

    const bool active = apvts.getRawParameterValue (ids::active)->load() > 0.5f && ! finished.load();
    const bool sync = apvts.getRawParameterValue (ids::sync)->load() > 0.5f;

    bool hostPlaying = false;
    double hostBeat = 0.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm()) lastHostBpm = *bpm;
            hostPlaying = pos->getIsPlaying();
            if (auto ppq = pos->getPpqPosition()) hostBeat = *ppq;
        }

    const bool useHost = sync && hostPlaying;
    const bool useInternal = ! useHost && internalPlaying.load();
    const bool playingNow = active && data != nullptr && ! data->processed.empty() && (useHost || useInternal);

    if (resetRequested.exchange (false) || ! playingNow)
    {
        allNotesOff (out, 0);
        expectedNextBeat = -1.0;
    }

    if (playingNow)
    {
        const double bpm = useHost ? lastHostBpm : (wrapperType == wrapperType_Standalone ? clipBpm : lastHostBpm);
        const double samplesPerBeat = sampleRateHz * 60.0 / juce::jmax (20.0, bpm);
        const double blockBeats = numSamples / samplesPerBeat;
        // The clip always starts from its beginning when playback starts, and again whenever
        // the host jumps (a new start position, or a DAW loop going round).
        if (useHost)
        {
            const bool jumped = lastHostEnd >= 0.0 && std::abs (hostBeat - lastHostEnd) > 1e-3;
            if (! wasPlaying || jumped)
            {
                hostAnchor = hostBeat;
                allNotesOff (out, 0);
            }
            lastHostEnd = hostBeat + blockBeats;
        }
        else
        {
            lastHostEnd = -1.0;
            if (restartInternal.exchange (false) || ! wasPlaying) internalBeat = 0.0;
        }
        const double from = useHost ? hostBeat - hostAnchor : internalBeat;

        if (expectedNextBeat >= 0.0 && std::abs (from - expectedNextBeat) > 1e-3)
            allNotesOff (out, 0);   // position jumped

        const bool original = apvts.getRawParameterValue (ids::view)->load() < 0.5f;
        emitRange (original ? data->original : data->processed, data->loopLength, from, from + blockBeats, samplesPerBeat, out, numSamples);

        expectedNextBeat = from + blockBeats;
        if (useInternal) internalBeat += blockBeats;
        playheadBeat = std::fmod (std::fmod (from, data->loopLength) + data->loopLength, data->loopLength);
    }
    else
        lastHostEnd = -1.0;
    playheadActive = playingNow;
    wasPlaying = playingNow;

    if (apvts.getRawParameterValue (ids::sound)->load() > 0.5f)
        synth.renderNextBlock (buffer, out, 0, numSamples);
    else
        synth.allNotesOff (0, false);

    if (apvts.getRawParameterValue (ids::midiOut)->load() > 0.5f)
        midi.swapWith (out);
}

// ---------------------------------------------------------------- state
void MelodizerProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    juce::ValueTree clip ("CLIP");
    clip.setProperty ("data", midiData.toBase64Encoding(), nullptr);
    clip.setProperty ("name", clipName, nullptr);
    clip.setProperty ("track", trackIndex, nullptr);
    clip.setProperty ("root", root, nullptr);
    clip.setProperty ("scale", scale, nullptr);
    clip.setProperty ("keyConfirmed", keyConfirmed, nullptr);
    clip.setProperty ("lang", language, nullptr);
    clip.setProperty ("finished", finished.load(), nullptr);
    state.removeChild (state.getChildWithName ("CLIP"), nullptr);
    state.appendChild (clip, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void MelodizerProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr) return;
    auto state = juce::ValueTree::fromXml (*xml);
    if (! state.isValid()) return;

    auto clip = state.getChildWithName ("CLIP");
    state.removeChild (clip, nullptr);
    apvts.replaceState (state);

    if (clip.isValid())
    {
        language = clip.getProperty ("lang", 0);
        juce::MemoryBlock mb;
        if (mb.fromBase64Encoding (clip.getProperty ("data").toString()) && mb.getSize() > 0)
        {
            juce::String err;
            if (parseMidi (mb, err))
            {
                midiData = mb;
                clipName = clip.getProperty ("name").toString();
                const int t = clip.getProperty ("track", 0);
                if (t >= 0 && t < (int) tracks.size()) { trackIndex = t; extractTrack(); }
                keyCandidates = mel::detectKey (sourceNotes);
                root = clip.getProperty ("root", 0);
                scale = clip.getProperty ("scale", (int) mel::Ionian);
                keyConfirmed = clip.getProperty ("keyConfirmed", false);
                ++loadCounter;
            }
        }
        finished = (bool) clip.getProperty ("finished", false);
    }
    recompute();
}

juce::AudioProcessorEditor* MelodizerProcessor::createEditor() { return new MelodizerEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MelodizerProcessor(); }
