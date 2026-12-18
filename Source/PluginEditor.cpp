#include "PluginEditor.h"
#include "UI/Strings.h"

#if JucePlugin_Build_Standalone
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif

using namespace theme;
using text::tr;
using text::u8;

namespace
{
// ---------------------------------------------------------------- helpers
#if JucePlugin_Build_Standalone
juce::StandalonePluginHolder* standaloneHolder()
{
    return juce::JUCEApplicationBase::isStandaloneApp() ? juce::StandalonePluginHolder::getInstance() : nullptr;
}
#else
void* standaloneHolder() { return nullptr; }
#endif

bool isStandalone() { return juce::JUCEApplicationBase::isStandaloneApp(); }


void setParam (MelodizerProcessor& p, const juce::String& id, float realValue)
{
    if (auto* prm = p.apvts.getParameter (id))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (realValue));
        prm->endChangeGesture();
    }
}

float getParam (MelodizerProcessor& p, const juce::String& id) { return p.apvts.getRawParameterValue (id)->load(); }

juce::String signedSt (int v) { return v > 0 ? "+" + juce::String (v) : v < 0 ? juce::String::fromUTF8 ("\xE2\x88\x92") + juce::String (-v) : juce::String ("0"); }
juce::String pct (float v) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }

void styleButton (juce::Button& b, const char* style, float fontSize = 13.0f, bool bold = false, float radius = 8.0f)
{
    b.getProperties().set ("style", style);
    b.getProperties().set ("fontSize", fontSize);
    b.getProperties().set ("bold", bold);
    b.getProperties().set ("radius", radius);
    b.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    b.setMouseClickGrabsKeyboardFocus (false);   // keeps the space bar for play / pause
}

void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour fill, juce::Colour stroke, float radius)
{
    g.setColour (fill);
    g.fillRoundedRectangle (r, radius);
    g.setColour (stroke);
    g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
}

struct SlotDef
{
    const char* titleKey;
    juce::String param;
    const char* labelKey;
    std::function<juce::String (float)> fmt;
    juce::String toggleParam;
    const char* descKey;
};

std::array<SlotDef, 2> slotsFor (mel::Mood m)
{
    auto pctFmt = [] (float v) { return pct (v); };
    auto noteFmt = [] (float v) { return u8 (mel::noteName (juce::roundToInt (v))); };
    SlotDef chromatic { "chromatic", ids::snap, "snap", pctFmt, ids::chromaticOn, "d.chromatic" };
    switch (m)
    {
        case mel::Mood::Dark:        return {{ { "ceiling", ids::ceiling, "foldAbove", noteFmt, ids::ceilingOn, "d.ceiling" }, chromatic }};
        case mel::Mood::Happy:       return {{ { "lift", ids::lift, "amount", pctFmt, {}, "d.lift" }, chromatic }};
        case mel::Mood::Melancholic: return {{ { "endings", ids::endings, "amount", pctFmt, {}, "d.endings" }, { "sigh", ids::sigh, "amount", pctFmt, {}, "d.sigh" } }};
        case mel::Mood::Epic:        return {{ { "stretch", ids::stretch, "amount", pctFmt, {}, "d.stretch" }, { "doubling", ids::doubling, "amount", pctFmt, {}, "d.doubling" } }};
        case mel::Mood::Hypnotic:    return {{ { "pedal", ids::pedal, "amount", pctFmt, {}, "d.pedal" }, { "pulse", ids::pulse, "amount", pctFmt, {}, "d.pulse" } }};
    }
    return {{ chromatic, chromatic }};
}

// ---------------------------------------------------------------- icon buttons
struct IconButton : juce::Button
{
    enum Kind { Power, Play, Help, Close, Grip, Gear };
    IconButton (Kind k) : juce::Button ({}), kind (k)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setMouseClickGrabsKeyboardFocus (false);
    }
    Kind kind;
    bool playing = false;

    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        if (kind == Play)
        {
            g.setColour (over ? accent.brighter (0.1f) : accent);
            g.fillRoundedRectangle (r, 10.0f);
            g.setColour (juce::Colours::white);
            auto c = r.getCentre();
            if (playing) g.fillRoundedRectangle (juce::Rectangle<float> (12, 12).withCentre (c), 2.0f);
            else
            {
                juce::Path p;
                p.addTriangle (c.x - 5, c.y - 7, c.x - 5, c.y + 7, c.x + 7, c.y);
                g.fillPath (p);
            }
        }
        else if (kind == Close)
        {
            auto c = r.getCentre();
            g.setColour (over ? ink : muted);
            g.drawLine (c.x - 5, c.y - 5, c.x + 5, c.y + 5, 1.6f);
            g.drawLine (c.x + 5, c.y - 5, c.x - 5, c.y + 5, 1.6f);
        }
        else
        {
            drawPanel (g, r, over ? seg.brighter (0.1f) : seg, border, 10.0f);
            auto c = r.getCentre();
            g.setColour (getToggleState() || kind != Power ? ink : faint);
            if (kind == Power)
            {
                juce::Path p;
                p.addCentredArc (c.x, c.y + 1, 7, 7, 0, 0.75f, juce::MathConstants<float>::twoPi - 0.75f, true);
                g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.drawLine (c.x, c.y - 7, c.x, c.y - 1, 1.6f);
            }
            else if (kind == Gear)
            {
                juce::Path p;
                for (int i = 0; i < 8; ++i)
                {
                    const float a = juce::MathConstants<float>::twoPi * (float) i / 8.0f;
                    p.startNewSubPath (c.x + 5.5f * std::sin (a), c.y - 5.5f * std::cos (a));
                    p.lineTo (c.x + 8.5f * std::sin (a), c.y - 8.5f * std::cos (a));
                }
                g.strokePath (p, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.drawEllipse (juce::Rectangle<float> (12, 12).withCentre (c), 1.8f);
            }
            else if (kind == Help)
            {
                g.setFont (ui (15.0f, true));
                g.drawText ("?", r, juce::Justification::centred);
            }
        }
        if (hasKeyboardFocus (false))
        {
            g.setColour (accentTx);
            g.drawRoundedRectangle (r.expanded (1.5f), 11.0f, 1.5f);
        }
    }
};

// ---------------------------------------------------------------- card
class Card : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum Kind { Text, Knob, Segments };

    Card()
    {
        knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        knob.getProperties().set ("thickness", 3.5);
        knob.onValueChange = [this] { repaint(); };
        addChildComponent (knob);
        addChildComponent (toggle);
        for (int i = 0; i < 5; ++i)
        {
            auto* b = segs.add (new juce::TextButton (signedSt (i - 2)));
            styleButton (*b, "seg", 11.0f, false, 5.0f);
            b->getProperties().set ("mono", true);
            addChildComponent (b);
        }
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void setKind (Kind k)
    {
        kind = k;
        knob.setVisible (k == Knob);
        for (auto* b : segs) b->setVisible (k == Segments);
        resized();
    }

    void attachKnob (juce::AudioProcessorValueTreeState& st, const juce::String& id, std::function<juce::String (float)> f)
    {
        knobAttach.reset();
        knobAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, id, knob);
        if (auto* prm = st.getParameter (id))
            knob.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
        fmt = std::move (f);
        setKind (Knob);
        repaint();
    }

    void attachToggle (juce::AudioProcessorValueTreeState& st, const juce::String& id)
    {
        toggleAttach.reset();
        toggle.setVisible (id.isNotEmpty());
        if (id.isNotEmpty())
            toggleAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, id, toggle);
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        drawPanel (g, r, selected ? cardSel : panel, selected ? accent : border, 12.0f);

        g.setFont (ui (13.0f, true));
        g.setColour (ink);
        auto titleArea = juce::Rectangle<float> (4, 10, r.getWidth() - 8, 20);
        g.drawFittedText (title, titleArea.toNearestInt(), juce::Justification::centred, 1, 0.85f);
        if (dot)
        {
            const float tw = juce::jmin (titleArea.getWidth(), g.getCurrentFont().getStringWidthFloat (title));
            g.setColour (amber);
            g.fillEllipse (r.getCentreX() + tw * 0.5f + 5.0f, 17.0f, 7.0f, 7.0f);
        }

        if (kind == Text)
        {
            g.setColour (accentTx);
            g.setFont (ui (bigSize, true));
            g.drawFittedText (big, juce::Rectangle<int> (6, 42, getWidth() - 12, 40), juce::Justification::centred, 1, 0.7f);
        }
        if (kind == Segments)
        {
            g.setColour (bg);
            g.fillRoundedRectangle (segArea.toFloat(), 8.0f);
            g.setColour (border);
            g.drawRoundedRectangle (segArea.toFloat().reduced (0.5f), 8.0f, 1.0f);
        }

        g.setFont (ui (11.0f));
        g.setColour (muted);
        g.drawFittedText (label, juce::Rectangle<int> (4, 104, getWidth() - 8, 16), juce::Justification::centred, 1, 0.8f);
        g.setFont (mono (12.0f));
        g.setColour (ink);
        const auto v = kind == Knob && fmt ? fmt ((float) knob.getValue()) : value;
        g.drawFittedText (v, juce::Rectangle<int> (4, 124, getWidth() - 8, 18), juce::Justification::centred, 1, 0.75f);
    }

    void resized() override
    {
        knob.setBounds (getWidth() / 2 - 28, 38, 56, 56);
        toggle.setBounds (getWidth() / 2 - 20, getHeight() - 32, 40, 22);
        const int bw = juce::jmin (22, (getWidth() - 22) / 5);
        segArea = juce::Rectangle<int> (0, 0, bw * 5 + 2 * 4 + 8, 34).withCentre ({ getWidth() / 2, 66 });
        for (int i = 0; i < 5; ++i)
            segs[i]->setBounds (segArea.getX() + 4 + i * (bw + 2), segArea.getY() + 3, bw, 28);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (e.mouseWasClicked() && onSelect) onSelect();
    }

    Kind kind = Text;
    juce::String title, big, label, value;
    float bigSize = 17.0f;
    bool selected = false, dot = false;
    std::function<void()> onSelect;
    std::function<juce::String (float)> fmt;

    juce::Slider knob;
    juce::ToggleButton toggle;
    juce::OwnedArray<juce::TextButton> segs;
    juce::Rectangle<int> segArea;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> knobAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> toggleAttach;
};

