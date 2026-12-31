#include "PluginEditor.h"
using namespace flux;

PageView::PageView (FluxProcessor& p) : proc (p), list (p)
{
    addChildComponent (list);
    list.setBounds (270, 135, 1340, 500);
    for (auto* e : { &search, &newName })
    {
        addChildComponent (e);
        e->setColour (juce::TextEditor::backgroundColourId, col::panel);
        e->setColour (juce::TextEditor::outlineColourId, col::edge);
    }
    search.setBounds (270, 90, 420, 32);
    search.setTextToShowWhenEmpty ("Buscar por nombre o estilo...", col::dim);
    search.onTextChange = [this] { list.search = search.getText(); refresh(); };
    newName.setBounds (270, 655, 420, 34);
    newName.setTextToShowWhenEmpty ("Nombre del nuevo preset", col::dim);
    newName.setInputRestrictions (40);
    addChildComponent (favourites);
    favourites.setBounds (720, 90, 180, 32);
    favourites.onClick = [this] { list.onlyFavourites = favourites.getToggleState(); refresh(); };
    addChildComponent (save);
    save.setBounds (705, 655, 220, 34);
    save.onClick = [this]
    {
        status = proc.saveUserPreset (newName.getText()) ? "Preset guardado en Documentos/FLUX/Presets"
                                                         : "No se guardo: escribe un nombre que no exista";
        newName.clear();
        refresh();
    };
}

void PageView::refresh()
{
    const bool library = proc.tab == 1;
    for (auto* c : std::initializer_list<juce::Component*> { &list, &search, &newName, &favourites, &save })
        c->setVisible (library);
    if (library) list.refresh();
    repaint();
}

void PageView::paint (juce::Graphics& g)
{
    const int tab = proc.tab;
    drawPanel (g, getLocalBounds().reduced (13, 4));
    const char* titles[] = { "", "LIBRERIA", "PIANO ROLL", "EDIT", "STORE" };
    drawText (g, titles[tab], { 50, 30, 500, 44 }, 32.0f, col::text, juce::Justification::centredLeft, true);

    if (tab == 1)
    {
        for (int i = 0; i < 10; ++i)
        {
            const juce::Rectangle<int> row (40, 90 + i * 54, 210, 46);
            drawPanel (g, row);
            if (proc.category == i) { g.setColour (col::violet.withAlpha (0.7f)); g.fillRoundedRectangle (row.toFloat(), 7.0f); }
            drawText (g, categories[i], row.withTrimmedLeft (16), 17.0f, col::text, juce::Justification::centredLeft, true);
            drawText (g, juce::String ((int) proc.presetsFor (i, {}, false).size()), row.withTrimmedRight (16), 15.0f,
                      col::dim.brighter(), juce::Justification::centredRight);
        }
        if (proc.presetsFor (proc.category, search.getText(), favourites.getToggleState()).empty())
            drawText (g, emptyMessage (proc.category), { 290, 145, 1000, 40 }, 16.0f, col::amber);
        drawText (g, "Seleccionado: " + proc.currentName, { 950, 90, 660, 32 }, 16.0f, col::dim.brighter(),
                  juce::Justification::centredRight);
        drawText (g, status, { 950, 655, 660, 34 }, 15.0f, col::amber);
        return;
    }

    const char* text[] = { "", "",
        "Editor de notas (Etapa 5), Slide por nota y automatizacion (Etapa 6), render WAV y arrastre (Etapa 7).",
        "Osciladores, filtros, envolventes, LFO, efectos y amplificadores.",
        "Instalacion y administracion de expansiones." };
    drawText (g, text[tab], { 50, 110, 1400, 40 }, 18.0f, col::dim.brighter());
    drawPending (g, { 0, 250, getWidth(), 30 }, tab == 2 ? 5 : tab == 3 ? 4 : 9);
}

void PageView::mouseDown (const juce::MouseEvent& e)
{
    if (proc.tab != 1) return;
    for (int i = 0; i < 10; ++i)
        if (juce::Rectangle<int> (40, 90 + i * 54, 210, 46).contains (e.getPosition()))
        {
            proc.category = i;
            const auto found = proc.presetsFor (i, {}, false);
            if (! found.empty()) proc.loadPreset (found.front());
            refresh();
        }
}

Canvas::Canvas (FluxProcessor& p)
    : proc (p), top (p), browser (p), sphere (p), rack (p), keyboard (p), page (p)
{
    for (auto* c : std::initializer_list<juce::Component*> { &top, &browser, &sphere, &rack, &lower, &page, &keyboard })
        addAndMakeVisible (c);

    // y = coordenada de la referencia menos la barra de titulo (32)
    auto place = [] (juce::Component& c, int x, int y, int w, int h) { c.setBounds (x, y - designTop, w, h); };
    place (top,      0, 32, designW, 63);
    place (browser,  0, 95, designW, 355);
    place (sphere,   630, 95, 525, 355);
    place (rack,     0, 452, designW, 133);
    place (lower,    0, 585, designW, 235);
    place (page,     0, 95, designW, 725);
    place (keyboard, 0, 822, designW, 117);
    top.onTab = [this] (int t) { showTab (t); };
    showTab (p.tab);
}

void Canvas::showTab (int t)
{
    proc.tab = t;
    for (auto* c : std::initializer_list<juce::Component*> { &browser, &sphere, &rack, &lower })
        c->setVisible (t == 0);
    page.setVisible (t != 0);
    page.refresh();
    if (t == 0) browser.refresh();
    top.repaint();
}

void Canvas::refresh()
{
    // Si el host restaura un proyecto con la ventana abierta.
    if (page.isVisible() != (proc.tab != 0)) showTab (proc.tab);
    keyboard.syncFromProcessor();
    top.repaint();
    keyboard.repaint();
    if (proc.tab == 0) { sphere.update(); browser.refresh(); rack.repaint(); }
    else page.refresh();
}

FluxEditor::FluxEditor (FluxProcessor& p) : AudioProcessorEditor (p), canvas (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (canvas);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) designW / designH);
    setResizeLimits (836, 455, 2508, 1364);
    setSize (1254, 682);
    startTimerHz (30);
}

FluxEditor::~FluxEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void FluxEditor::resized()
{
    canvas.setBounds (0, 0, designW, designH);
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / designW));
}
