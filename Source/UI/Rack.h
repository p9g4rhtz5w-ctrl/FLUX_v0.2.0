#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"

namespace flux
{
// Amp, cabinet, mic, efectos, modulacion, slide y master.
class Rack : public juce::Component
{
public:
    explicit Rack (FluxProcessor&);
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
private:
    FluxProcessor& proc;
    juce::Image amp, cab, mic;
    std::array<juce::Slider, 9> idle;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 4> modAtt;
    juce::Slider volume, pan;
    juce::AudioProcessorValueTreeState::SliderAttachment volAtt, panAtt;
};
}