// ---------------------------------------------------------------- piano roll
class PianoRoll : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit PianoRoll (MelodizerProcessor& p) : proc (p) {}

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (bg);
        g.fillRoundedRectangle (r, 10.0f);
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip;
        clip.addRoundedRectangle (r, 10.0f);
        g.reduceClipRegion (clip);

        if (! proc.hasClip())
        {
            g.setColour (dragOver ? accentTx : muted);
            g.setFont (ui (15.0f, true));
            g.drawText (tr ("dropHint"), r.withTrimmedBottom (20), juce::Justification::centred);
            g.setFont (ui (12.0f));
            g.setColour (faint);
            g.drawText (".mid / .midi", r.withTrimmedTop (30), juce::Justification::centred);
            if (dragOver)
            {
                g.setColour (accent);
                g.drawRoundedRectangle (r.reduced (2), 10.0f, 2.0f);
            }
            return;
        }

        const bool processed = getParam (proc, ids::view) > 0.5f;
        const auto& src = proc.getSourceNotes();
        const auto& res = proc.getResult().notes;
        const double len = proc.getClipLength();

        int lo = 127, hi = 0;
        for (auto& n : src) { lo = juce::jmin (lo, n.pitch); hi = juce::jmax (hi, n.pitch); }
        if (processed) for (auto& o : res) { lo = juce::jmin (lo, o.note.pitch); hi = juce::jmax (hi, o.note.pitch); }
        lo -= 2; hi += 2;
        if (hi - lo < 14) { const int pad = (14 - (hi - lo)) / 2; lo -= pad; hi = lo + 14; }
        const float rows = (float) (hi - lo + 1);
        const float rh = r.getHeight() / rows;
        const float kw = 34.0f;
        auto notesArea = r.withTrimmedLeft (kw + 2);

        for (int p = hi; p >= lo; --p)
        {
            const bool black = juce::MidiMessage::isMidiNoteBlack (p);
            const float y = (float) (hi - p) * rh;
            g.setColour (black ? juce::Colour (0xff1b1925) : juce::Colour (0xffcfcadb));
            g.fillRect (0.0f, y, kw, rh - 1.0f);
            g.setColour (black ? juce::Colour (0xff0a090d) : juce::Colour (0xff100e15));
            g.fillRect (notesArea.getX(), y, notesArea.getWidth(), rh);
            if (p % 12 == 0 && rh >= 7.0f)
            {
                g.setColour (juce::Colour (0xff4a4458));
                g.setFont (mono (juce::jmin (9.0f, rh - 1.0f)));
                g.drawText (u8 (mel::noteName (p)), juce::Rectangle<float> (0, y, kw - 3, rh), juce::Justification::centredRight);
            }
        }

        auto xOf = [&] (double beat) { return notesArea.getX() + (float) (beat / len) * notesArea.getWidth(); };
        for (int b = 1; b < (int) len; ++b)
        {
            g.setColour (b % 4 == 0 ? juce::Colour (0xff2e2a3a) : juce::Colour (0xff18161f));
            g.fillRect (xOf (b), 0.0f, 1.0f, r.getHeight());
        }
        g.setFont (mono (10.0f));
        g.setColour (juce::Colour (0xff8a859b));
        for (int bar = 0; bar * 4 < (int) len; ++bar)
            if (len <= 64 || bar % 2 == 0)
                g.drawText (juce::String (bar + 1), juce::Rectangle<float> (xOf (bar * 4) + 6, 4, 30, 14), juce::Justification::centredLeft);

        auto noteRect = [&] (const mel::Note& n) {
            return juce::Rectangle<float> (xOf (n.start), (float) (hi - n.pitch) * rh + 1.0f,
                                           juce::jmax (3.0f, xOf (n.start + n.length) - xOf (n.start) - 2.0f), juce::jmax (2.0f, rh - 2.0f));
        };

        if (! processed)
        {
            g.setColour (juce::Colour (0xff8a859b));
            for (auto& n : src) g.fillRoundedRectangle (noteRect (n), 3.0f);
        }
        else
        {
            const float dashes[] = { 3.0f, 2.0f };
            g.setColour (faint);
            for (auto& o : res)
                if (o.changed && o.sourceIndex >= 0 && o.sourceIndex < (int) src.size())
                {
                    juce::Path p;
                    p.addRoundedRectangle (noteRect (src[(size_t) o.sourceIndex]), 3.0f);
                    juce::Path dashed;
                    juce::PathStrokeType (1.0f).createDashedStroke (dashed, p, dashes, 2);
                    g.fillPath (dashed);
                }
            for (auto& o : res)
            {
                auto nr = noteRect (o.note);
                if (o.added())
                {
                    g.setColour (accentTx.withAlpha (0.35f));
                    g.fillRoundedRectangle (nr, 3.0f);
                    g.setColour (accentTx.withAlpha (0.8f));
                    g.drawRoundedRectangle (nr, 3.0f, 1.0f);
                }
                else
                {
                    g.setColour (o.changed ? accentLt : juce::Colour (0xff5b4a91));
                    g.fillRoundedRectangle (nr, 3.0f);
                }
            }
        }

        if (proc.isPlayheadActive())
        {
            g.setColour (ink);
            g.fillRect (xOf (proc.getPlayheadBeat()), 0.0f, 2.0f, r.getHeight());
        }
    }

    MelodizerProcessor& proc;
    bool dragOver = false;
};

// ---------------------------------------------------------------- overlays
class Overlay : public juce::Component
{
public:
    Overlay() { setInterceptsMouseClicks (true, true); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xc7060509));
        drawPanel (g, dialog.toFloat(), panel, juce::Colour (0xff3b3354), 16.0f);
        paintDialog (g);
    }
    virtual void paintDialog (juce::Graphics&) {}
    juce::Rectangle<int> dialog;
};

class KeyPrompt : public Overlay
{
public:
    explicit KeyPrompt (MelodizerProcessor& p) : proc (p)
    {
        for (int i = 0; i < 12; ++i) rootBox.addItem (u8 (mel::rootName (i)), i + 1);
        for (size_t i = 0; i < mel::kSourceScales.size(); ++i) scaleBox.addItem (u8 (mel::sourceScaleLabel (mel::kSourceScales[i])), (int) i + 1);
        rootBox.onChange = [this] { pRoot = rootBox.getSelectedId() - 1; repaint(); };
        scaleBox.onChange = [this] { pScale = mel::kSourceScales[(size_t) juce::jmax (0, scaleBox.getSelectedId() - 1)]; repaint(); };
        addAndMakeVisible (rootBox);
        addAndMakeVisible (scaleBox);
        styleButton (cancel, "ghost");
        styleButton (apply, "primary", 13.0f, true, 9.0f);
        cancel.onClick = [this] { proc.confirmKey (proc.getRoot(), proc.getScale()); setVisible (false); };
        apply.onClick = [this] { proc.confirmKey (pRoot, pScale); setVisible (false); };
        addAndMakeVisible (cancel);
        addAndMakeVisible (apply);
        for (int i = 0; i < 4; ++i)
        {
            auto* b = cands.add (new juce::TextButton());
            styleButton (*b, "family", 13.0f, false, 9.0f);
            b->setButtonText ({});
            b->onClick = [this, i] {
                auto& c = proc.getKeyCandidates();
                if (i < (int) c.size()) setChoice (c[(size_t) i].root, c[(size_t) i].scale);
            };
            addAndMakeVisible (b);
        }
    }

    std::function<void()> onOpen;

    void open()
    {
        if (onOpen) onOpen();
        setChoice (proc.getRoot(), proc.getScale());
        refreshText();
        setVisible (true);
        toFront (true);
    }

    void setChoice (int r, int s)
    {
        pRoot = r; pScale = s;
        rootBox.setSelectedId (r + 1, juce::dontSendNotification);
        for (size_t i = 0; i < mel::kSourceScales.size(); ++i)
            if (mel::kSourceScales[i] == s) scaleBox.setSelectedId ((int) i + 1, juce::dontSendNotification);
        auto& c = proc.getKeyCandidates();
        for (int i = 0; i < cands.size(); ++i)
            cands[i]->setToggleState (i < (int) c.size() && c[(size_t) i].root == r && c[(size_t) i].scale == s, juce::dontSendNotification);
        repaint();
    }

    void refreshText()
    {
        cancel.setButtonText (tr ("cancel"));
        apply.setButtonText (tr ("applyKey"));
        auto& c = proc.getKeyCandidates();
        for (int i = 0; i < cands.size(); ++i) cands[i]->setVisible (i < (int) c.size());
    }

