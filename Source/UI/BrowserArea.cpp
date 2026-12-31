#include "BrowserArea.h"
#include "BinaryData.h"

namespace flux
{
namespace
{
    // Coordenadas locales: origen en (0, 95) de la referencia.
    const juce::Rectangle<int> sidebar (13, 20, 150, 330), heroR (173, 22, 456, 327),
                               browser (1157, 4, 277, 348), info (1439, 4, 221, 348),
                               prev (178, 265, 36, 40), next (588, 265, 36, 40);
}

BrowserArea::BrowserArea (FluxProcessor& p) : proc (p), list (p)
{
    addAndMakeVisible (list);
    list.setBounds (1163, 108, 266, 238);
    addAndMakeVisible (search);
    search.setBounds (1168, 43, 255, 28);
    search.setTextToShowWhenEmpty ("Buscar preset...", col::dim);
    search.setColour (juce::TextEditor::backgroundColourId, col::panel);
    search.setColour (juce::TextEditor::outlineColourId, col::edge);
    search.onTextChange = [this] { list.search = search.getText(); list.refresh(); };
    hero  = juce::ImageCache::getFromMemory (BinaryData::guitar_hero_png,  BinaryData::guitar_hero_pngSize);
    thumb = juce::ImageCache::getFromMemory (BinaryData::guitar_thumb_png, BinaryData::guitar_thumb_pngSize);
}

void BrowserArea::select (int c)
{
    proc.category = (c + 10) % 10;
    const auto found = proc.presetsFor (proc.category, {}, false);
    if (! found.empty()) proc.loadPreset (found.front());
    refresh();
}

void BrowserArea::paint (juce::Graphics& g)
{
    const int cat = proc.category;
    const juce::String name (categories[cat]);
    const int index = proc.currentIndex();
    const bool matches = index >= 0 && proc.presets[(size_t) index].category == cat;
    const auto title = matches ? proc.currentName : juce::String ("Sin preset");
    const auto style = matches ? proc.presets[(size_t) index].style : juce::String ("-");

    drawPanel (g, sidebar);
    drawText (g, "INSTRUMENTS", { 23, 26, 135, 24 }, 17.0f, col::text, juce::Justification::centredLeft, true);
    for (int i = 0; i < 10; ++i)
    {
        const juce::Rectangle<int> row (15, 58 + i * 29, 146, 29);
        if (i == cat) { g.setColour (col::violet.withAlpha (0.85f)); g.fillRoundedRectangle (row.toFloat(), 5.0f); }
        drawText (g, categories[i], row.withTrimmedLeft (38), 15.0f);
        g.setColour (i == cat ? juce::Colours::white : col::dim);
        g.drawEllipse ((float) row.getX() + 13.0f, (float) row.getCentreY() - 5.0f, 10.0f, 10.0f, 1.5f);
    }

    drawPanel (g, heroR);
    if (cat == 0)
        g.drawImage (hero, heroR.reduced (1).toFloat());
    else
        drawText (g, "Foto de " + name + " pendiente", heroR.withTrimmedBottom (60), 20.0f, col::dim,
                  juce::Justification::centred);
    g.setColour (juce::Colour (0xc0060818));
    g.fillRect (heroR.getX() + 1, 260, heroR.getWidth() - 2, 52);
    drawText (g, name, { 220, 264, 330, 22 }, 19.0f, col::text, juce::Justification::centredLeft, true);
    drawText (g, title, { 220, 287, 340, 20 }, 15.0f);
    drawText (g, "<", prev, 30.0f, col::text, juce::Justification::centred);
    drawText (g, ">", next, 30.0f, col::text, juce::Justification::centred);

    drawPanel (g, browser);
    drawText (g, "PRESET BROWSER", { 1170, 12, 250, 24 }, 17.0f, col::text, juce::Justification::centredLeft, true);
    g.setColour (col::violet.withAlpha (0.85f));
    g.fillRoundedRectangle (1166.0f, 80.0f, 258.0f, 26.0f, 4.0f);
    drawText (g, name, { 1180, 80, 200, 26 }, 15.0f, col::text, juce::Justification::centredLeft, true);
    if (proc.presetsFor (cat, search.getText(), false).empty())
        drawText (g, emptyMessage (cat), { 1175, 120, 240, 80 }, 14.0f, col::amber);

    drawPanel (g, info);
    const juce::Rectangle<int> pic (1449, 15, 201, 128);
    if (cat == 0) g.drawImage (thumb, pic.toFloat());
    else          drawText (g, "Sin foto", pic, 15.0f, col::dim, juce::Justification::centred);
    drawText (g, title, { 1451, 148, 200, 26 }, 18.0f, col::text, juce::Justification::centredLeft, true);
    const juce::String keys[] = { "Category:", "Estilo:", "Type:", "Size:" },
                       vals[] = { name, style, matches ? "Sintetizador" : "-", "-" };
    for (int i = 0; i < 4; ++i)
    {
        drawText (g, keys[i], { 1451, 182 + i * 23, 85, 22 }, 14.0f, col::dim.brighter());
        drawText (g, vals[i], { 1538, 182 + i * 23, 110, 22 }, 14.0f);
    }
    if (matches)
        drawText (g, proc.presets[(size_t) index].patch[arpBeats] > 0.0f
                        ? "Manten varias notas: se arpegian al tempo." : "Sonido creado por sintesis.",
                  { 1451, 280, 198, 58 }, 13.0f, col::dim.brighter());
}

void BrowserArea::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    for (int i = 0; i < 10; ++i)
        if (juce::Rectangle<int> (15, 58 + i * 29, 146, 29).contains (p)) select (i);
    if (prev.contains (p)) { proc.stepPreset (-1); refresh(); }
    if (next.contains (p)) { proc.stepPreset (1); refresh(); }
}
}
