#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace flux
{
namespace col
{
    const juce::Colour bg { 0xff05071a }, panel { 0xff0c1030 }, edge { 0xff2a3170 },
                       violet { 0xff8a2be2 }, blue { 0xff1e90ff }, cyan { 0xff28e0d8 },
                       text { 0xffe8ebff }, dim { 0xff7c84b0 }, amber { 0xffffb020 };
}

extern const char* const categories[10];

// Todas las coordenadas son las de la imagen de referencia (1672 x 941).
constexpr int designW = 1672, designTop = 32, designH = 941 - designTop;

void drawPanel (juce::Graphics&, juce::Rectangle<int>);
void drawText (juce::Graphics&, const juce::String&, juce::Rectangle<int>, float size,
               juce::Colour = col::text, juce::Justification = juce::Justification::centredLeft,
               bool bold = false);
void drawPending (juce::Graphics&, juce::Rectangle<int>, int stage);
void drawMeter (juce::Graphics&, juce::Rectangle<int>, float peak);

class FluxLook : public juce::LookAndFeel_V4
{
public:
    FluxLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
};
}