    void resized() override
    {
        dialog = juce::Rectangle<int> (480, 530).withCentre (getLocalBounds().getCentre());
        auto d = dialog.reduced (26);
        int y = d.getY() + 118;
        for (auto* b : cands) { b->setBounds (d.getX(), y, d.getWidth(), 42); y += 48; }
        rootBox.setBounds (d.getX(), dialog.getBottom() - 132, d.getWidth() / 2 - 5, 36);
        scaleBox.setBounds (d.getX() + d.getWidth() / 2 + 5, dialog.getBottom() - 132, d.getWidth() / 2 - 5, 36);
        apply.setBounds (d.getRight() - 130, dialog.getBottom() - 66, 130, 40);
        cancel.setBounds (apply.getX() - 110, dialog.getBottom() - 66, 100, 40);
    }

    void paintDialog (juce::Graphics& g) override
    {
        auto d = dialog.reduced (26);
        g.setFont (mono (10.0f));
        g.setColour (accentTx);
        g.drawText (tr ("analysisDone"), d.getX(), d.getY(), 300, 14, juce::Justification::left);
        g.setFont (ui (21.0f, true));
        g.setColour (ink);
        g.drawText (tr ("chooseKey"), d.getX(), d.getY() + 20, d.getWidth(), 28, juce::Justification::left);
        auto body = tr ("chooseKeyBody").replace ("%f", proc.getClipName())
                        .replace ("%n", juce::String ((int) proc.getSourceNotes().size()))
                        .replace ("%b", juce::String ((int) (proc.getClipLength() / 4)));
        g.setFont (ui (13.0f));
        g.setColour (textDim);
        g.drawFittedText (body, d.getX(), d.getY() + 54, d.getWidth(), 56, juce::Justification::topLeft, 3, 1.0f);

        g.setFont (ui (12.0f));
        g.setColour (textDim);
        g.drawText (tr ("orManual"), d.getX(), dialog.getBottom() - 176, 300, 16, juce::Justification::left);
        g.setFont (ui (11.0f));
        g.setColour (muted);
        g.drawText (tr ("root"), rootBox.getX(), rootBox.getY() - 18, 200, 14, juce::Justification::left);
        g.drawText (tr ("scale"), scaleBox.getX(), scaleBox.getY() - 18, 200, 14, juce::Justification::left);
    }

    void paintOverChildren (juce::Graphics& g) override
    {
        auto& c = proc.getKeyCandidates();
        for (int i = 0; i < cands.size() && i < (int) c.size(); ++i)
        {
            auto b = cands[i]->getBounds();
            const bool on = cands[i]->getToggleState();
            auto dotR = juce::Rectangle<float> (14, 14).withCentre ({ (float) b.getX() + 21.0f, (float) b.getCentreY() });
            g.setColour (on ? accentLt : juce::Colour (0xff4a4458));
            g.drawEllipse (dotR.reduced (1.0f), 2.0f);
            if (on) g.fillEllipse (dotR.reduced (3.0f));
            g.setColour (ink);
            g.setFont (ui (14.0f, true));
            g.drawText (u8 (mel::keyName (c[(size_t) i].root, c[(size_t) i].scale)), b.getX() + 40, b.getY(), 140, b.getHeight(), juce::Justification::centredLeft);
            auto bar = juce::Rectangle<float> ((float) b.getX() + 190.0f, (float) b.getCentreY() - 3.0f, (float) b.getWidth() - 260.0f, 6.0f);
            g.setColour (line);
            g.fillRoundedRectangle (bar, 3.0f);
            g.setColour (accent);
            g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * (float) c[(size_t) i].confidence / 100.0f), 3.0f);
            g.setFont (mono (12.0f));
            g.setColour (ink);
            g.drawText (juce::String (c[(size_t) i].confidence) + "%", b.getRight() - 60, b.getY(), 46, b.getHeight(), juce::Justification::centredRight);
        }
    }

    MelodizerProcessor& proc;
    juce::ComboBox rootBox, scaleBox;
    juce::TextButton cancel, apply;
    juce::OwnedArray<juce::TextButton> cands;
    int pRoot = 0, pScale = mel::Ionian;
};

class DragTile : public juce::Component
{
public:
    explicit DragTile (MelodizerProcessor& p) : proc (p) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1);
        g.setColour (cardSel);
        g.fillRoundedRectangle (r, 12.0f);
        juce::Path p;
        p.addRoundedRectangle (r, 12.0f);
        const float dashes[] = { 5.0f, 4.0f };
        juce::Path dashed;
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, p, dashes, 2);
        g.setColour (accent);
        g.fillPath (dashed);

        g.setColour (accentTx);
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 2; ++j)
                g.fillEllipse (18.0f + j * 6.0f, r.getCentreY() - 8.0f + i * 7.0f, 3.2f, 3.2f);

        auto mini = juce::Rectangle<float> (44, r.getCentreY() - 22, 150, 44);
        g.setColour (bg);
        g.fillRoundedRectangle (mini, 6.0f);
        const auto& res = proc.getResult().notes;
        int lo = 127, hi = 0;
        for (auto& o : res) { lo = juce::jmin (lo, o.note.pitch); hi = juce::jmax (hi, o.note.pitch); }
        const double len = proc.getClipLength();
        g.setColour (accentLt);
        for (auto& o : res)
        {
            const float x = mini.getX() + 4 + (float) (o.note.start / len) * (mini.getWidth() - 8);
            const float w = juce::jmax (2.0f, (float) (o.note.length / len) * (mini.getWidth() - 8) - 1);
            const float y = mini.getY() + 6 + (hi > lo ? (float) (hi - o.note.pitch) / (float) (hi - lo) : 0.5f) * (mini.getHeight() - 14);
            g.fillRect (x, y, w, 2.5f);
        }
        g.setColour (ink);
        g.setFont (ui (13.0f, true));
        g.drawFittedText (proc.exportFileName(), juce::Rectangle<int> (210, (int) r.getCentreY() - 20, getWidth() - 220, 18), juce::Justification::left, 1, 0.8f);
        g.setFont (mono (11.0f));
        g.setColour (muted);
        g.drawText (juce::String ((int) res.size()) + " notes · " + juce::String ((int) (len / 4)) + " bars · " + juce::String (juce::roundToInt (proc.getClipBpm())) + " BPM",
                    210, (int) r.getCentreY() + 2, getWidth() - 220, 16, juce::Justification::left);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragging || e.getDistanceFromDragStart() < 6) return;
        dragging = true;
        auto file = proc.writeExportFile();
        juce::Component::SafePointer<DragTile> safe (this);
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this, [safe] {
            if (safe != nullptr)
            {
                safe->dragging = false;
                if (safe->onDropped) safe->onDropped();
            }
        });
    }

    MelodizerProcessor& proc;
    bool dragging = false;
    std::function<void()> onDropped;
};

class ExportDialog : public Overlay
{
public:
    explicit ExportDialog (MelodizerProcessor& p) : proc (p), tile (p)
    {
        addAndMakeVisible (tile);
        styleButton (save, "text");
        styleButton (cancel, "ghost");
        cancel.onClick = [this] { setVisible (false); };
        save.onClick = [this] {
            chooser = std::make_unique<juce::FileChooser> (tr ("saveMid"),
                juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (proc.exportFileName()), "*.mid");
            chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                                  [this] (const juce::FileChooser& fc) {
                                      auto f = fc.getResult();
                                      if (f != juce::File() && proc.saveExportTo (f.withFileExtension ("mid"))) setVisible (false);
                                  });
        };
        addAndMakeVisible (save);
        addAndMakeVisible (cancel);
    }

    void refreshText() { save.setButtonText (tr ("saveMid")); cancel.setButtonText (tr ("cancel")); }

    void resized() override
    {
        dialog = juce::Rectangle<int> (520, 330).withCentre (getLocalBounds().getCentre());
        auto d = dialog.reduced (26);
        tile.setBounds (d.getX(), d.getY() + 140, d.getWidth(), 76);
        save.setBounds (d.getX() - 6, dialog.getBottom() - 66, 170, 40);
        cancel.setBounds (d.getRight() - 100, dialog.getBottom() - 66, 100, 40);
    }

    void paintDialog (juce::Graphics& g) override
    {
        auto d = dialog.reduced (26);
        g.setFont (mono (10.0f));
        g.setColour (accentTx);
        g.drawText (tr ("export"), d.getX(), d.getY(), 200, 14, juce::Justification::left);
        g.setFont (ui (21.0f, true));
        g.setColour (ink);
        g.drawText (tr ("dragTitle"), d.getX(), d.getY() + 20, d.getWidth(), 28, juce::Justification::left);
        g.setFont (ui (13.0f));
        g.setColour (textDim);
        g.drawFittedText (tr ("dragBody"), d.getX(), d.getY() + 56, d.getWidth(), 70, juce::Justification::topLeft, 4, 1.0f);
    }

    MelodizerProcessor& proc;
    DragTile tile;
    juce::TextButton save, cancel;
    std::unique_ptr<juce::FileChooser> chooser;
};

