// Renders the editor to PNG files for visual checks (Linux dev tool, not shipped).
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir (argc > 1 ? argv[1] : "/tmp/melodizer-shots");
    outDir.createDirectory();

    // demo melody (C major), with a tempo
    const double m[][3] = { {0,1,64},{1,.5,67},{1.5,.5,69},{2,1,71},{3,1,72},{4,1.5,74},{5.5,.5,72},{6,1,71},{7,1,67},
                            {8,1,69},{9,.5,71},{9.5,.5,72},{10,1,76},{11,1,74},{12,1,72},{13,1,71},{14,2,72} };
    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::tempoMetaEvent (500000), 0);
    for (auto& r : m)
    {
        seq.addEvent (juce::MidiMessage::noteOn (1, (int) r[2], (juce::uint8) 100), r[0] * 960);
        seq.addEvent (juce::MidiMessage::noteOff (1, (int) r[2]), (r[0] + r[1]) * 960);
    }
    juce::MidiFile mf; mf.setTicksPerQuarterNote (960); mf.addTrack (seq);
    auto midi = outDir.getChildFile ("lead_melody.mid");
    { midi.deleteFile(); juce::FileOutputStream os (midi); mf.writeTo (os); }

    auto shoot = [&] (const juce::String& name, std::function<void (MelodizerProcessor&, MelodizerEditor&)> setup) {
        MelodizerProcessor proc;
        juce::String err;
        proc.loadMidiFile (midi, err);
        proc.consumeKeyPromptRequest();
        proc.confirmKey (0, mel::Ionian);
        auto* ed = dynamic_cast<MelodizerEditor*> (proc.createEditor());
        ed->setSize (1200, 760);
        setup (proc, *ed);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::FileOutputStream os (outDir.getChildFile (name + ".png"));
        os.setPosition (0); os.truncate();
        juce::PNGImageFormat().writeImageToStream (img, os);
        delete ed;
        std::printf ("wrote %s\n", name.toRawUTF8());
    };

    auto set = [] (MelodizerProcessor& p, const char* id, float v) {
        auto* prm = p.apvts.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); p.recompute();
    };

    shoot ("01_main", [&] (auto& p, auto& e) { p.dismissSuggestion(); e.debugShow ("card2"); });
    shoot ("02_suggestion", [&] (auto&, auto& e) { e.debugShow ("card2"); });
    shoot ("03_prompt", [&] (auto&, auto& e) { e.debugShow ("prompt"); });
    shoot ("04_export", [&] (auto& p, auto& e) { p.dismissSuggestion(); e.debugShow ("export"); });
    shoot ("05_done", [&] (auto& p, auto& e) { p.dismissSuggestion(); p.setFinished (true); e.debugShow ("card7"); });
    shoot ("06_epic", [&] (auto& p, auto& e) { set (p, "mood", 3); set (p, "doubling", 0.6f); p.dismissSuggestion(); e.debugShow ("card6"); });
    shoot ("07_hypnotic_cz", [&] (auto& p, auto& e) { set (p, "mood", 4); set (p, "pulse", 0.4f); p.setLanguage (1); p.dismissSuggestion(); e.debugShow ("card3"); });
    shoot ("08_help", [&] (auto& p, auto& e) { p.dismissSuggestion(); e.debugShow ("help"); });
    shoot ("09_empty", [&] (auto&, auto&) {});
    // Audio check: internal play for 8 seconds at 120 BPM (16 beats = one loop of the clip)
    {
        MelodizerProcessor proc;
        juce::String err;
        proc.loadMidiFile (midi, err);
        proc.confirmKey (0, mel::Ionian);
        proc.prepareToPlay (48000, 512);
        proc.setInternalPlay (true);
        juce::AudioBuffer<float> buf (2, 512);
        int ons = 0, offs = 0; float peak = 0;
        for (int b = 0; b < 48000 * 8 / 512; ++b)
        {
            juce::MidiBuffer m;
            proc.processBlock (buf, m);
            for (auto meta : m) { auto msg = meta.getMessage(); if (msg.isNoteOn()) ++ons; if (msg.isNoteOff()) ++offs; }
            peak = juce::jmax (peak, buf.getMagnitude (0, 512));
        }
        std::printf ("audio: %d note-ons, %d note-offs in 8 s, peak %.3f\n", ons, offs, peak);
    }
    // Host start in the middle of the song: the clip must still start from its first note.
    {
        struct FakeHead : juce::AudioPlayHead
        {
            double ppq = 6.0;
            juce::Optional<PositionInfo> getPosition() const override
            {
                PositionInfo p; p.setIsPlaying (true); p.setBpm (120.0); p.setPpqPosition (ppq); return p;
            }
        } head;
        MelodizerProcessor proc;
        juce::String err;
        proc.loadMidiFile (midi, err);
        proc.confirmKey (0, mel::Ionian);
        proc.prepareToPlay (48000, 512);
        proc.setPlayHead (&head);
        juce::AudioBuffer<float> buf (2, 512);
        int firstPitch = -1, firstPos = -1;
        for (int b = 0; b < 20 && firstPitch < 0; ++b)
        {
            juce::MidiBuffer m;
            proc.processBlock (buf, m);
            for (auto meta : m) { auto msg = meta.getMessage(); if (msg.isNoteOn() && firstPitch < 0) { firstPitch = msg.getNoteNumber(); firstPos = b * 512 + meta.samplePosition; } }
            head.ppq += 512.0 / 48000.0 * 2.0;
        }
        std::printf ("host start at beat 6: first note %d at sample %d (expected 63 at 0)\n", firstPitch, firstPos);
    }
    return 0;
}
