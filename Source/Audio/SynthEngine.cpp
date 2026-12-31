#include "SynthEngine.h"

namespace flux
{
namespace
{
constexpr double twoPi = juce::MathConstants<double>::twoPi;

struct AnySound : juce::SynthesiserSound
{
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

double blep (double t, double dt)
{
    if (t < dt)       { t /= dt;             return t + t - t * t - 1.0; }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt;  return t * t + t + t + 1.0; }
    return 0.0;
}

double osc (int wave, double p, double dt)
{
    switch (wave)
    {
        case 1:  return 2.0 * p - 1.0 - blep (p, dt);
        case 2:  return (p < 0.5 ? 1.0 : -1.0) + blep (p, dt) - blep (std::fmod (p + 0.5, 1.0), dt);
        case 3:  return 1.0 - 4.0 * std::abs (p - 0.5);
        default: return std::sin (twoPi * p);
    }
}

// 2 osciladores + unison + sub + ruido + FM -> saturacion -> filtro paso bajo -> ADSR.
struct SynthVoice : juce::SynthesiserVoice
{
    explicit SynthVoice (const SynthEngine& e) : engine (e) {}

    bool canPlaySound (juce::SynthesiserSound*) override { return true; }

    void startNote (int note, float velocity, juce::SynthesiserSound*, int wheel) override
    {
        p = engine.patch;                       // cada voz conserva su sonido
        midiNote = note;
        level = 0.22f * velocity * p[gain];
        for (auto& x : ph1) x = random.nextDouble();
        ph2 = ph1;
        if (p[unison] < 1.5f) { ph1.fill (0.0); ph2.fill (0.0); }
        subPh = modPh = lfoPh = time = 0.0;
        ic1L = ic2L = ic1R = ic2R = 0.0f;
        env.setSampleRate (getSampleRate());
        env.setParameters ({ p[attack], p[decay], p[sustainLv], p[release] });
        env.reset();
        env.noteOn();
        pitchWheelMoved (wheel);
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff) { env.noteOff(); return; }
        env.reset();
        clearCurrentNote();
    }

