#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"
#include "PresetList.h"

namespace flux
{
// Lista de categorias, imagen principal, navegador de presets y ficha.
class BrowserArea : public juce::Component
{
public:
    explicit BrowserArea (FluxProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void select (int category);
    void refresh()                 { list.refresh(); repaint(); }
private:
    FluxProcessor& proc;
    juce::Image hero, thumb;
    PresetList list;
    juce::TextEditor search;
};
}
