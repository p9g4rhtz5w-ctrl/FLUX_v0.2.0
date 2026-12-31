#include "Keyboard.h"

namespace flux
{
namespace
{
    // Origen local: (0, 822) de la referencia.
    const juce::Rectangle<int> sustainB (18, 11, 124, 40), chordB (18, 57, 124, 40),
                               keys (164, 9, 1194, 99), octDown (1360, 78, 14, 30), octUp (1374, 78, 14, 30);
    bool isBlack (int n) { const int p = n % 12; return p == 1 || p == 3 || p == 6 || p == 8 || p == 10; }
}

Keyboard::Keyboard (FluxProcessor& p) : proc (p)
{
    for (int n : { 1, 2, 4, 8, 16, 32 }) poly.addItem (juce::String (n), n);
    for (int v : { 25, 50, 75, 100 })    vel.addItem (juce::String (v) + "%", v);
    poly.onChange = [this] { proc.polyphony = poly.getSelectedId(); };
    vel.onChange  = [this] { proc.velocity  = vel.getSelectedId(); };
    addAndMakeVisible (poly);
    addAndMakeVisible (vel);
    poly.setBounds (1392, 56, 80, 40);
    vel.setBounds (1486, 56, 95, 40);
    syncFromProcessor();
}

void Keyboard::syncFromProcessor()
{
    poly.setSelectedId (proc.polyphony, juce::dontSendNotification);
    vel.setSelectedId (proc.velocity, juce::dontSendNotification);
}

juce::Rectangle<float> Keyboard::keyRect (int note) const
{
    int whites = 0;
    for (int n = firstNote(); n < note; ++n) if (! isBlack (n)) ++whites;
    const float w = (float) keys.getWidth() / whiteCount;
    const float x = (float) keys.getX() + w * (float) whites;
    if (isBlack (note)) return { x - w * 0.3f, (float) keys.getY(), w * 0.6f, (float) keys.getHeight() * 0.62f };
    return { x, (float) keys.getY(), w, (float) keys.getHeight() };
}

int Keyboard::noteAt (juce::Point<int> p) const
{
    if (! keys.contains (p)) return -1;
    for (bool black : { true, false })
        for (int n = firstNote(), whites = 0; whites < whiteCount; ++n)
        {
            if (! isBlack (n)) ++whites;
            if (isBlack (n) == black && keyRect (n).contains (p.toFloat())) return n;
        }
    return -1;
}

void Keyboard::paint (juce::Graphics& g)
{
    drawPanel (g, { 9, 0, 1654, 113 });
    for (bool black : { false, true })
        for (int n = firstNote(), whites = 0; whites < whiteCount; ++n)
        {
            if (! isBlack (n)) ++whites;
            if (isBlack (n) != black) continue;
            const auto r = keyRect (n);
            const bool on = proc.keyboardState.isNoteOnForChannels (0xffff, n);
            auto c = black ? juce::Colour (0xff0a0b14) : juce::Colour (0xffe6e8f4);
            if (on) c = n < 72 ? col::blue : col::violet;
            g.setColour (c);
            g.fillRoundedRectangle (r.reduced (0.7f, 0.0f), 2.0f);
            if (! black && n % 12 == 0)
                drawText (g, "C" + juce::String (n / 12 - 1), r.toNearestInt().removeFromBottom (18), 10.0f,
                          col::edge, juce::Justification::centred);
        }

    auto button = [&g] (juce::Rectangle<int> r, const juce::String& t, bool on)
    {
        g.setColour (on ? col::violet : col::panel);
        g.fillRoundedRectangle (r.toFloat(), 6.0f);
        g.setColour (on ? col::violet.brighter() : col::edge);
        g.drawRoundedRectangle (r.toFloat(), 6.0f, 1.0f);
        drawText (g, t, r, 16.0f, col::text, juce::Justification::centred);
    };
    button (sustainB, "Sustain", proc.sustain);
    button (chordB, "Chord (mayor)", proc.chord);
    button ({ 1392, 12, 80, 36 }, "Polyphony", false);
    button ({ 1486, 12, 95, 36 }, "Velocity", false);
    drawText (g, "<", octDown, 17.0f, col::text, juce::Justification::centred, true);
    drawText (g, ">", octUp, 17.0f, col::text, juce::Justification::centred, true);
    drawText (g, "Oct", { 1360, 58, 30, 18 }, 11.0f, col::dim, juce::Justification::centred);
    drawMeter (g, { 1608, 14, 12, 86 }, proc.peakL);
    drawMeter (g, { 1626, 14, 12, 86 }, proc.peakR);
}

void Keyboard::press (int note)
{
    root = note;
    const float v = (float) proc.velocity.load() / 100.0f;
    for (int offset : { 0, 4, 7 })
    {
        if (note + offset <= 127)
        {
            held.add (note + offset);
            proc.keyboardState.noteOn (1, note + offset, v);
        }
        if (! proc.chord) break;
    }
    repaint();
}

void Keyboard::release()
{
    for (int n : held) proc.keyboardState.noteOff (1, n, 0.0f);
    held.clear();
    root = -1;
    repaint();
}

void Keyboard::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    if (sustainB.contains (p))     proc.sustain = ! proc.sustain;
    else if (chordB.contains (p))  proc.chord = ! proc.chord;
    else if (octDown.contains (p)) proc.octave = juce::jmax (-2, proc.octave - 1);
    else if (octUp.contains (p))   proc.octave = juce::jmin (2, proc.octave + 1);
    else if (const int n = noteAt (p); n >= 0) press (n);
    repaint();
}

void Keyboard::mouseDrag (const juce::MouseEvent& e)
{
    if (root < 0) return;
    const int n = noteAt (e.getPosition());
    if (n == root) return;
    release();
    if (n >= 0) press (n);
}
}
