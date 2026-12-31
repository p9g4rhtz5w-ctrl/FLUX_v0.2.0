// Prueba automatica: audio, controles, estado y captura de la interfaz.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <iostream>

static int failures = 0;
static void check (bool ok, const char* what)
{
    std::cout << (ok ? "OK    " : "FALLO ") << what << std::endl;
    if (! ok) ++failures;
}

static float run (FluxProcessor& p, juce::MidiBuffer midi, int blocks, float* right = nullptr)
{
    juce::AudioBuffer<float> b (2, 512);
    float peak = 0.0f, peakR = 0.0f;
    for (int i = 0; i < blocks; ++i)
    {
        p.processBlock (b, midi);
        midi.clear();
        peak  = juce::jmax (peak,  b.getMagnitude (0, 0, 512));
        peakR = juce::jmax (peakR, b.getMagnitude (1, 0, 512));
    }
    if (right != nullptr) *right = peakR;
    return peak;
}

static juce::MidiBuffer note (bool on, int n)
{
    juce::MidiBuffer m;
    m.addEvent (on ? juce::MidiMessage::noteOn (1, n, 0.8f) : juce::MidiMessage::noteOff (1, n), 0);
    return m;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    FluxProcessor p;
    p.setPlayConfigDetails (0, 2, 44100.0, 512);
    p.prepareToPlay (44100.0, 512);

    check (run (p, {}, 10) < 1.0e-9f, "silencio sin notas");
    check (run (p, note (true, 60), 10) > 0.01f, "una nota MIDI produce audio");
    run (p, note (false, 60), 80);
    check (p.voiceCount == 0, "la voz se libera al soltar");

    p.sustain = true;
    run (p, note (true, 60), 2);
    run (p, note (false, 60), 80);
    check (p.voiceCount == 1, "sustain mantiene la nota");
    p.sustain = false;
    run (p, {}, 80);
    check (p.voiceCount == 0, "al quitar sustain se libera");

    p.polyphony = 2;
    for (int n : { 60, 64, 67, 71 }) run (p, note (true, n), 2);
    check (p.voiceCount == 2, "limite de polifonia");
    for (int n : { 60, 64, 67, 71 }) run (p, note (false, n), 1);
    run (p, {}, 80);

    auto set = [&p] (const char* id, float v) { auto* q = p.params.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    set ("pan", -1.0f);
    run (p, {}, 4);
    float right = 1.0f;
    check (run (p, note (true, 60), 10, &right) > 0.01f && right < 1.0e-6f, "pan a la izquierda");
    set ("volume", 0.0f);
    run (p, {}, 4);
    check (run (p, {}, 4) < 1.0e-6f, "volumen en cero silencia");
    run (p, note (false, 60), 80);
    set ("volume", 0.8f); set ("pan", 0.0f);

    p.category = 3; p.octave = 1;
    juce::MemoryBlock state;
    p.getStateInformation (state);
    FluxProcessor q;
    q.setStateInformation (state.getData(), (int) state.getSize());
    check (q.category == 3 && q.octave == 1 && q.polyphony == 2, "el estado se guarda y se recupera");

    // ---- Libreria ----
    p.dataFolder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("FluxPrueba");
    p.dataFolder.deleteRecursively();
    p.reloadLibrary();
    p.polyphony = 16; p.octave = 0;
    int bad = 0, same = 0;
    std::vector<std::vector<float>> prints;
    for (int i = 0; i < (int) p.presets.size(); ++i)
    {
        p.loadPreset (i);
        p.prepareToPlay (44100.0, 512);
        juce::AudioBuffer<float> a (2, 512);
        auto midi = note (true, 55);
        std::vector<float> print;
        float peak = 0.0f;
        bool finite = true;
        for (int blk = 0; blk < 170; ++blk)          // unos 2 segundos
        {
            p.processBlock (a, midi);
            midi.clear();
            const float m = a.getMagnitude (0, 512);
            finite = finite && std::isfinite (m) && std::isfinite (a.getRMSLevel (0, 0, 512));
            peak = juce::jmax (peak, m);
            print.push_back (a.getRMSLevel (0, 0, 512));
            print.push_back (a.getSample (0, 100));
        }
        if (! finite || peak < 0.01f || peak > 1.0f) { ++bad; std::cout << "  preset malo: " << p.currentName << " " << peak << std::endl; }
        for (const auto& other : prints) if (other == print) ++same;
        prints.push_back (print);
    }
    std::cout << p.presets.size() << " presets" << std::endl;
    check (bad == 0, "todos los presets suenan sin saturar");
    check (same == 0, "no hay dos presets que suenen igual");

    auto find = [&p] (const juce::String& n) { for (int i = 0; i < (int) p.presets.size(); ++i) if (p.presets[(size_t) i].name == n) return i; return -1; };
    p.loadPreset (find ("Arpegio Ascendente"));
    p.prepareToPlay (44100.0, 512);
    run (p, note (true, 60), 40);
    check (run (p, {}, 40) > 0.01f, "el arpegiador sigue sonando con la nota mantenida");
    run (p, note (false, 60), 200);
    check (p.voiceCount == 0, "el arpegiador para al soltar");

    p.loadPreset (find ("Acid Line"));
    set ("cutoff", 2.0f);
    check (p.saveUserPreset ("Mi Acid"), "guardar preset propio");
    check (! p.saveUserPreset ("mi acid"), "rechaza nombres repetidos");
    p.reloadLibrary();
    check (find ("Mi Acid") >= 0 && p.presets[(size_t) find ("Mi Acid")].category == 1, "el preset propio se vuelve a leer");
    p.toggleFavourite ("Mi Acid");
    p.reloadLibrary();
    check (p.presetsFor (1, {}, true).size() == 1, "favoritos guardados");
    juce::MemoryBlock st2;
    p.getStateInformation (st2);
    FluxProcessor r;
    r.setStateInformation (st2.getData(), (int) st2.getSize());
    check (r.currentName == "Mi Acid", "el proyecto recuerda el preset");

    p.loadPreset (find ("Piano Electrico Suave"));
    p.prepareToPlay (44100.0, 512);
    run (p, {}, 100);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    auto& canvas = static_cast<FluxEditor*> (ed.get())->getCanvas();
    ed->setSize (1672, 909);

    for (int n : { 55, 59, 62, 76 }) run (p, note (true, n), 1);
    juce::AudioBuffer<float> b (2, 512);
    juce::MidiBuffer m;
    for (int i = 0; i < 12; ++i)
    {
        for (int k = 0; k < 3; ++k) p.processBlock (b, m);
        canvas.refresh();
    }

    const juce::File dir (argc > 1 ? juce::String (argv[1]) : juce::String ("."));
    auto shot = [&] (const juce::String& name)
    {
        auto f = dir.getChildFile (name);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), out);
    };
    shot ("play.png");
    canvas.showTab (1);
    shot ("libreria.png");

    std::cout << failures << " fallos" << std::endl;
    return failures == 0 ? 0 : 1;
}
