#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"

namespace flux
{
// Teclado horizontal con raton, iluminacion MIDI, sustain, acorde y octava.
class Keyboard : public juce::Component
{
public:
    explicit Keyboard (FluxProcessor&);
    ~Keyboard() override { release(); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { release(); }
    void syncFromProcessor();
    int noteAt (juce::Point<int>) const;   // -1 si no hay tecla
private:
    static constexpr int whiteCount = 36;
    juce::Rectangle<float> keyRect (int note) const;
    int firstNote() const { return 36 + 12 * proc.octave.load(); }
    void press (int note);
    void release();
    FluxProcessor& proc;
    juce::ComboBox poly, vel;
    juce::Array<int> held;
    int root = -1;
};
}
