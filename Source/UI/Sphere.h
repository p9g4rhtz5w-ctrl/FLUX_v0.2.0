#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Theme.h"
#include "../PluginProcessor.h"

namespace flux
{
// Visualizador: analiza por FFT el audio que sale realmente de FLUX.
class Sphere : public juce::Component
{
public:
    explicit Sphere (FluxProcessor& p) : proc (p) {}
    void update();
    void paint (juce::Graphics&) override;
private:
    static constexpr int order = 11, fftSize = 1 << order;
    FluxProcessor& proc;
    juce::dsp::FFT fft { order };
    juce::dsp::WindowingFunction<float> window { fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, fftSize> history {};
    std::array<float, fftSize * 2> spectrum {};
    float low = 0, mid = 0, high = 0, vol = 0, time = 0, spin = 0;
};
}
