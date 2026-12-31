#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"

namespace flux
{
// Lista de presets con estrella de favorito. Se usa en Play y en Libreria.
class PresetList : public juce::Component, private juce::ListBoxModel
{
public:
    explicit PresetList (FluxProcessor&);
    void refresh();
    void resized() override                  { box.setBounds (getLocalBounds()); }
    juce::String search;
    bool onlyFavourites = false;
private:
    int getNumRows() override                { return (int) rows.size(); }
    void paintListBoxItem (int, juce::Graphics&, int, int, bool) override;
    void listBoxItemClicked (int, const juce::MouseEvent&) override;
    FluxProcessor& proc;
    juce::ListBox box;
    std::vector<int> rows;
};

juce::String emptyMessage (int category);
}
