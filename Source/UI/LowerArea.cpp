#include "LowerArea.h"

namespace flux
{
// Origen local: (0, 585) de la referencia.
void LowerArea::paint (juce::Graphics& g)
{
    g.setColour (col::violet.withAlpha (0.45f));
    g.fillRoundedRectangle (13.0f, 3.0f, 131.0f, 34.0f, 5.0f);
    drawText (g, "Piano Roll", { 13, 3, 131, 34 }, 15.0f, col::text, juce::Justification::centred);
    drawText (g, "Automation", { 150, 3, 130, 34 }, 15.0f, col::dim, juce::Justification::centred);

    const juce::Rectangle<int> roll (13, 41, 997, 185);
    drawPanel (g, roll);
    for (int y = 60; y < 224; y += 14)
    {
        g.setColour (col::edge.withAlpha (0.3f));
        g.drawHorizontalLine (y, 90.0f, 1008.0f);
    }
    for (int x = 90; x < 1008; x += 48)
    {
        g.setColour (col::edge.withAlpha ((x - 90) % 192 == 0 ? 0.9f : 0.3f));
        g.drawVerticalLine (x, 43.0f, 224.0f);
    }
    for (int i = 0; i < 12; ++i)
    {
        g.setColour (juce::Colour (0xffd8dcf0));
        g.fillRect (15, 43 + i * 15, 74, 14);
        if (i % 7 != 2 && i % 7 != 6) { g.setColour (col::bg); g.fillRect (15, 53 + i * 15, 44, 9); }
    }
    drawPending (g, roll, 5);

    const juce::Rectangle<int> automation (1018, 32, 363, 194);
    drawPanel (g, automation);
    drawText (g, "Slide Automation", { 1067, 38, 250, 24 }, 15.0f, col::text, juce::Justification::centredLeft, true);
    drawPending (g, automation, 6);

    const juce::Rectangle<int> render (1392, 18, 267, 101), drag (1392, 131, 267, 95);
    drawPanel (g, render);
    drawText (g, "Render Audio (WAV)", render.withHeight (50), 17.0f, col::dim, juce::Justification::centred, true);
    drawPending (g, render.withTrimmedTop (45), 7);
    drawPanel (g, drag);
    drawText (g, "Arrastrar a la Playlist", drag.withHeight (48), 15.0f, col::dim, juce::Justification::centred);
    drawPending (g, drag.withTrimmedTop (40), 7);
}
}
