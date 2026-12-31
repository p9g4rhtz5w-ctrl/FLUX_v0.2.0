#include "Rack.h"
#include "BinaryData.h"

namespace flux
{
namespace
{
    const int knobX[] = { 517, 579, 641, 703, 765, 835, 897, 959, 1021 };
}

Rack::Rack (FluxProcessor& p)
    : proc (p), volAtt (p.params, "volume", volume), panAtt (p.params, "pan", pan)
{
    amp = juce::ImageCache::getFromMemory (BinaryData::amp_png, BinaryData::amp_pngSize);
    cab = juce::ImageCache::getFromMemory (BinaryData::cab_png, BinaryData::cab_pngSize);
    mic = juce::ImageCache::getFromMemory (BinaryData::mic_png, BinaryData::mic_pngSize);

    auto setup = [this] (juce::Slider& s)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        addAndMakeVisible (s);
    };
    for (size_t i = 0; i < idle.size(); ++i)
    {
        setup (idle[i]);
        idle[i].setEnabled (false);
        idle[i].setBounds (knobX[i] - 27, 38, 54, 54);
    }
    const char* ids[] = { "cutoff", "reso", "envamt", "pitch" };
    for (size_t i = 0; i < 4; ++i)
    {
        auto& s = idle[5 + i];                      // los de Modulation ya funcionan
        s.setEnabled (true);
        modAtt[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.params, ids[i], s);
        s.setDoubleClickReturnValue (true, 0.0);
    }
    setup (volume); setup (pan);
    volume.setBounds (1349, 34, 76, 76);
    pan.setBounds (1459, 34, 76, 76);
    volume.setDoubleClickReturnValue (true, 0.8);
    pan.setDoubleClickReturnValue (true, 0.0);
}

// Origen local: (0, 452) de la referencia.
void Rack::paint (juce::Graphics& g)
{
    const juce::Rectangle<int> panels[] = { { 13, 0, 161, 128 }, { 177, 0, 169, 128 }, { 347, 0, 131, 128 },
                                            { 483, 0, 316, 128 }, { 803, 0, 251, 128 }, { 1062, 0, 239, 133 },
                                            { 1307, 0, 352, 133 } };
    const char* titles[] = { "AMP", "CABINET", "MIC", "EFFECTS", "MODULATION", "SLIDE", "MASTER" };
    for (int i = 0; i < 7; ++i)
    {
        drawPanel (g, panels[i]);
        drawText (g, titles[i], panels[i].withHeight (30), 14.0f, col::text, juce::Justification::centred, true);
    }

    const bool guitar = proc.category == 0;
    if (guitar)
    {
        g.drawImageAt (amp, 35, 31);
        g.drawImageAt (cab, 221, 31);
        g.drawImageAt (mic, 380, 29);
    }
    const char* names[] = { "Fender Twin", "4x12 Vintage", "Center" };
    for (int i = 0; i < 3; ++i)
        drawText (g, guitar ? names[i] : "Solo Guitar", panels[i].withTrimmedTop (102), 14.0f,
                  guitar ? col::text : col::dim, juce::Justification::centred, true);

    const char* knobs[] = { "Reverb", "Delay", "Chorus", "Flanger", "Phaser", "Cutoff", "Resonance", "Filter Env", "Pitch" };
    for (int i = 0; i < 9; ++i)
        drawText (g, knobs[i], { knobX[i] - 32, 96, 64, 18 }, 12.5f, col::text, juce::Justification::centred);

    const char* slide[] = { "Mode:", "Curve:", "Time:", "Amount:" };
    const char* values[] = { "Note", "Smooth", "180 ms", "75%" };
    for (int i = 0; i < 4; ++i)
    {
        drawText (g, slide[i], { 1076, 37 + i * 23, 80, 20 }, 14.0f, col::dim.brighter());
        drawText (g, values[i], { 1190, 37 + i * 23, 90, 20 }, 14.0f, col::dim);
    }

    drawText (g, "Volume", { 1347, 108, 80, 18 }, 14.0f, col::text, juce::Justification::centred);
    drawText (g, "Pan", { 1457, 108, 80, 18 }, 14.0f, col::text, juce::Justification::centred);
    drawMeter (g, { 1571, 30, 11, 92 }, proc.peakL);
    drawMeter (g, { 1589, 30, 11, 92 }, proc.peakR);
}

void Rack::paintOverChildren (juce::Graphics& g)
{
    drawPending (g, { 13, 60, 465, 20 }, 4);
    drawPending (g, { 483, 55, 316, 20 }, 4);
    drawPending (g, { 1062, 62, 239, 20 }, 6);
}
}
