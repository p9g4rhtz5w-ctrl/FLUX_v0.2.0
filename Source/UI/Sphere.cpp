#include "Sphere.h"

namespace flux
{
void Sphere::update()
{
    std::array<float, fftSize> in {};
    bool got = false;
    for (int n; (n = proc.scope.pull (in.data(), fftSize)) > 0;)
    {
        std::move (history.begin() + n, history.end(), history.begin());
        std::copy (in.begin(), in.begin() + n, history.end() - n);
        got = true;
    }
    if (! got) for (auto& s : history) s *= 0.5f;

    spectrum.fill (0.0f);
    std::copy (history.begin(), history.end(), spectrum.begin());
    window.multiplyWithWindowingTable (spectrum.data(), fftSize);
    fft.performFrequencyOnlyForwardTransform (spectrum.data());

    const double sr = proc.getSampleRate() > 0 ? proc.getSampleRate() : 44100.0;
    auto band = [&] (double from, double to)
    {
        const int a = juce::jmax (1, (int) (from * fftSize / sr)), b = juce::jmin (fftSize / 2, (int) (to * fftSize / sr));
        float peak = 0.0f;
        for (int i = a; i <= b; ++i) peak = juce::jmax (peak, spectrum[(size_t) i]);
        const float db = juce::Decibels::gainToDecibels (peak / (fftSize / 4), -60.0f);
        return juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 50.0f);
    };
    auto follow = [] (float& v, float target) { v += (target - v) * (target > v ? 0.6f : 0.12f); };
    follow (low, band (30, 250));
    follow (mid, band (250, 2500));
    follow (high, band (2500, 16000));
    float sum = 0.0f;
    for (auto s : history) sum += s * s;
    follow (vol, juce::jmin (1.0f, std::sqrt (sum / fftSize) * 5.0f));

    time += 0.033f;
    spin += 0.012f + mid * 0.09f;
    repaint();
}

void Sphere::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const juce::Point<float> c (b.getCentreX(), b.getCentreY() - 10.0f);
    const float breathe = 1.0f + 0.012f * std::sin (time * 1.4f);
    const float r = 132.0f * breathe + low * 16.0f;

    // Espectro real a ambos lados (graves junto a la esfera)
    for (int i = 0; i < 34; ++i)
    {
        const int bin = juce::jlimit (1, fftSize / 2, (int) std::pow (1.19f, (float) i) + i);
        const float db = juce::Decibels::gainToDecibels (spectrum[(size_t) bin] / (fftSize / 4), -60.0f);
        const float h = 3.0f + juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 54.0f) * 75.0f;
        g.setColour (col::blue.interpolatedWith (col::violet, (float) i / 34.0f).withAlpha (0.75f));
        const float dx = r + 6.0f + (float) i * 3.8f;
        g.fillRect (c.x - dx - 2.0f, c.y - h, 2.0f, h * 2.0f);
        g.fillRect (c.x + dx, c.y - h, 2.0f, h * 2.0f);
    }

    juce::ColourGradient glow (col::blue.withAlpha (0.22f + 0.45f * vol), c.x, c.y,
                               col::blue.withAlpha (0.0f), c.x + r * 1.5f, c.y, true);
    g.setGradientFill (glow);
    g.fillEllipse (c.x - r * 1.5f, c.y - r * 1.5f, r * 3.0f, r * 3.0f);

    juce::ColourGradient ball (juce::Colour (0x22103080), c.x, c.y,
                               col::blue.withAlpha (0.55f + 0.4f * vol), c.x + r, c.y, true);
    ball.addColour (0.75, juce::Colour (0x55202a90));
    g.setGradientFill (ball);
    g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);

    // Anillos en 3D proyectados
    for (int ring = 0; ring < 5; ++ring)
    {
        const float tilt = 0.35f + 0.55f * (float) ring + spin * 0.37f;
        const float turn = spin * (ring % 2 ? -1.0f : 1.0f) + (float) ring * 1.25f;
        juce::Path p;
        for (int i = 0; i <= 90; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / 90.0f;
            const float wob = 1.0f + low * 0.05f * std::sin (a * 3.0f + time * 9.0f);
            const float x = std::cos (a) * r * 0.97f * wob, y = std::sin (a) * std::cos (tilt) * r * 0.97f * wob;
            const juce::Point<float> pt (c.x + x * std::cos (turn) - y * std::sin (turn),
                                         c.y + x * std::sin (turn) + y * std::cos (turn));
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        const auto colour = ring % 2 ? col::violet.brighter (0.4f) : col::cyan;
        g.setColour (colour.withAlpha (0.10f + 0.25f * mid));
        g.strokePath (p, juce::PathStrokeType (7.0f));
        g.setColour (colour.withAlpha (0.45f + 0.5f * mid));
        g.strokePath (p, juce::PathStrokeType (1.4f));
    }

    // Destellos de agudos
    juce::Random rnd ((juce::int64) (time * 30.0f));
    for (int i = 0; i < (int) (high * 34.0f); ++i)
    {
        const auto pt = c.getPointOnCircumference (r * std::sqrt (rnd.nextFloat()), rnd.nextFloat() * 6.2832f);
        g.setColour (juce::Colours::white.withAlpha (0.5f + 0.5f * rnd.nextFloat()));
        g.fillEllipse (pt.x, pt.y, 2.5f, 2.5f);
    }

    g.setColour (juce::Colour (0xffb8d8ff).withAlpha (0.65f + 0.35f * vol));
    g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 2.0f);
    for (int i = 0; i < 4; ++i)
    {
        g.setColour (col::violet.withAlpha ((0.35f - 0.08f * (float) i) * (0.5f + vol)));
        g.drawEllipse (c.x - 90.0f - 35.0f * (float) i, b.getBottom() - 30.0f - 4.0f * (float) i,
                       180.0f + 70.0f * (float) i, 14.0f + 8.0f * (float) i, 1.5f);
    }
}
}