class DoneDialog : public Overlay
{
public:
    explicit DoneDialog (MelodizerProcessor& p) : proc (p)
    {
        styleButton (keep, "ghost");
        keep.onClick = [this] { proc.setFinished (false); };
        addAndMakeVisible (keep);
    }
    void refreshText() { keep.setButtonText (tr ("keepEditing")); }
    void resized() override
    {
        dialog = juce::Rectangle<int> (440, 250).withCentre (getLocalBounds().getCentre());
        keep.setBounds (juce::Rectangle<int> (150, 40).withCentre ({ dialog.getCentreX(), dialog.getBottom() - 44 }));
    }
    void paintDialog (juce::Graphics& g) override
    {
        auto c = juce::Point<float> ((float) dialog.getCentreX(), (float) dialog.getY() + 56);
        g.setColour (accentBg);
        g.fillEllipse (juce::Rectangle<float> (48, 48).withCentre (c));
        g.setColour (accent);
        g.drawEllipse (juce::Rectangle<float> (48, 48).withCentre (c), 2.0f);
        juce::Path tick;
        tick.startNewSubPath (c.x - 10, c.y + 1);
        tick.lineTo (c.x - 3, c.y + 8);
        tick.lineTo (c.x + 11, c.y - 7);
        g.setColour (accentTx);
        g.strokePath (tick, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (ink);
        g.setFont (ui (21.0f, true));
        g.drawText (tr ("doneTitle"), dialog.getX(), dialog.getY() + 92, dialog.getWidth(), 28, juce::Justification::centred);
        g.setFont (ui (13.0f));
        g.setColour (textDim);
        g.drawFittedText (tr ("doneBody"), dialog.getX() + 26, dialog.getY() + 124, dialog.getWidth() - 52, 40, juce::Justification::centred, 2, 1.0f);
    }
    MelodizerProcessor& proc;
    juce::TextButton keep;
};

class HelpDialog : public Overlay
{
public:
    HelpDialog()
    {
        styleButton (close, "primary", 13.0f, true, 9.0f);
        close.onClick = [this] { setVisible (false); };
        addAndMakeVisible (close);
    }
    void refreshText() { close.setButtonText (tr ("close")); }
    void resized() override
    {
        dialog = juce::Rectangle<int> (1040, 640).withCentre (getLocalBounds().getCentre());
        close.setBounds (dialog.getRight() - 26 - 110, dialog.getBottom() - 66, 110, 40);
    }
    void paintDialog (juce::Graphics& g) override
    {
        auto d = dialog.reduced (26);
        g.setFont (ui (21.0f, true));
        g.setColour (ink);
        g.drawText (tr ("helpTitle"), d.getX(), d.getY(), d.getWidth(), 28, juce::Justification::left);
        const int colW = (d.getWidth() - 40) / 2;
        g.setFont (ui (13.0f));
        g.setColour (textDim);
        g.drawMultiLineText (tr ("helpBody"), d.getX(), d.getY() + 56, colW, juce::Justification::left, 3.0f);
        const int x2 = d.getX() + colW + 40;
        g.setColour (line);
        g.fillRect (x2 - 20, d.getY() + 44, 1, d.getHeight() - 110);
        g.setFont (ui (15.0f, true));
        g.setColour (ink);
        g.drawText (tr ("helpControlsTitle"), x2, d.getY() + 30, colW, 20, juce::Justification::left);
        g.setFont (ui (12.5f));
        g.setColour (textDim);
        g.drawMultiLineText (tr ("helpControls"), x2, d.getY() + 70, colW, juce::Justification::left, 2.0f);
    }
    juce::TextButton close;
};

class SuggestionPopover : public juce::Component
{
public:
    explicit SuggestionPopover (MelodizerProcessor& p) : proc (p)
    {
        styleButton (preview, "amberGhost", 12.0f, false, 9.0f);
        styleButton (apply, "amber", 12.0f, true, 9.0f);
        preview.onClick = [this] { proc.previewSuggestion (! proc.isPreviewingSuggestion()); };
        apply.onClick = [this] { proc.applySuggestion(); };
        close.onClick = [this] { proc.dismissSuggestion(); };
        close.setTitle ("Dismiss");
        addAndMakeVisible (preview);
        addAndMakeVisible (apply);
        addAndMakeVisible (close);
    }

    void refresh()
    {
        const auto& s = proc.getShownSuggestion();
        const bool prev = proc.isPreviewingSuggestion();
        preview.setButtonText (prev ? tr ("stopPreview") : tr ("preview"));
        preview.setToggleState (prev, juce::dontSendNotification);
        apply.setButtonText (tr ("apply").replace ("%s", signedSt (s.newPitch)));
        const auto amountTxt = juce::String (std::abs (s.shift));
        title = (s.shift < 0 ? tr ("sugLower") : tr ("sugHigher")).replace ("%s", amountTxt);
        const auto& info = mel::moodInfo ((mel::Mood) juce::roundToInt (getParam (proc, ids::mood)));
        const int newRoot = ((proc.getRoot() + s.newPitch) % 12 + 12) % 12;
        body = (s.tooHigh ? tr ("sugBodyHigh") : tr ("sugBodyLow"))
                   .replace ("%r", u8 (s.rangeLo) + juce::String::fromUTF8 ("\xE2\x80\x93") + u8 (s.rangeHi))
                   .replace ("%m", info.name)
                   .replace ("%k", u8 (mel::keyName (newRoot, proc.getResult().targetScale)));
        repaint();
    }

    void resized() override
    {
        close.setBounds (getWidth() - 44, 20, 32, 36);
        apply.setBounds (close.getX() - 128, 20, 122, 36);
        preview.setBounds (apply.getX() - 124, 20, 116, 36);
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().withTrimmedTop (8).reduced (0.5f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (r.translated (0, 6).expanded (4), 16.0f);
        g.setColour (juce::Colour (0xff1d1926));
        g.fillRoundedRectangle (r, 14.0f);
        g.setColour (juce::Colour (0xff6b5426));
        g.drawRoundedRectangle (r, 14.0f, 1.0f);
        // caret
        juce::Path caret;
        caret.addTriangle ((float) caretX - 8, r.getY() + 0.5f, (float) caretX + 8, r.getY() + 0.5f, (float) caretX, r.getY() - 7.5f);
        g.setColour (juce::Colour (0xff1d1926));
        g.fillPath (caret);
        g.setColour (juce::Colour (0xff6b5426));
        g.drawLine ((float) caretX - 8, r.getY() + 0.5f, (float) caretX, r.getY() - 7.5f, 1.0f);
        g.drawLine ((float) caretX + 8, r.getY() + 0.5f, (float) caretX, r.getY() - 7.5f, 1.0f);

        auto icon = juce::Rectangle<float> (36, 36).withCentre ({ 34.0f, r.getCentreY() });
        g.setColour (amberBg);
        g.fillEllipse (icon);
        g.setColour (amber);
        g.drawEllipse (icon.reduced (0.75f), 1.5f);
        const bool down = proc.getShownSuggestion().shift < 0;
        const auto c = icon.getCentre();
        juce::Path arrow;
        arrow.startNewSubPath (c.x, c.y - 8);
        arrow.lineTo (c.x, c.y + 8);
        arrow.startNewSubPath (c.x - 5.5f, down ? c.y + 2.5f : c.y - 2.5f);
        arrow.lineTo (c.x, down ? c.y + 8 : c.y - 8);
        arrow.lineTo (c.x + 5.5f, down ? c.y + 2.5f : c.y - 2.5f);
        if (! down) { arrow.clear(); arrow.startNewSubPath (c.x, c.y + 8); arrow.lineTo (c.x, c.y - 8); arrow.startNewSubPath (c.x - 5.5f, c.y - 2.5f); arrow.lineTo (c.x, c.y - 8); arrow.lineTo (c.x + 5.5f, c.y - 2.5f); }
        g.strokePath (arrow, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const int tx = 64, tw = preview.getX() - tx - 12;
        g.setColour (ink);
        g.setFont (ui (14.0f, true));
        g.drawFittedText (title, tx, (int) r.getY() + 10, tw, 20, juce::Justification::left, 1, 0.85f);
        g.setFont (ui (12.0f));
        g.setColour (textDim);
        g.drawFittedText (body, tx, (int) r.getY() + 30, tw, 34, juce::Justification::topLeft, 2, 0.9f);
    }

    MelodizerProcessor& proc;
    juce::TextButton preview, apply;
    IconButton close { IconButton::Close };
    juce::String title, body;
    int caretX = 237;
};
} // namespace

// ================================================================ update banner
struct UpdateBanner : juce::Component
{
    UpdateBanner()
    {
        styleButton (download, "amber", 12.0f, true, 8.0f);
        download.onClick = [this] { if (page.isNotEmpty()) juce::URL (page).launchInDefaultBrowser(); };
        close.onClick = [this] { dismissed = true; setVisible (false); };
        close.setTitle ("Dismiss");
        addAndMakeVisible (download);
        addAndMakeVisible (close);
    }
    void resized() override
    {
        close.setBounds (getWidth() - 40, 7, 32, 32);
        download.setBounds (close.getX() - 112, 8, 104, 30);
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        drawPanel (g, r, juce::Colour (0xff1d1926), juce::Colour (0xff6b5426), 10.0f);
        g.setColour (amber);
        g.fillEllipse (16.0f, r.getCentreY() - 4.0f, 8.0f, 8.0f);
        g.setColour (ink);
        g.setFont (ui (13.0f, true));
        g.drawFittedText (tr ("updateText").replace ("%v", version).replace ("%c", JucePlugin_VersionString),
                          juce::Rectangle<int> (34, 0, download.getX() - 44, getHeight()), juce::Justification::centredLeft, 1, 0.8f);
    }
    juce::TextButton download;
    IconButton close { IconButton::Close };
    juce::String version, page;
    bool dismissed = false;
};

// ================================================================ RootView
class RootView : public juce::Component
{
public:
    explicit RootView (MelodizerProcessor& p)
        : proc (p), roll (p), keyPrompt (p), exportDlg (p), doneDlg (p), suggestion (p)
    {
        auto& st = proc.apvts;

        // header
        const char* moods[] = { "Dark", "Happy", "Melancholic", "Epic", "Hypnotic" };
        for (int i = 0; i < 5; ++i)
        {
            auto* b = moodBtns.add (new juce::TextButton (moods[i]));
            styleButton (*b, "seg", 12.0f, true, 7.0f);
            b->onClick = [this, i] { setParam (proc, ids::mood, (float) i); };
            addAndMakeVisible (b);
        }
        for (int i = 0; i < 2; ++i)
        {
            auto* b = viewBtns.add (new juce::TextButton());
            styleButton (*b, "seg", 12.0f, false, 7.0f);
            b->onClick = [this, i] { setParam (proc, ids::view, (float) i); };
            addAndMakeVisible (b);
        }
        styleButton (keyChip, "box", 13.0f, true, 10.0f);
        keyChip.onClick = [this] { if (proc.hasClip()) keyPrompt.open(); };
        addAndMakeVisible (keyChip);
        for (int i = 0; i < 2; ++i)
        {
            auto* b = langBtns.add (new juce::TextButton (i == 0 ? "EN" : "CZ"));
            styleButton (*b, "seg", 12.0f, false, 7.0f);
            b->onClick = [this, i] { proc.setLanguage (i); };
            addAndMakeVisible (b);
        }
        gearBtn.setTitle ("Audio settings");
        gearBtn.onClick = [] {
           #if JucePlugin_Build_Standalone
            if (auto* h = standaloneHolder()) h->showAudioSettingsDialog();
           #endif
        };
        addChildComponent (gearBtn);
        gearBtn.setVisible (isStandalone());
        setWantsKeyboardFocus (isStandalone());
        helpBtn.onClick = [this] { help.refreshText(); help.setVisible (true); help.toFront (true); };
        helpBtn.setTitle ("Help");
        addAndMakeVisible (helpBtn);
        powerBtn.setClickingTogglesState (true);
        powerBtn.setTitle ("Active");
        powerAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, ids::active, powerBtn);
        addAndMakeVisible (powerBtn);

