#pragma once
#include "PluginProcessor.h"
#include "UI/Theme.h"
#include "UI/TopBar.h"
#include "UI/BrowserArea.h"
#include "UI/Sphere.h"
#include "UI/Rack.h"
#include "UI/LowerArea.h"
#include "UI/Keyboard.h"
#include "UI/PresetList.h"

// Paginas Libreria (funcional) y Piano Roll, Edit, Store (pendientes).
class PageView : public juce::Component
{
public:
    explicit PageView (FluxProcessor&);
    void refresh();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    FluxProcessor& proc;
    flux::PresetList list;
    juce::TextEditor search, newName;
    juce::ToggleButton favourites { "Solo favoritos" };
    juce::TextButton save { "Guardar como preset" };
    juce::String status;
};

// Lienzo fijo de 1672 x 909 que se escala entero.
class Canvas : public juce::Component
{
public:
    explicit Canvas (FluxProcessor&);
    void refresh();
    void showTab (int);
    void paint (juce::Graphics& g) override { g.fillAll (flux::col::bg); }

    FluxProcessor& proc;
    flux::TopBar top;
    flux::BrowserArea browser;
    flux::Sphere sphere;
    flux::Rack rack;
    flux::LowerArea lower;
    flux::Keyboard keyboard;
    PageView page;
};

class FluxEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit FluxEditor (FluxProcessor&);
    ~FluxEditor() override;
    void resized() override;
    Canvas& getCanvas() { return canvas; }
private:
    void timerCallback() override { canvas.refresh(); }
    flux::FluxLook look;
    Canvas canvas;
};
