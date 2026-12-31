#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

// Cola sin bloqueos: el hilo de audio escribe, la interfaz lee.
namespace flux
{
class ScopeFifo
{
public:
    void push (const float* data, int n)
    {
        const auto w = fifo.write (juce::jmin (n, fifo.getFreeSpace()));
        for (int i = 0; i < w.blockSize1; ++i) buf[(size_t) (w.startIndex1 + i)] = data[i];
        for (int i = 0; i < w.blockSize2; ++i) buf[(size_t) (w.startIndex2 + i)] = data[w.blockSize1 + i];
    }
    int pull (float* dest, int maxN)
    {
        const auto r = fifo.read (juce::jmin (maxN, fifo.getNumReady()));
        for (int i = 0; i < r.blockSize1; ++i) dest[i] = buf[(size_t) (r.startIndex1 + i)];
        for (int i = 0; i < r.blockSize2; ++i) dest[r.blockSize1 + i] = buf[(size_t) (r.startIndex2 + i)];
        return r.blockSize1 + r.blockSize2;
    }
private:
    static constexpr int size = 8192;
    juce::AbstractFifo fifo { size };
    std::array<float, size> buf {};
};
}