        // cards
        for (int i = 0; i < 8; ++i)
        {
            auto* c = cards.add (new Card());
            c->onSelect = [this, i] { selectCard (i); };
            addAndMakeVisible (c);
        }
        cards[0]->attachToggle (st, ids::inputOn);
        cards[2]->attachToggle (st, ids::mapOn);
        cards[3]->attachKnob (st, ids::pitch, [] (float v) { return signedSt (juce::roundToInt (v)) + " st"; });
        cards[4]->setKind (Card::Segments);
        for (int i = 0; i < 5; ++i)
            cards[4]->segs[i]->onClick = [this, i] { setParam (proc, ids::octave, (float) (i - 2)); };
        cards[7]->attachToggle (st, ids::midiOut);

        // detail panel
        addAndMakeVisible (roll);
        styleButton (resetBtn, "text", 12.0f);
        resetBtn.onClick = [this] { resetSelected(); };
        addAndMakeVisible (resetBtn);
        styleButton (loadBtn, "outline", 13.0f, true, 9.0f);
        loadBtn.onClick = [this] { chooseFile(); };
        addChildComponent (loadBtn);
        trackBox.onChange = [this] { proc.setTrackIndex (trackBox.getSelectedId() - 1); };
        addChildComponent (trackBox);
        styleButton (changeKeyBtn, "outline", 13.0f, true, 9.0f);
        changeKeyBtn.onClick = [this] { if (proc.hasClip()) keyPrompt.open(); };
        addChildComponent (changeKeyBtn);
        detailSlider.setSliderStyle (juce::Slider::LinearHorizontal);
        detailSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        detailSlider.onValueChange = [this] { repaint (detailArea()); };
        addChildComponent (detailSlider);
        for (int i = 0; i < 5; ++i)
        {
            auto* b = bigOct.add (new juce::TextButton (signedSt (i - 2)));
            styleButton (*b, "seg", 14.0f, false, 7.0f);
            b->getProperties().set ("mono", true);
            b->onClick = [this, i] { setParam (proc, ids::octave, (float) (i - 2)); };
            addChildComponent (b);
        }
        soundToggle.setButtonText ("");
        addChildComponent (soundToggle);
        addChildComponent (midiToggle);
        soundAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, ids::sound, soundToggle);
        midiAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, ids::midiOut, midiToggle);

