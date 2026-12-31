#include "PresetList.h"

namespace flux
{
juce::String emptyMessage (int category)
{
    if (category == 0 || category == 9)
        return juce::String (categories[category]) + " necesita grabaciones reales (muestras). Aun no esta disponible.";
    return "No hay presets con ese filtro.";
}

PresetList::PresetList (FluxProcessor& p) : proc (p)
{
    box.setModel (this);
    box.setRowHeight (23);
    box.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (box);
}

void PresetList::refresh()
{
    auto updated = proc.presetsFor (proc.category, search, onlyFavourites);
    if (updated != rows)
    {
        rows = std::move (updated);
        box.updateContent();
    }
    box.repaint();
}

void PresetList::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool)
{
    if (row < 0 || row >= (int) rows.size() || rows[(size_t) row] >= (int) proc.presets.size()) return;
    const auto& pr = proc.presets[(size_t) rows[(size_t) row]];
    if (pr.name == proc.currentName) { g.setColour (col::violet.withAlpha (0.7f)); g.fillRoundedRectangle (0.0f, 1.0f, (float) w - 2.0f, (float) h - 2.0f, 4.0f); }

    juce::Path star;
    star.addStar ({ 14.0f, (float) h * 0.5f }, 5, 3.0f, 7.0f);
    g.setColour (col::amber);
    if (proc.favourites.count (pr.name) != 0) g.fillPath (star);
    else g.strokePath (star, juce::PathStrokeType (1.0f));

    drawText (g, pr.name, { 28, 0, w - 34, h }, 14.0f);
    if (w > 400)
        drawText (g, pr.style, { w - 190, 0, 180, h }, 13.0f, col::dim.brighter(), juce::Justification::centredRight);
}

void PresetList::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (row < 0 || row >= (int) rows.size()) return;
    const int index = rows[(size_t) row];
    if (e.x < 27) proc.toggleFavourite (proc.presets[(size_t) index].name);
    else          proc.loadPreset (index);
    refresh();
}
}
