#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>
#include "ClubShaper.h"

namespace club
{
struct Settings
{
    float inflammation = 50.0f;   // %
    int   mode         = 0;       // 0 = A, 1 = B
    float inputDb = 0.0f, outputDb = 0.0f, ceilingDb = 0.0f;
    float curve = 0.0f;           // -50..50
    float mix   = 100.0f;         // %
    bool  bandSplit = false, bypass = false;
    int   oversampling = 0;       // 0 = 1x, 1 = 2x, 2 = 4x
};

/** Picos acumulados que la GUI recoge y pone a cero. */
struct MeterBus
{
    std::atomic<float> in[2] { 0.0f, 0.0f }, out[2] { 0.0f, 0.0f };
    std::atomic<bool>  clip { false }, osClip { false };

    static void raise (std::atomic<float>& a, float v) noexcept
    {
        auto cur = a.load (std::memory_order_relaxed);
        while (v > cur && ! a.compare_exchange_weak (cur, v, std::memory_order_relaxed)) {}
    }
};

/*  Flujo:  in -> [x1/x2/x4] -> Input -> 0 dBFS -> 3 bandas opc. -> curva A/B x Level
            -> Mix (con la señal original) -> Output -> Ceiling -> [decimación] -> Bypass  */
class InflatorEngine
{
public:
    void prepare (double sampleRate, int maxBlock, int numChannels, const Settings&);
    void reset();
    void process (juce::AudioBuffer<float>&, const Settings&) noexcept;

    int  getLatencySamples() const noexcept            { return latency.load (std::memory_order_relaxed); }
    static constexpr int numRates = 3;

    MeterBus meters;

private:
    using Smooth = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

    void setTargets (const Settings&, bool snap) noexcept;
    void selectRate (int) noexcept;
    void processChunk (float* const*, int numSamples) noexcept;
    void processCore (float* const*, int numSamples) noexcept;

    double sr = 44100.0;
    int    maxChunk = 0, channels = 0;
    int    rate = 0, wantedRate = 0, muteLeft = 0;
    bool   wantBypass = false;
    float  lastCurve = 1.0e9f;
    std::atomic<int> latency { 0 };

    std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, numRates> os;   // [0] sin usar
    std::array<ChannelCore, 2> core;
    ShapeA shapeA;
    ShapeB shapeB;

    // suavizado a la frecuencia sobremuestreada
    Smooth level, inGain, outGain, ceiling, curve, mix, modeB, split;
    // suavizado a la frecuencia del host
    Smooth bypass, gate, ceilingHost, inGainHost;

    juce::AudioBuffer<float> dry;                        // línea de retardo circular
    int dryWrite = 0, dryMask = 0;
    float safety = 1.0f, safetyRelease = 0.0f;           // ganancia que contiene el rebase del filtro de bajada
};
} // namespace club
