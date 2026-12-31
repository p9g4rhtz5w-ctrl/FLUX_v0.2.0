#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include "Patch.h"

namespace flux
{
// Ajustes en vivo de los knobs de Modulation.
struct Live { float cutoffOct = 0, reso = 0, envOct = 0, pitch = 0; };

class SynthEngine : public juce::Synthesiser
{
public:
    SynthEngine();
    void setPolyphony (int n)          { limit = juce::jlimit (1, maxVoices, n); }
    void setPatch (const Patch& p)     { patch = p; }      // solo hilo de audio
    int  activeVoices() const;
    static constexpr int maxVoices = 32;
    Patch patch;
    Live live;

protected:
    juce::SynthesiserVoice* findFreeVoice (juce::SynthesiserSound*, int, int, bool) const override;
private:
    std::atomic<int> limit { 16 };
};
}