        // mix panel
        bigKnob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        bigKnob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        bigKnob.getProperties().set ("thickness", 6.0);
        bigKnob.onValueChange = [this] { repaint (mixArea()); };
        amountAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, ids::amount, bigKnob);
        bigKnob.setDoubleClickReturnValue (true, 0.75);
        addAndMakeVisible (bigKnob);
        for (int i = 0; i < 4; ++i)
        {
            auto* b = familyBtns.add (new juce::TextButton());
            styleButton (*b, "family", 13.0f, false, 8.0f);
            b->onClick = [this, i] { setParam (proc, ids::family, (float) i); };
            addAndMakeVisible (b);
        }
        syncToggle.setButtonText ("");
        syncAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, ids::sync, syncToggle);
        addAndMakeVisible (syncToggle);
        playBtn.onClick = [this] { proc.setInternalPlay (! proc.isInternalPlaying()); };
        playBtn.setTitle ("Play");
        addAndMakeVisible (playBtn);
        styleButton (exportBtn, "outline", 13.0f, true, 10.0f);
        exportBtn.onClick = [this] { exportDlg.refreshText(); exportDlg.setVisible (true); exportDlg.toFront (true); exportDlg.repaint(); };
        addAndMakeVisible (exportBtn);

        // overlays
        addChildComponent (suggestion);
        addChildComponent (keyPrompt);
        addChildComponent (exportDlg);
        addChildComponent (doneDlg);
        addChildComponent (help);
        exportDlg.tile.onDropped = [this] { exportDlg.setVisible (false); proc.setFinished (true); };
        addChildComponent (updateBanner);
        keyPrompt.onOpen = [this] { suggestion.setVisible (false); };

        setSize (MelodizerEditor::designW, MelodizerEditor::designH);
        refresh();
    }

    // ------------------------------------------------------------ layout
    static juce::Rectangle<int> cardBounds (int i)
    {
        const float w = (1160.0f - 7 * 12.0f) / 8.0f;
        return juce::Rectangle<float> (20.0f + i * (w + 12.0f), 72.0f, w, 182.0f).toNearestInt();
    }
    static juce::Rectangle<int> detailPanel() { return { 20, 270, 832, 470 }; }
    static juce::Rectangle<int> mixPanel() { return { 870, 270, 310, 470 }; }
    juce::Rectangle<int> detailArea() const { return { 38, 568, 796, 160 }; }
    juce::Rectangle<int> mixArea() const { return mixPanel(); }

    void resized() override
    {
        // header
        int x = 196;
        const int moodW[] = { 62, 70, 104, 62, 88 };
        for (int i = 0; i < 5; ++i) { moodBtns[i]->setBounds (x, 14, moodW[i], 28); x += moodW[i] + 2; }
        moodGroup = juce::Rectangle<int> (193, 11, x - 193 + 1, 34);
        x += 12;
        for (int i = 0; i < 2; ++i) { viewBtns[i]->setBounds (x, 14, 80, 28); x += 82; }
        viewGroup = juce::Rectangle<int> (viewBtns[0]->getX() - 3, 11, 167, 34);
        x += 12;
        const int gx = isStandalone() ? 44 : 0;   // room for the audio-settings button
        keyChip.setBounds (x, 10, 1000 - gx - x, 36);
        powerBtn.setBounds (1140, 10, 40, 36);
        helpBtn.setBounds (1094, 10, 40, 36);
        gearBtn.setBounds (1050, 10, 40, 36);
        langBtns[1]->setBounds (1050 - gx, 14, 34, 28);
        langBtns[0]->setBounds (1014 - gx, 14, 34, 28);
        langGroup = juce::Rectangle<int> (1011 - gx, 11, 76, 34);

        for (int i = 0; i < 8; ++i) cards[i]->setBounds (cardBounds (i));

        auto dp = detailPanel();
        resetBtn.setBounds (dp.getRight() - 128, dp.getY() + 16, 112, 30);
        roll.setBounds (dp.getX() + 18, dp.getY() + 62, dp.getWidth() - 36, 224);
        auto da = detailArea();
        loadBtn.setBounds (da.getX(), da.getY() + 12, 150, 40);
        trackBox.setBounds (da.getX() + 166, da.getY() + 14, 260, 36);
        changeKeyBtn.setBounds (da.getX(), da.getY() + 12, 170, 40);
        detailSlider.setBounds (da.getX() + 174, da.getY() + 16, 460, 28);
        for (int i = 0; i < 5; ++i) bigOct[i]->setBounds (da.getX() + 178 + i * 68, da.getY() + 14, 64, 40);
        soundToggle.setBounds (da.getX(), da.getY() + 12, 40, 28);
        midiToggle.setBounds (da.getX(), da.getY() + 50, 40, 28);

        auto mp = mixPanel();
        bigKnob.setBounds (mp.getX() + 18, mp.getY() + 40, 96, 96);
        for (int i = 0; i < 4; ++i)
            familyBtns[i]->setBounds (mp.getX() + 18 + (i % 2) * 141, mp.getY() + 262 + (i / 2) * 36, 133, 30);
        syncToggle.setBounds (mp.getX() + 18, mp.getBottom() - 94, 40, 24);
        playBtn.setBounds (mp.getX() + 18, mp.getBottom() - 62, 44, 44);
        exportBtn.setBounds (mp.getX() + 70, mp.getBottom() - 62, mp.getWidth() - 88, 44);
        layoutLadder();

        for (juce::Component* o : { (juce::Component*) &keyPrompt, (juce::Component*) &exportDlg, (juce::Component*) &doneDlg, (juce::Component*) &help })
            o->setBounds (getLocalBounds());
        layoutSuggestion();
    }

    void layoutLadder()
    {
        auto mp = mixPanel();
        int x = mp.getX() + 18, y = mp.getY() + 182;
        for (auto* b : ladderBtns)
        {
            const int w = juce::roundToInt (theme::ui (11.0f).getStringWidthFloat (b->getButtonText())) + 16;
            if (x + w > mp.getRight() - 18) { x = mp.getX() + 18; y += 28; }
            b->setBounds (x, y, w, 22);
            x += w + 5;
        }
    }

    void layoutSuggestion()
    {
        const auto card = cardBounds (3);
        const int w = 680, left = juce::jlimit (20, 1180 - w, card.getCentreX() - 240);
        suggestion.setBounds (left, card.getBottom() + 4, w, 84);
        suggestion.caretX = card.getCentreX() - left;
    }

    // ------------------------------------------------------------ painting
    void paint (juce::Graphics& g) override
    {
        g.fillAll (bg);
        // header
        g.setColour (juce::Colour (0xff1f1c29));
        g.fillRect (0, 56, getWidth(), 1);
        g.setColour (accent);
        g.drawRoundedRectangle (21, 15, 24, 24, 6, 1.6f);
        g.setColour (accentLt);
        const float ys[] = { 23, 26, 30, 33 }, xs[] = { 26, 30, 34, 38 };
        for (int i = 0; i < 4; ++i) g.drawLine (xs[i], ys[i], xs[i] + 4, ys[i], 2.0f);
        g.setColour (ink);
        g.setFont (ui (16.0f, true).withExtraKerningFactor (0.12f));
        g.drawText ("MELODIZER", 56, 14, 140, 28, juce::Justification::centredLeft);
        for (auto grp : { moodGroup, viewGroup, langGroup })
            drawPanel (g, grp.toFloat(), seg, border, 10.0f);

        drawPanel (g, detailPanel().toFloat(), panel, border, 14.0f);
        drawPanel (g, mixPanel().toFloat(), panel, border, 14.0f);
        paintDetail (g);
        paintMix (g);
    }

    void paintDetail (juce::Graphics& g)
    {
        auto dp = detailPanel();
        g.setColour (ink);
        g.setFont (ui (19.0f, true));
        g.drawText (detailTitle, dp.getX() + 18, dp.getY() + 16, 300, 30, juce::Justification::centredLeft);
        const int tw = juce::roundToInt (ui (19.0f, true).getStringWidthFloat (detailTitle));
        g.setFont (ui (13.0f));
        g.setColour (muted);
        g.drawFittedText (detailDesc, dp.getX() + 18 + tw + 14, dp.getY() + 16, dp.getWidth() - tw - 190, 30, juce::Justification::centredLeft, 2, 0.9f);

        auto da = detailArea();
        g.setFont (ui (13.0f));
        g.setColour (ink);
        const auto& res = proc.getResult();
        switch (selected)
        {
            case 0:
                g.setColour (muted);
                g.setFont (ui (12.0f));
                g.drawFittedText (tr ("d.input"), da.getX(), da.getY() + 66, da.getWidth(), 34, juce::Justification::topLeft, 2, 1.0f);
                break;
            case 1:
                g.setColour (textDim);
                g.drawText (u8 (mel::keyName (proc.getRoot(), proc.getScale())), da.getX() + 190, da.getY() + 12, 300, 40, juce::Justification::centredLeft);
                break;
            case 2:
            {
                g.setColour (textDim);
                auto head = res.degreeChanges.empty() ? tr ("noChange")
                    : tr ("degreeChanges") + " · " + u8 (mel::keyName (proc.getRoot(), proc.getScale())) + juce::String::fromUTF8 (" \xE2\x86\x92 ")
                      + u8 (mel::keyName (proc.getRoot(), res.targetScale));
                g.drawText (head, da.getX(), da.getY(), da.getWidth(), 20, juce::Justification::centredLeft);
                int x = da.getX();
                for (auto& d : res.degreeChanges)
                {
                    const auto label = juce::String (d.degree) + ".  " + u8 (d.from) + juce::String::fromUTF8 (" \xE2\x86\x92 ") + u8 (d.to);
                    const int w = juce::roundToInt (mono (13.0f).getStringWidthFloat (label)) + 26;
                    drawPanel (g, juce::Rectangle<float> ((float) x, (float) da.getY() + 30, (float) w, 36), bg, line, 8.0f);
                    g.setFont (mono (13.0f));
                    g.setColour (accentTx);
                    g.drawText (label, x, da.getY() + 30, w, 36, juce::Justification::centred);
                    x += w + 8;
                }
                g.setFont (ui (12.0f));
                g.setColour (muted);
                g.drawText (tr ("resultHint"), da.getX(), da.getY() + 80, da.getWidth(), 18, juce::Justification::centredLeft);
                break;
            }
            case 3: case 5: case 6:
            {
                g.drawText (detailSliderLabel, da.getX(), da.getY() + 16, 160, 28, juce::Justification::centredLeft);
                g.setFont (mono (13.0f));
                g.drawText (detailSliderFmt ? detailSliderFmt ((float) detailSlider.getValue()) : juce::String(),
                            detailSlider.getRight() + 10, da.getY() + 16, 120, 28, juce::Justification::centredRight);
                break;
            }
            case 4:
                g.drawText (tr ("octave"), da.getX(), da.getY() + 14, 170, 40, juce::Justification::centredLeft);
                break;
            case 7:
                g.setColour (textDim);
                g.drawText (tr ("previewSound"), da.getX() + 50, da.getY() + 12, 300, 28, juce::Justification::centredLeft);
                g.drawText (tr ("midiOutLong"), da.getX() + 50, da.getY() + 50, 300, 28, juce::Justification::centredLeft);
                g.setColour (muted);
                g.setFont (ui (12.0f));
                g.drawFittedText (tr ("d.output"), da.getX(), da.getY() + 92, da.getWidth(), 34, juce::Justification::topLeft, 2, 1.0f);
                break;
            default: break;
        }
    }

    void paintMix (juce::Graphics& g)
    {
        auto mp = mixPanel();
        const auto mood = (mel::Mood) juce::roundToInt (getParam (proc, ids::mood));
        const auto& info = mel::moodInfo (mood);
        const bool cz = text::language() == 1;
        g.setFont (mono (10.0f));
        g.setColour (muted);
        g.drawText (juce::String (info.name).toUpperCase() + " " + tr ("mix"), mp.getX() + 18, mp.getY() + 20, 200, 14, juce::Justification::left);
        g.setFont (mono (12.0f));
        g.setColour (ink);
        g.drawText (pct ((float) bigKnob.getValue()), bigKnob.getX(), bigKnob.getBottom() + 2, 96, 16, juce::Justification::centred);
        g.setFont (ui (14.0f, true));
        g.drawText (u8 (cz ? info.knobCZ : info.knobEN), mp.getX() + 132, mp.getY() + 56, 160, 20, juce::Justification::left);
        g.setFont (ui (12.0f));
        g.setColour (textDim);
        g.drawFittedText (u8 (cz ? info.knobDescCZ : info.knobDescEN), mp.getX() + 132, mp.getY() + 78, 160, 64, juce::Justification::topLeft, 4, 1.0f);

        g.drawText (tr ("targetMode"), mp.getX() + 18, mp.getY() + 160, 200, 18, juce::Justification::left);
        if (ladderBtns.isEmpty())
        {
            g.setColour (faint);
            g.drawText (juce::String::fromUTF8 ("\xE2\x80\x94"), mp.getX() + 18, mp.getY() + 180, 40, 22, juce::Justification::left);
        }
        g.setColour (textDim);
        g.drawText (tr ("scaleFamily"), mp.getX() + 18, mp.getY() + 240, 200, 18, juce::Justification::left);
        const auto& fam = info.families[(size_t) juce::jlimit (0, 3, juce::roundToInt (getParam (proc, ids::family)))];
        g.setFont (ui (11.0f));
        g.setColour (muted);
        g.drawFittedText (u8 (cz ? fam.descCZ : fam.descEN), mp.getX() + 18, mp.getY() + 334, mp.getWidth() - 36, 30, juce::Justification::topLeft, 2, 1.0f);

        g.setFont (ui (12.0f));
        g.setColour (textDim);
        g.drawText (tr ("syncHost"), syncToggle.getRight() + 4, syncToggle.getY(), 150, 24, juce::Justification::centredLeft);
        const auto& res = proc.getResult();
        auto status = juce::String (res.notesChanged) + " " + tr ("notesChanged");
        if (res.notesAdded > 0) status << " · +" << res.notesAdded;
        g.setFont (mono (11.0f));
        g.setColour (muted);
        g.drawText (proc.hasClip() ? status : juce::String(), mp.getRight() - 140, syncToggle.getY(), 122, 24, juce::Justification::centredRight);
    }

    // ------------------------------------------------------------ state → UI
    void selectCard (int i)
    {
        selected = i;
        refresh();
    }

    void resetSelected()
    {
        auto def = [this] (const juce::String& id) {
            if (auto* p = proc.apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->getDefaultValue()); p->endChangeGesture(); }
        };
        const auto slots = slotsFor ((mel::Mood) juce::roundToInt (getParam (proc, ids::mood)));
        switch (selected)
        {
            case 1: if (! proc.getKeyCandidates().empty()) proc.confirmKey (proc.getKeyCandidates()[0].root, proc.getKeyCandidates()[0].scale); break;
            case 2: def (ids::amount); def (ids::family); def (ids::mapOn); break;
            case 3: def (ids::pitch); break;
            case 4: def (ids::octave); break;
            case 5: def (slots[0].param); break;
            case 6: def (slots[1].param); break;
            case 7: def (ids::sound); def (ids::midiOut); break;
            default: break;
        }
    }

    void chooseFile()
    {
        chooser = std::make_unique<juce::FileChooser> (tr ("loadMidi"), juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.mid;*.midi");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc) {
                                  auto f = fc.getResult();
                                  if (f.existsAsFile()) loadFile (f);
                              });
    }

    void loadFile (const juce::File& f)
    {
        juce::String err;
        if (! proc.loadMidiFile (f, err))
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, tr ("badFile"), err);
    }

    void refresh()
    {
        text::language() = proc.getLanguage();
        auto& st = proc.apvts;
        const auto mood = (mel::Mood) juce::roundToInt (getParam (proc, ids::mood));
        const auto& info = mel::moodInfo (mood);
        const int family = juce::jlimit (0, 3, juce::roundToInt (getParam (proc, ids::family)));
        const auto& res = proc.getResult();
        const bool hasClip = proc.hasClip();

        for (int i = 0; i < 5; ++i) moodBtns[i]->setToggleState (i == (int) mood, juce::dontSendNotification);
        const bool processed = getParam (proc, ids::view) > 0.5f;
        viewBtns[0]->setButtonText (tr ("original"));
        viewBtns[1]->setButtonText (tr ("processed"));
        viewBtns[0]->setToggleState (! processed, juce::dontSendNotification);
        viewBtns[1]->setToggleState (processed, juce::dontSendNotification);
        for (int i = 0; i < 2; ++i) langBtns[i]->setToggleState (i == proc.getLanguage(), juce::dontSendNotification);
        keyChip.setButtonText (hasClip ? u8 (mel::keyName (proc.getRoot(), proc.getScale())) + juce::String::fromUTF8 ("  \xE2\x86\x92  ") + u8 (res.resultName())
                                       : tr ("noClip"));

        // cards
        const int nNotes = (int) proc.getSourceNotes().size();
        const int bars = (int) (proc.getClipLength() / 4);
        auto* c0 = cards[0];
        c0->title = tr ("input");
        c0->big = hasClip ? proc.getClipName() + ".mid" : tr ("noClip");
        c0->bigSize = 12.0f;
        c0->label = hasClip ? tr ("notesBars").replace ("%n", juce::String (nNotes)).replace ("%b", juce::String (bars)) : tr ("dropHint");
        c0->value = hasClip && ! proc.getTracks().empty() ? tr ("track") + " " + juce::String (proc.getTrackIndex() + 1) : juce::String();

        auto* c1 = cards[1];
        c1->title = tr ("key");
        c1->big = hasClip ? u8 (mel::keyName (proc.getRoot(), proc.getScale())) : juce::String::fromUTF8 ("\xE2\x80\x94");
        c1->label = tr ("detected");
        int conf = 0;
        for (auto& k : proc.getKeyCandidates()) if (k.root == proc.getRoot() && k.scale == proc.getScale()) { conf = k.confidence; break; }
        c1->value = hasClip ? juce::String (conf) + tr ("match") : juce::String();

        auto* c2 = cards[2];
        c2->title = tr ("result");
        c2->big = hasClip ? u8 (res.resultName()) : juce::String::fromUTF8 ("\xE2\x80\x94");
        c2->bigSize = c2->big.length() > 13 ? 13.0f : 16.0f;
        c2->label = tr ("from") + " " + u8 (mel::keyName (proc.getRoot(), proc.getScale()));
        c2->value = juce::String ((int) res.degreeChanges.size()) + " " + tr ("degrees");

        auto* c3 = cards[3];
        c3->title = tr ("globalPitch");
        c3->label = tr ("semitones");
        c3->dot = proc.getShownSuggestion().valid;

        auto* c4 = cards[4];
        c4->title = tr ("octave");
        c4->label = tr ("octaves");
        const int oct = juce::roundToInt (getParam (proc, ids::octave));
        for (int i = 0; i < 5; ++i) c4->segs[i]->setToggleState (i - 2 == oct, juce::dontSendNotification);

        if (mood != lastMood)
        {
            lastMood = mood;
            const auto slots = slotsFor (mood);
            for (int k = 0; k < 2; ++k)
            {
                cards[5 + k]->attachKnob (st, slots[(size_t) k].param, slots[(size_t) k].fmt);
                cards[5 + k]->attachToggle (st, slots[(size_t) k].toggleParam);
            }
        }
        const auto slots = slotsFor (mood);
        for (int k = 0; k < 2; ++k)
        {
            cards[5 + k]->title = tr (slots[(size_t) k].titleKey);
            cards[5 + k]->label = tr (slots[(size_t) k].labelKey);
        }

        auto* c7 = cards[7];
        c7->title = tr ("output");
        c7->big = juce::String (res.notesChanged);
        c7->label = tr ("notesChanged");
        c7->value = getParam (proc, ids::midiOut) > 0.5f ? tr ("midiOutOn") : tr ("midiOutOff");

        for (int i = 0; i < 8; ++i) { cards[i]->selected = i == selected; cards[i]->repaint(); }

        // detail panel
        const char* titles[] = { "input", "key", "result", "globalPitch", "octave", nullptr, nullptr, "output" };
        const char* descs[] = { "d.input", "d.key", "d.result", "d.pitch", "d.octave", nullptr, nullptr, "d.output" };
        detailTitle = selected == 5 || selected == 6 ? tr (slots[(size_t) selected - 5].titleKey) : tr (titles[selected]);
        detailDesc = selected == 5 || selected == 6 ? tr (slots[(size_t) selected - 5].descKey) : tr (descs[selected]);
        resetBtn.setButtonText (tr ("resetAuto"));

        loadBtn.setVisible (selected == 0);
        loadBtn.setButtonText (tr ("loadMidi"));
        trackBox.setVisible (selected == 0 && proc.getTracks().size() > 1);
        trackBox.clear (juce::dontSendNotification);
        for (size_t i = 0; i < proc.getTracks().size(); ++i)
            trackBox.addItem (juce::String ((int) i + 1) + " · " + proc.getTracks()[i].name + " (" + juce::String (proc.getTracks()[i].noteCount) + ")", (int) i + 1);
        trackBox.setSelectedId (proc.getTrackIndex() + 1, juce::dontSendNotification);
        changeKeyBtn.setVisible (selected == 1);
        changeKeyBtn.setButtonText (tr ("changeKey"));
        for (int i = 0; i < 5; ++i)
        {
            bigOct[i]->setVisible (selected == 4);
            bigOct[i]->setToggleState (i - 2 == oct, juce::dontSendNotification);
        }
        soundToggle.setVisible (selected == 7);
        midiToggle.setVisible (selected == 7);

        const bool sliderSel = selected == 3 || selected == 5 || selected == 6;
        detailSlider.setVisible (sliderSel);
        if (sliderSel)
        {
            const juce::String pid = selected == 3 ? ids::pitch : slots[(size_t) selected - 5].param;
            if (pid != detailSliderParam)
            {
                detailAttach.reset();
                detailAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, pid, detailSlider);
                if (auto* prm = st.getParameter (pid))
                    detailSlider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
                detailSliderParam = pid;
            }
            detailSliderLabel = selected == 3 ? tr ("globalPitch") : tr (slots[(size_t) selected - 5].titleKey);
            detailSliderFmt = selected == 3 ? std::function<juce::String (float)> ([] (float v) { return signedSt (juce::roundToInt (v)) + " st"; })
                                            : slots[(size_t) selected - 5].fmt;
        }

        // mix panel
        for (int i = 0; i < 4; ++i)
        {
            familyBtns[i]->setButtonText (info.families[(size_t) i].name);
            familyBtns[i]->setToggleState (i == family, juce::dontSendNotification);
        }
        const auto& fam = info.families[(size_t) family];
        ladderBtns.clear();
        int availCount = 0;
        for (size_t i = 0; i < fam.ladder.size(); ++i)
            if (i < res.ladderAvailable.size() && res.ladderAvailable[i]) ++availCount;
        int availIndex = 0;
        for (size_t i = 0; i < fam.ladder.size(); ++i)
        {
            const bool ok = i < res.ladderAvailable.size() && res.ladderAvailable[i];
            auto* b = ladderBtns.add (new juce::TextButton (mel::scaleName (fam.ladder[i])));
            styleButton (*b, "chip", 11.0f, false, 6.0f);
            b->setEnabled (ok);
            b->setToggleState (fam.ladder[i] == res.targetScale && hasClip, juce::dontSendNotification);
            if (ok)
            {
                const float target = (float) (availIndex + 1) / (float) juce::jmax (1, availCount);
                b->onClick = [this, target] { setParam (proc, ids::amount, target); };
                ++availIndex;
            }
            addAndMakeVisible (b);
        }
        layoutLadder();
        syncToggle.setButtonText ({});
        playBtn.playing = proc.isInternalPlaying();
        playBtn.repaint();
        exportBtn.setButtonText (tr ("exportBtn"));
        exportBtn.setEnabled (hasClip);
        powerBtn.repaint();

        // tooltips
        for (auto* b : moodBtns) b->setTooltip (tr ("t.mood"));
        for (auto* b : viewBtns) b->setTooltip (tr ("t.view"));
        for (auto* b : langBtns) b->setTooltip (tr ("t.lang"));
        keyChip.setTooltip (tr ("t.keyChip"));
        helpBtn.setTooltip (tr ("t.help"));
        powerBtn.setTooltip (tr ("t.power"));
        gearBtn.setTooltip (tr ("t.gear"));
        {
            const char* cardDesc[] = { "d.input", "d.key", "d.result", "d.pitch", "d.octave", nullptr, nullptr, "d.output" };
            for (int i = 0; i < 8; ++i)
            {
                const auto desc = (i == 5 || i == 6) ? tr (slots[(size_t) i - 5].descKey) : tr (cardDesc[i]);
                cards[i]->setTooltip (desc + "\n" + tr ("t.card"));
                cards[i]->knob.setTooltip (desc + "\n" + tr ("t.knob"));
                cards[i]->toggle.setTooltip (tr ("t.toggle"));
            }
            for (auto* b : cards[4]->segs) b->setTooltip (tr ("t.octaveSeg"));
            for (auto* b : bigOct) b->setTooltip (tr ("t.octaveSeg"));
        }
        const bool czTip = text::language() == 1;
        bigKnob.setTooltip (u8 (czTip ? info.knobDescCZ : info.knobDescEN) + "\n" + tr ("t.knob"));
        for (auto* b : ladderBtns) b->setTooltip (tr ("t.ladder"));
        for (int i = 0; i < 4; ++i)
            familyBtns[i]->setTooltip (u8 (czTip ? info.families[(size_t) i].descCZ : info.families[(size_t) i].descEN));
        syncToggle.setTooltip (tr ("t.sync"));
        playBtn.setTooltip (isStandalone() ? tr ("t.playStandalone") : tr ("t.play"));
        exportBtn.setTooltip (tr ("t.export"));
        resetBtn.setTooltip (tr ("t.reset"));
        loadBtn.setTooltip (tr ("t.load"));
        trackBox.setTooltip (tr ("t.track"));
        changeKeyBtn.setTooltip (tr ("t.changeKey"));
        soundToggle.setTooltip (tr ("t.sound"));
        midiToggle.setTooltip (tr ("t.midiOut"));
        detailSlider.setTooltip (detailDesc + "\n" + tr ("t.knob"));
        roll.setTooltip (tr ("t.roll"));
        updateBanner.download.setButtonText (tr ("download"));
        updateBanner.repaint();

        // overlays
        keyPrompt.refreshText();
        exportDlg.refreshText();
        doneDlg.refreshText();
        doneDlg.setVisible (proc.isFinished());
        if (proc.isFinished()) doneDlg.toFront (false);
        const bool showSug = proc.getShownSuggestion().valid && ! keyPrompt.isVisible() && ! proc.isFinished();
        suggestion.setVisible (showSug);
        if (showSug) { suggestion.refresh(); suggestion.toFront (false); }
        for (juce::Component* o : { (juce::Component*) &keyPrompt, (juce::Component*) &exportDlg, (juce::Component*) &doneDlg, (juce::Component*) &help })
            if (o->isVisible()) o->toFront (false);

        roll.repaint();
        repaint();
    }

    // Shown when a newer release exists on GitHub.
    void showUpdate (const juce::String& version, const juce::String& page)
    {
        if (updateBanner.dismissed || updateBanner.version == version) return;
        updateBanner.version = version;
        updateBanner.page = page;
        updateBanner.download.setButtonText (tr ("download"));
        updateBanner.setBounds (330, 62, 540, 46);
        updateBanner.setVisible (true);
        updateBanner.toFront (false);
    }

    bool keyPressed (const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::spaceKey && isStandalone())
        {
            if (proc.hasClip() && ! proc.isFinished()) proc.setInternalPlay (! proc.isInternalPlaying());
            return true;
        }
        return false;
    }

    void tick()
    {
        if (proc.consumeKeyPromptRequest() && proc.hasClip())
            keyPrompt.open();
        if (proc.isPlayheadActive() || wasPlaying) roll.repaint();
        wasPlaying = proc.isPlayheadActive();
        if (playBtn.playing != proc.isInternalPlaying()) { playBtn.playing = proc.isInternalPlaying(); playBtn.repaint(); }
        if (keyPrompt.isVisible() == suggestion.isVisible() && proc.getShownSuggestion().valid && ! keyPrompt.isVisible() && ! suggestion.isVisible())
            refresh();
    }

    MelodizerProcessor& proc;
    PianoRoll roll;
    KeyPrompt keyPrompt;
    ExportDialog exportDlg;
    DoneDialog doneDlg;
    HelpDialog help;
    SuggestionPopover suggestion;

    juce::OwnedArray<juce::TextButton> moodBtns, viewBtns, langBtns, familyBtns, ladderBtns, bigOct;
    juce::Rectangle<int> moodGroup, viewGroup, langGroup;
    juce::TextButton keyChip, resetBtn, loadBtn, changeKeyBtn, exportBtn;
    IconButton helpBtn { IconButton::Help }, powerBtn { IconButton::Power }, playBtn { IconButton::Play }, gearBtn { IconButton::Gear };
    UpdateBanner updateBanner;
    juce::OwnedArray<Card> cards;
    juce::ComboBox trackBox;
    juce::Slider detailSlider, bigKnob;
    juce::ToggleButton soundToggle, midiToggle, syncToggle;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> amountAttach, detailAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAttach, soundAttach, midiAttach, syncAttach;
    std::unique_ptr<juce::FileChooser> chooser;

    juce::String detailTitle, detailDesc, detailSliderParam, detailSliderLabel;
    std::function<juce::String (float)> detailSliderFmt;
    int selected = 2;
    mel::Mood lastMood = (mel::Mood) -1;
    bool wasPlaying = false;
};

