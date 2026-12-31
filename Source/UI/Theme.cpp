#include "Theme.h"

namespace flux
{
const char* const categories[10] = { "Guitar", "Bass", "Keys", "Lead", "Pad",
                                     "Pluck", "Brass", "FX", "Arp", "Vocal" };

void drawPanel (juce::Graphics& g, juce::Rectangle<int> r)
{
    const auto f = r.toFloat();
    g.setGradientFill ({ col::panel.brighter (0.06f), f.getX(), f.getY(), col::bg, f.getX(), f.getBottom(), false });
    g.fillRoundedRectangle (f, 7.0f);
    g.setColour (col::edge);
    g.drawRoundedRectangle (f.reduced (0.5f), 7.0f, 1.0f);
}

void drawText (juce::Graphics& g, const juce::String& s, juce::Rectangle<int> r, float size,
               juce::Colour c, juce::Justification j, bool bold)
{
    g.setColour (c);
    g.setFont (juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain)));
    g.drawFittedText (s, r, j, 3, 0.85f);
}

void drawPending (juce::Graphics& g, juce::Rectangle<int> r, int stage)
{
    const auto label = "PENDIENTE - ETAPA " + juce::String (stage);
    const auto tag = r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 8, 170), 20);
    g.setColour (juce::Colour (0xe6120f26));
    g.fillRoundedRectangle (tag.toFloat(), 4.0f);
    g.setColour (col::amber);
    g.drawRoundedRectangle (tag.toFloat(), 4.0f, 1.0f);
    drawText (g, label, tag, 11.5f, col::amber, juce::Justification::centred, true);
}

void drawMeter (juce::Graphics& g, juce::Rectangle<int> r, float peak)
{
    const float db = juce::Decibels::gainToDecibels (peak, -48.0f);
    const float level = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
    constexpr int segments = 16;
    const float h = (float) r.getHeight() / segments;
    for (int i = 0; i < segments; ++i)
    {
        const float frac = (float) (i + 1) / segments;
        auto c = frac > 0.8f ? juce::Colours::orange : frac > 0.6f ? juce::Colours::yellow : juce::Colours::limegreen;
        g.setColour (level >= frac ? c : c.withAlpha (0.14f));
        g.fillRect ((float) r.getX(), (float) r.getBottom() - h * (float) (i + 1), (float) r.getWidth(), h - 2.0f);
    }
}

FluxLook::FluxLook()
{
    setColour (juce::ComboBox::backgroundColourId, col::panel);
    setColour (juce::ComboBox::outlineColourId, col::edge);
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::PopupMenu::backgroundColourId, col::panel);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::violet);
}

void FluxLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                 float start, float end, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 3.0f;
    const auto c = area.getCentre();
    const float angle = start + pos * (end - start);
    const float alpha = s.isEnabled() ? 1.0f : 0.55f;

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, r, r, 0.0f, start, end, true);
    value.addCentredArc (c.x, c.y, r, r, 0.0f, start, angle, true);
    g.setColour (col::edge.withAlpha (alpha));
    g.strokePath (track, juce::PathStrokeType (3.0f));
    g.setColour (col::blue.withAlpha (alpha));
    g.strokePath (value, juce::PathStrokeType (3.0f));

    const float body = r - 5.0f;
    g.setGradientFill ({ juce::Colour (0xff4a5070), c.x, c.y - body, juce::Colour (0xff10132a), c.x, c.y + body, false });
    g.fillEllipse (c.x - body, c.y - body, body * 2.0f, body * 2.0f);
    g.setColour (col::text.withAlpha (alpha));
    g.drawLine ({ c.getPointOnCircumference (body * 0.35f, angle), c.getPointOnCircumference (body * 0.9f, angle) }, 2.2f);
}
}
