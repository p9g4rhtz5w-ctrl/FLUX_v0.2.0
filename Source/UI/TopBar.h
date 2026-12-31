#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"

namespace flux
{
class TopBar : public juce::Component
{
public:
    explicit TopBar (FluxProcessor&);
    std::function<void (int)> onTab;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    juce::Rectangle<int> tabBounds (int) const;
    FluxProcessor& proc;
    juce::Image crown;
};
}