    void pitchWheelMoved (int value) override  { bend = 2.0 * (value - 8192) / 8192.0; }
    void controllerMoved (int, int) override   {}

    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int count) override
    {
        const double sr = getSampleRate();
        const int uni = juce::jlimit (1, 7, (int) p[unison]);
        const float norm = 1.0f / std::sqrt ((float) uni);
        std::array<double, 7> ratio {};
        std::array<float, 7> panL {}, panR {};
        for (int u = 0; u < uni; ++u)
        {
            const float pos = uni > 1 ? (float) u / (float) (uni - 1) * 2.0f - 1.0f : 0.0f;
            ratio[(size_t) u] = std::pow (2.0, pos * p[detune] / 1200.0);
            panL[(size_t) u] = norm * (1.0f - 0.6f * juce::jmax (0.0f, pos));
            panR[(size_t) u] = norm * (1.0f + 0.6f * juce::jmin (0.0f, pos));
        }
        const double ratio2 = std::pow (2.0, p[semi2] / 12.0 + (uni == 1 ? p[detune] / 1200.0 : 0.0));
        const float resonance = juce::jlimit (0.0f, 0.95f, p[reso] + engine.live.reso);

        int i = start, end = start + count;
        while (i < end && isVoiceActive())
        {
            // Control a bloques de 16 muestras: LFO, envolventes de tono y filtro.
            const int n = juce::jmin (16, end - i);
            const double lfo = std::sin (lfoPh * twoPi);
            const double pitchEnv = p[pitchAmt] * std::exp (-time / juce::jmax (0.005, (double) p[pitchTime]) * 3.0);
            const double semis = midiNote - 69 + bend + engine.live.pitch + lfo * p[lfoPitch] + pitchEnv;
            const double step = juce::jmin (0.45, 440.0 * std::pow (2.0, semis / 12.0) / sr);

            const double fEnv = (p[envAmt] + engine.live.envOct) * std::exp (-time / juce::jmax (0.01, (double) p[fDecay]) * 3.0);
            const double fc = juce::jlimit (30.0, juce::jmin (18000.0, sr * 0.45),
                                            p[cutoff] * std::pow (2.0, fEnv + engine.live.cutoffOct + lfo * p[lfoCut]));
            const float g = (float) std::tan (juce::MathConstants<double>::pi * fc / sr);
            const float k = 2.0f - 1.9f * resonance;
            const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
            auto filter = [&] (float x, float& s1, float& s2)
            {
                const float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
                s1 = 2.0f * v1 - s1;
                s2 = 2.0f * v2 - s2;
                return v2;
            };

            for (int s = 0; s < n; ++s, ++i)
            {
                double phaseMod = 0.0;
                if (p[fm] > 0.0f)
                {
                    // La profundidad FM decae con el sonido, como en un piano electrico.
                    phaseMod = p[fm] / twoPi * (0.35 + 0.65 * std::exp (-time * 3.0)) * std::sin (twoPi * modPh);
                    modPh = std::fmod (modPh + step * p[fmRatio], 1.0);
                }
                float l = 0.0f, r = 0.0f;
                for (int u = 0; u < uni; ++u)
                {
                    const size_t x = (size_t) u;
                    const double dt = step * ratio[x], dt2 = juce::jmin (0.45, dt * ratio2);
                    double v = osc ((int) p[wave1], std::fmod (ph1[x] + phaseMod + 2.0, 1.0), dt) * (1.0 - p[mix]);
                    if (p[mix] > 0.0f) v += osc ((int) p[wave2], ph2[x], dt2) * p[mix];
                    ph1[x] = std::fmod (ph1[x] + dt, 1.0);
                    ph2[x] = std::fmod (ph2[x] + dt2, 1.0);
                    l += (float) v * panL[x];
                    r += (float) v * panR[x];
                }
                float centre = (float) std::sin (twoPi * subPh) * p[sub]
                             + (random.nextFloat() * 2.0f - 1.0f) * p[noise];
                subPh = std::fmod (subPh + step * 0.5, 1.0);
                l += centre;
                r += centre;
                if (p[drive] > 0.0f)
                {
                    const float d = 1.0f + 8.0f * p[drive];
                    l = std::tanh (l * d) / std::tanh (d) ;
                    r = std::tanh (r * d) / std::tanh (d);
                }
                const float a = env.getNextSample() * level;
                l = filter (l, ic1L, ic2L) * a;
                r = filter (r, ic1R, ic2R) * a;
                if (out.getNumChannels() > 1) { out.addSample (0, i, l); out.addSample (1, i, r); }
                else                          out.addSample (0, i, 0.5f * (l + r));
                time += 1.0 / sr;
                if (! env.isActive()) { clearCurrentNote(); i = end; break; }
            }
            lfoPh = std::fmod (lfoPh + p[lfoRate] * n / sr, 1.0);
        }
    }

    const SynthEngine& engine;
    Patch p;
    juce::ADSR env;
    juce::Random random;
    std::array<double, 7> ph1 {}, ph2 {};
    double subPh = 0, modPh = 0, lfoPh = 0, time = 0, bend = 0;
    float level = 0, ic1L = 0, ic2L = 0, ic1R = 0, ic2R = 0;
    int midiNote = 60;
};
}

SynthEngine::SynthEngine()
{
    patch = factoryPresets().front().patch;
    for (int i = 0; i < maxVoices; ++i) addVoice (new SynthVoice (*this));
    addSound (new AnySound());
}

int SynthEngine::activeVoices() const
{
    int n = 0;
    for (auto* v : voices) if (v->isVoiceActive()) ++n;
    return n;
}

juce::SynthesiserVoice* SynthEngine::findFreeVoice (juce::SynthesiserSound* sound, int channel,
                                                    int note, bool steal) const
{
    if (activeVoices() >= limit.load())
    {
        // Roba la voz ACTIVA mas antigua (nunca una libre: subiria la polifonia).
        juce::SynthesiserVoice* oldest = nullptr;
        for (auto* v : voices)
            if (v->isVoiceActive() && (oldest == nullptr || v->wasStartedBefore (*oldest)))
                oldest = v;
        return steal ? oldest : nullptr;
    }
    return juce::Synthesiser::findFreeVoice (sound, channel, note, steal);
}
}
