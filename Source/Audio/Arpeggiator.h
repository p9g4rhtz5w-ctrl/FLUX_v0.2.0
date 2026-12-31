#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <bitset>

namespace flux
{
// Convierte las notas mantenidas en una secuencia al tempo. Modos: arriba, abajo, ida y vuelta, azar.
class Arpeggiator
{
public:
    void reset()   { held.reset(); physical.reset(); pedal = false; playing = -1; index = 0; wait = 0.0; }

    void process (juce::MidiBuffer& midi, int numSamples, double stepSamples, int mode, int octaves)
    {
        juce::MidiBuffer out;
        const bool wasEmpty = held.none();
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            const auto n = (size_t) juce::jlimit (0, 127, m.getNoteNumber());
            if (m.isNoteOn())        { physical.set (n); held.set (n); velocity = m.getFloatVelocity(); }
            else if (m.isNoteOff())  { physical.reset (n); if (! pedal) held.reset (n); }
            else if (m.isController() && m.getControllerNumber() == 64)
            {
                pedal = m.getControllerValue() >= 64;
                if (! pedal) held &= physical;
            }
            else
            {
                if (m.isAllNotesOff() || m.isAllSoundOff()) { held.reset(); physical.reset(); }
                out.addEvent (m, meta.samplePosition);
            }
        }
        if (wasEmpty && held.any()) { index = 0; wait = 0.0; }
        if (held.none() && playing >= 0) { out.addEvent (juce::MidiMessage::noteOff (1, playing), 0); playing = -1; }

        for (; held.any() && wait < numSamples; wait += stepSamples)
        {
            const int at = juce::jmax (0, (int) wait);
            if (playing >= 0) out.addEvent (juce::MidiMessage::noteOff (1, playing), at);
            playing = next (mode, octaves);
            out.addEvent (juce::MidiMessage::noteOn (1, playing, velocity), at);
        }
        if (held.any()) wait -= numSamples;
        midi.swapWith (out);
    }

private:
    int next (int mode, int octaves)
    {
        juce::Array<int> notes;
        for (int o = 0; o < juce::jmax (1, octaves); ++o)
            for (int n = 0; n < 128; ++n)
                if (held.test ((size_t) n) && n + 12 * o < 128) notes.add (n + 12 * o);
        const int size = notes.size();
        if (mode == 3) return notes[random.nextInt (size)];
        if (mode == 1) return notes[size - 1 - (index++ % size)];
        if (mode == 2 && size > 1)
        {
            const int k = index++ % (2 * size - 2);
            return notes[k < size ? k : 2 * size - 2 - k];
        }
        return notes[index++ % size];
    }

    std::bitset<128> held, physical;
    juce::Random random;
    double wait = 0.0;
    float velocity = 0.8f;
    int playing = -1, index = 0;
    bool pedal = false;
};
}
