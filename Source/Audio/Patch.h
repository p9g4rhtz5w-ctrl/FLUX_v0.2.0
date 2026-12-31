#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <vector>

namespace flux
{
// Todos los parametros de un sonido. El orden de Field es el orden de las tablas de presets.
enum Field { wave1, wave2, mix, semi2, detune, unison, sub, noise, fm, fmRatio,
             attack, decay, sustainLv, release, cutoff, reso, envAmt, fDecay,
             lfoRate, lfoPitch, lfoCut, pitchAmt, pitchTime, drive, gain,
             arpBeats, arpMode, arpOct, numFields };

struct Patch { std::array<float, numFields> v {}; float operator[] (Field f) const { return v[(size_t) f]; } };

struct Preset
{
    juce::String name, style;
    int category = 0;
    Patch patch;
    bool user = false;
};

const std::vector<Preset>& factoryPresets();
juce::String patchToString (const Patch&);
Patch patchFromString (const juce::String&);
}
