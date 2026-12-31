#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Audio/SynthEngine.h"
#include "Audio/ScopeFifo.h"
#include "Audio/Arpeggiator.h"
#include <set>

class FluxProcessor : public juce::AudioProcessor
{
public:
    FluxProcessor();

    void prepareToPlay (double sampleRate, int blockSize) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                  { return true; }
    const juce::String getName() const override      { return "FLUX"; }
    bool acceptsMidi() const override                { return true; }
    bool producesMidi() const override               { return false; }
    double getTailLengthSeconds() const override     { return 3.0; }
    int getNumPrograms() override                    { return 1; }
    int getCurrentProgram() override                 { return 0; }
    void setCurrentProgram (int) override            {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState params;
    juce::MidiKeyboardState keyboardState;
    flux::ScopeFifo scope;

    // ---- Libreria (solo hilo de interfaz) ----
    std::vector<flux::Preset> presets;                    // fabrica + usuario
    std::set<juce::String> favourites;
    juce::String currentName;
    void loadPreset (int index);
    int  currentIndex() const;
    void stepPreset (int direction);                      // dentro de la categoria actual
    std::vector<int> presetsFor (int category, const juce::String& search, bool onlyFavourites) const;
    bool saveUserPreset (const juce::String& name);
    void toggleFavourite (const juce::String& name);
    juce::File dataFolder;                                // Documentos/FLUX
    void reloadLibrary();

    // Estado de interfaz que se guarda con el proyecto
    std::atomic<int>  category { 0 }, tab { 0 }, polyphony { 16 }, velocity { 100 }, octave { 0 };
    std::atomic<bool> sustain { false }, chord { false };

    // Lecturas para los medidores
    std::atomic<float> peakL { 0.0f }, peakR { 0.0f };
    std::atomic<int>   voiceCount { 0 };
    double cpuLoad() const   { return load.getLoadAsProportion(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void setPatch (const flux::Patch&);
    flux::SynthEngine synth;
    flux::Arpeggiator arp;
    flux::Patch pending;
    juce::SpinLock patchLock;
    bool arpWasOn = false;
    juce::AudioProcessLoadMeasurer load;
    juce::SmoothedValue<float> gainL, gainR;
    bool sustainSent = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FluxProcessor)
};