// ================================================================ editor
MelodizerEditor::MelodizerEditor (MelodizerProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    root = std::make_unique<RootView> (p);
    addAndMakeVisible (*root);
    proc.addChangeListener (this);

    setResizable (true, true);
    setResizeLimits (720, 456, 1920, 1216);
    getConstrainer()->setFixedAspectRatio ((double) designW / designH);
    setSize (1080, 684);
    startTimerHz (30);
}

MelodizerEditor::~MelodizerEditor()
{
    proc.removeChangeListener (this);
    root.reset();
    setLookAndFeel (nullptr);
}

void MelodizerEditor::paint (juce::Graphics& g) { g.fillAll (theme::bg); }

void MelodizerEditor::resized()
{
    const float scale = (float) getWidth() / (float) designW;
    root->setTransform (juce::AffineTransform::scale (scale));
}

void MelodizerEditor::debugShow (const juce::String& what)
{
    root->refresh();
    if (what == "prompt") root->keyPrompt.open();
    if (what == "export") { root->exportDlg.refreshText(); root->exportDlg.setVisible (true); root->exportDlg.toFront (false); }
    if (what == "help") { root->help.refreshText(); root->help.setVisible (true); root->help.toFront (false); }
    if (what.startsWith ("card")) root->selectCard (what.getTrailingIntValue());
}

