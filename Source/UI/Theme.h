#pragma once
#include <JuceHeader.h>

namespace theme
{
const juce::Colour bg       { 0xff0c0b10 };
const juce::Colour bgDeep   { 0xff08070b };
const juce::Colour panel    { 0xff15131c };
const juce::Colour cardSel  { 0xff1c1828 };
const juce::Colour seg      { 0xff121018 };
const juce::Colour border   { 0xff24212f };
const juce::Colour line     { 0xff2a2735 };
const juce::Colour accent   { 0xff8b5cf6 };
const juce::Colour accentLt { 0xffa78bfa };
const juce::Colour accentTx { 0xffc4b5fd };
const juce::Colour accentBg { 0xff231d36 };
const juce::Colour ink     { 0xffece9f5 };
const juce::Colour textDim  { 0xffb7b2c6 };
const juce::Colour muted    { 0xff9a95ab };
const juce::Colour faint    { 0xff6b6480 };
const juce::Colour amber    { 0xfff5b74a };
const juce::Colour amberBg  { 0xff2e2614 };

inline juce::String sansName()
{
   #if JUCE_MAC
    return "Helvetica Neue";
   #elif JUCE_WINDOWS
    return "Segoe UI";
   #else
    return juce::Font::getDefaultSansSerifFontName();
   #endif
}

inline juce::String monoName()
{
   #if JUCE_MAC
    return "Menlo";
   #elif JUCE_WINDOWS
    return "Consolas";
   #else
    return juce::Font::getDefaultMonospacedFontName();
   #endif
}

inline juce::Font ui (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions (sansName(), size, bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font mono (float size)
{
    return juce::Font (juce::FontOptions (monoName(), size, juce::Font::plain));
}

// Draws the knob used across the UI. value 0..1.
inline void drawKnob (juce::Graphics& g, juce::Rectangle<float> r, float value, float thickness)
{
    const auto c = r.getCentre();
    const float radius = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f - thickness * 0.5f - 1.0f;
    const float a0 = juce::MathConstants<float>::pi * -0.75f, a1 = juce::MathConstants<float>::pi * 0.75f;
    const float av = a0 + (a1 - a0) * juce::jlimit (0.0f, 1.0f, value);

    g.setColour (bgDeep);
    g.fillEllipse (juce::Rectangle<float> (radius * 1.5f, radius * 1.5f).withCentre (c));

    juce::Path track;
    track.addCentredArc (c.x, c.y, radius, radius, 0, a0, a1, true);
    g.setColour (line);
    g.strokePath (track, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (value > 0.005f)
    {
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, radius, radius, 0, a0, av, true);
        g.setColour (accent);
        g.strokePath (arc, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const float dotR = radius - thickness * 2.2f;
    const juce::Point<float> dot (c.x + dotR * std::sin (av), c.y - dotR * std::cos (av));
    g.setColour (ink);
    g.fillEllipse (juce::Rectangle<float> (thickness * 1.2f, thickness * 1.2f).withCentre (dot));
}

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel()
    {
        setColour (juce::ComboBox::backgroundColourId, bg);
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff2e2a3a));
        setColour (juce::ComboBox::textColourId, ink);
        setColour (juce::ComboBox::arrowColourId, muted);
        setColour (juce::PopupMenu::backgroundColourId, panel);
        setColour (juce::PopupMenu::textColourId, ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, accentBg);
        setColour (juce::PopupMenu::highlightedTextColourId, ink);
        setColour (juce::TooltipWindow::backgroundColourId, panel);
        setColour (juce::TooltipWindow::textColourId, ink);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return ui (13.0f); }
    juce::Font getPopupMenuFont() override { return ui (13.0f); }
    juce::Font getTextButtonFont (juce::TextButton& b, int) override
    {
        const float size = (float) b.getProperties().getWithDefault ("fontSize", 13.0);
        return b.getProperties()["mono"] ? mono (size) : ui (size, (bool) b.getProperties()["bold"]);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (box.hasKeyboardFocus (true) ? accentLt : box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (r, 8.0f, 1.0f);
        juce::Path arrow;
        const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
        arrow.startNewSubPath (ax - 4, ay - 2);
        arrow.lineTo (ax, ay + 2);
        arrow.lineTo (ax + 4, ay - 2);
        g.setColour (muted);
        g.strokePath (arrow, juce::PathStrokeType (1.5f));
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (10, 1, box.getWidth() - 34, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    // TextButton styles via properties: "style" = seg | primary | outline | ghost | chip | amber | card
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        const auto style = b.getProperties()["style"].toString();
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const float rad = (float) b.getProperties().getWithDefault ("radius", 8.0);
        const bool on = b.getToggleState();
        juce::Colour fill = juce::Colours::transparentBlack, stroke = juce::Colours::transparentBlack;

        if (style == "seg")       { fill = on ? accent : juce::Colours::transparentBlack; }
        else if (style == "primary") { fill = accent; }
        else if (style == "outline") { stroke = accent; fill = on ? accentBg : juce::Colours::transparentBlack; }
        else if (style == "ghost")   { stroke = juce::Colour (0xff2e2a3a); }
        else if (style == "chip")    { stroke = on ? accent : line; fill = on ? juce::Colour (0xff2a1f4a) : juce::Colours::transparentBlack; }
        else if (style == "family")  { stroke = on ? accent : line; fill = on ? accentBg : juce::Colour (0xff0f0d14); }
        else if (style == "amber")   { fill = amber; }
        else if (style == "amberGhost") { stroke = juce::Colour (0xff4a4458); fill = on ? amberBg : juce::Colours::transparentBlack; }
        else if (style == "box")     { stroke = border; fill = seg; }
        else if (style == "text")    { }

        if (! b.isEnabled()) fill = fill.withMultipliedAlpha (0.5f);
        if (over && b.isEnabled()) fill = fill.isTransparent() ? juce::Colours::white.withAlpha (0.04f) : fill.brighter (0.08f);
        if (down) fill = fill.darker (0.1f);

        g.setColour (fill);
        g.fillRoundedRectangle (r, rad);
        if (! stroke.isTransparent())
        {
            g.setColour (stroke);
            g.drawRoundedRectangle (r, rad, 1.0f);
        }
        if (b.hasKeyboardFocus (false))
        {
            g.setColour (accentTx);
            g.drawRoundedRectangle (r.expanded (1.5f), rad + 1.5f, 1.5f);
        }
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        const auto style = b.getProperties()["style"].toString();
        const bool on = b.getToggleState();
        juce::Colour c = ink;
        if (style == "seg") c = on ? juce::Colours::white : textDim;
        else if (style == "primary") c = juce::Colours::white;
        else if (style == "amber") c = juce::Colour (0xff1a1408);
        else if (style == "text") c = accentTx;
        else if (style == "chip") c = b.isEnabled() ? ink : faint;
        if (! b.isEnabled() && style != "chip") c = faint;
        g.setFont (getTextButtonFont (b, b.getHeight()));
        g.setColour (c);
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 0), juce::Justification::centred, 1, 0.9f);
    }

    // Pill switch
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        auto r = b.getLocalBounds().toFloat();
        auto pill = juce::Rectangle<float> (32.0f, 18.0f).withCentre ({ 16.0f + 0.5f, r.getCentreY() });
        if (b.getButtonText().isEmpty()) pill = pill.withCentre (r.getCentre());
        const bool on = b.getToggleState();
        g.setColour (on ? accent : line);
        g.fillRoundedRectangle (pill, 9.0f);
        g.setColour (juce::Colours::white);
        g.fillEllipse (juce::Rectangle<float> (12, 12).withCentre ({ on ? pill.getRight() - 9.0f : pill.getX() + 9.0f, pill.getCentreY() }));
        if (b.hasKeyboardFocus (false))
        {
            g.setColour (accentTx);
            g.drawRoundedRectangle (pill.expanded (2.0f), 11.0f, 1.5f);
        }
        if (b.getButtonText().isNotEmpty())
        {
            g.setColour (textDim);
            g.setFont (ui (12.0f));
            g.drawText (b.getButtonText(), r.withTrimmedLeft (pill.getRight() + 8.0f), juce::Justification::centredLeft);
        }
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider& s) override
    {
        const float thick = (float) s.getProperties().getWithDefault ("thickness", 3.5);
        drawKnob (g, juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h), pos, thick);
        if (s.hasKeyboardFocus (false))
        {
            g.setColour (accentTx.withAlpha (0.6f));
            g.drawEllipse (juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (1.0f), 1.0f);
        }
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                           juce::Slider::SliderStyle, juce::Slider& s) override
    {
        const float cy = (float) y + (float) h * 0.5f;
        auto track = juce::Rectangle<float> ((float) x, cy - 3.0f, (float) w, 6.0f);
        g.setColour (line);
        g.fillRoundedRectangle (track, 3.0f);
        g.setColour (accent);
        g.fillRoundedRectangle (track.withRight (pos), 3.0f);
        const auto thumb = juce::Rectangle<float> (18, 18).withCentre ({ pos, cy });
        g.setColour (ink);
        g.fillEllipse (thumb);
        g.setColour (accent);
        g.drawEllipse (thumb.reduced (1.5f), 3.0f);
        if (s.hasKeyboardFocus (false))
        {
            g.setColour (accentTx);
            g.drawEllipse (thumb.expanded (3.0f), 1.5f);
        }
    }

    int getSliderThumbRadius (juce::Slider&) override { return 9; }
};
} // namespace theme
