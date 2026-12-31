#include "TopBar.h"
#include "BinaryData.h"

namespace flux
{
TopBar::TopBar (FluxProcessor& p) : proc (p)
{
    crown = juce::ImageCache::getFromMemory (BinaryData::crown_png, BinaryData::crown_pngSize);
}

// El componente empieza en y = 32 de la referencia.
juce::Rectangle<int> TopBar::tabBounds (int i) const
{
    const int x[] = { 468, 603, 750, 898, 1030, 1185 };
    return { x[i], 1, x[i + 1] - x[i], 51 };
}

void TopBar::paint (juce::Graphics& g)
{
    g.setFont (juce::Font (juce::FontOptions (52.0f, juce::Font::bold | juce::Font::italic)));
    g.setGradientFill ({ juce::Colours::white, 0.0f, 12.0f, juce::Colour (0xff8890b8), 0.0f, 55.0f, false });
    g.drawText ("FLUX", 42, 0, 200, 48, juce::Justification::centredLeft);
    drawText (g, "MULTI-INSTRUMENT VST", { 44, 46, 215, 16 }, 12.5f, col::text, juce::Justification::centredLeft, true);

    g.drawImageAt (crown, 343, 4);
    drawText (g, "Dj. Nelson", { 290, 24, 142, 20 }, 19.0f, col::text, juce::Justification::centred, true);
    drawText (g, juce::String::fromUTF8 ("\"El Ni\xc3\xb1o\""), { 290, 44, 142, 20 }, 17.0f, col::text,
              juce::Justification::centred, true);

    const char* names[] = { "Play", "Libreria", "Piano Roll", "Edit", "Store" };
    for (int i = 0; i < 5; ++i)
    {
        const auto r = tabBounds (i);
        const bool on = proc.tab == i;
        if (on)
        {
            g.setGradientFill ({ col::violet.withAlpha (0.35f), 0.0f, 0.0f, col::violet.withAlpha (0.8f), 0.0f, 52.0f, false });
            g.fillRoundedRectangle (r.toFloat(), 4.0f);
            g.setColour (col::violet.brighter());
            g.fillRect (r.getX() + 6, r.getBottom() - 3, r.getWidth() - 12, 3);
        }
        drawText (g, names[i], r, 18.0f, on ? juce::Colours::white : col::dim.brighter (0.5f),
                  juce::Justification::centred, on);
    }

    drawText (g, "Voices: " + juce::String (proc.voiceCount.load()), { 1238, 16, 105, 24 }, 17.0f);
    drawText (g, "CPU: " + juce::String (juce::roundToInt (proc.cpuLoad() * 100.0)) + "%", { 1350, 16, 100, 24 }, 17.0f);
    drawMeter (g, { 1470, 12, 8, 34 }, proc.peakL);
    drawMeter (g, { 1482, 12, 8, 34 }, proc.peakR);
}

void TopBar::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < 5; ++i)
        if (tabBounds (i).contains (e.getPosition()) && onTab) onTab (i);
}
}