void MelodizerEditor::changeListenerCallback (juce::ChangeBroadcaster*) { root->refresh(); }
void MelodizerEditor::timerCallback()
{
    root->tick();

    if (const auto v = updater->getNewerVersion(); v.isNotEmpty())
        root->showUpdate (v, updater->getReleasePage());

   #if JucePlugin_Build_Standalone
    // Standalone: when the output device disappears (headphones unplugged, AirPods put away),
    // fall back to the system's default output instead of going silent.
    if (auto* h = standaloneHolder(); h != nullptr && ++deviceCheckCounter >= 30)
    {
        deviceCheckCounter = 0;
        auto* dev = h->deviceManager.getCurrentAudioDevice();
        if (dev == nullptr || ! dev->isOpen() || ! dev->isPlaying())
            h->deviceManager.initialiseWithDefaultDevices (0, 2);
    }
   #endif

    if (isStandalone() && ! standaloneWindowSetUp)
    {
        if (auto* w = findParentComponentOfClass<juce::DocumentWindow>())
        {
            standaloneWindowSetUp = true;
            // Close / minimise where the system puts them (left on macOS, right on Windows).
            w->setUsingNativeTitleBar (true);
            for (auto* c : w->getChildren())
                if (auto* b = dynamic_cast<juce::TextButton*> (c); b != nullptr && b->getButtonText() == "Options")
                    b->setVisible (false);   // replaced by the audio-settings button in the header
            root->grabKeyboardFocus();
        }
    }
}

bool MelodizerEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (f.endsWithIgnoreCase (".mid") || f.endsWithIgnoreCase (".midi")) return true;
    return false;
}

void MelodizerEditor::fileDragEnter (const juce::StringArray&, int, int) { root->roll.dragOver = true; root->roll.repaint(); }
void MelodizerEditor::fileDragExit (const juce::StringArray&) { root->roll.dragOver = false; root->roll.repaint(); }

void MelodizerEditor::filesDropped (const juce::StringArray& files, int, int)
{
    root->roll.dragOver = false;
    for (auto& f : files)
        if (f.endsWithIgnoreCase (".mid") || f.endsWithIgnoreCase (".midi"))
        {
            root->loadFile (juce::File (f));
            break;
        }
}
