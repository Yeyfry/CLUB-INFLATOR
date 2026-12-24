#include "InflatorEngine.h"

namespace club
{
namespace { constexpr double rampSec = 0.025, gateSec = 0.006; }

void InflatorEngine::prepare (double sampleRate, int maxBlock, int numChannels, const Settings& s)
{
    sr       = sampleRate;
    maxChunk = juce::jlimit (16, 4096, maxBlock);
    channels = juce::jlimit (1, 2, numChannels);

    for (int i = 1; i < numRates; ++i)
    {
        os[(size_t) i] = std::make_unique<juce::dsp::Oversampling<float>> (
            (size_t) channels, (size_t) i,
            juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
        os[(size_t) i]->initProcessing ((size_t) maxChunk);
    }

    int maxLatency = 0;
    for (int i = 1; i < numRates; ++i)
        maxLatency = juce::jmax (maxLatency, juce::roundToInt (os[(size_t) i]->getLatencyInSamples()));

    const int size = juce::nextPowerOfTwo (maxLatency + maxChunk + 1);
    dry.setSize (channels, size);
    dryMask = size - 1;

    safetyRelease = (float) (1.0 - std::exp (-1.0 / (0.030 * sr)));
    bypass.reset (sr, 0.015);
    gate.reset (sr, gateSec);
    ceilingHost.reset (sr, rampSec);
    inGainHost.reset (sr, rampSec);

    wantedRate = juce::jlimit (0, numRates - 1, s.oversampling);
    selectRate (wantedRate);
    setTargets (s, true);
    gate.setCurrentAndTargetValue (1.0f);
    muteLeft = 0;
    reset();
}

void InflatorEngine::reset()
{
    dry.clear();
    safety = 1.0f;
    dryWrite = 0;
    for (auto& c : core) c.reset();
    for (auto& o : os) if (o != nullptr) o->reset();
}

void InflatorEngine::selectRate (int newRate) noexcept
{
    rate = newRate;
    const double osr = sr * (double) (1 << rate);

    for (auto* v : { &level, &inGain, &outGain, &ceiling, &curve, &mix, &modeB, &split })
    {
        const auto target = v->getTargetValue();
        v->reset (osr, rampSec);
        v->setCurrentAndTargetValue (target);
    }
    lastCurve = 1.0e9f;
    for (auto& c : core) c.prepare (osr);

    int lat = 0;
    if (rate > 0)
    {
        os[(size_t) rate]->reset();
        lat = juce::roundToInt (os[(size_t) rate]->getLatencyInSamples());
    }
    latency.store (lat, std::memory_order_relaxed);
}

void InflatorEngine::setTargets (const Settings& s, bool snap) noexcept
{
    auto put = [snap] (Smooth& v, float t) { if (snap) v.setCurrentAndTargetValue (t); else v.setTargetValue (t); };
    const float gi = juce::Decibels::decibelsToGain (s.inputDb), ce = juce::Decibels::decibelsToGain (s.ceilingDb);

    put (level,   s.inflammation * 0.01f);
    put (inGain,  gi);
    put (outGain, juce::Decibels::decibelsToGain (s.outputDb));
    put (ceiling, ce);
    put (curve,   s.curve);
    put (mix,     s.mix * 0.01f);
    put (modeB,   s.mode == 1 ? 1.0f : 0.0f);
    put (split,   s.bandSplit ? 1.0f : 0.0f);
    put (bypass,  s.bypass ? 1.0f : 0.0f);
    put (ceilingHost, ce);
    put (inGainHost,  gi);
}

void InflatorEngine::process (juce::AudioBuffer<float>& buffer, const Settings& s) noexcept
{
    if (maxChunk == 0) return;
    wantedRate = juce::jlimit (0, numRates - 1, s.oversampling);
    setTargets (s, false);

    const int total = buffer.getNumSamples();
    for (int pos = 0; pos < total;)
    {
        const int n = juce::jmin (maxChunk, total - pos);
        float* ptr[2] = { buffer.getWritePointer (0) + pos,
                          channels > 1 ? buffer.getWritePointer (1) + pos : nullptr };
        processChunk (ptr, n);
        pos += n;
    }
}

void InflatorEngine::processCore (float* const* io, int num) noexcept
{
    bool ceilingHit = false, inputHit = false;

    for (int i = 0; i < num; ++i)
    {
        const float lv = level.getNextValue(), gi = inGain.getNextValue(), go = outGain.getNextValue(),
                    ce = ceiling.getNextValue(), cu = curve.getNextValue(), mx = mix.getNextValue(),
                    mb = modeB.getNextValue(), sp = split.getNextValue();

        if (! juce::exactlyEqual (cu, lastCurve))
        {
            lastCurve = cu;
            shapeA.setCurve (cu);
            shapeB.setCurve (cu);
        }

        for (int c = 0; c < channels; ++c)
        {
            const float x = io[c][i];
            float d = x * gi;
            if (std::abs (d) > 1.0f) { inputHit = true; d = d > 0.0f ? 1.0f : -1.0f; }

            const float wet = d + lv * core[(size_t) c].inflate (d, shapeA, shapeB, mb, sp);
            float y = (x + (wet - x) * mx) * go;

            if (std::abs (y) > ce)
            {
                if (std::abs (y) > ce * 1.0005f) ceilingHit = true;
                y = y > 0.0f ? ce : -ce;
            }
            io[c][i] = y;
        }
    }

    if (ceilingHit) meters.clip.store (true, std::memory_order_relaxed);
    if (inputHit)   meters.osClip.store (true, std::memory_order_relaxed);
}

void InflatorEngine::processChunk (float* const* io, int n) noexcept
{
    // El cambio de oversampling se hace con un fundido corto: baja, conmuta y sube.
    if (wantedRate != rate)
    {
        if (gate.getCurrentValue() <= 0.0f) { selectRate (wantedRate); muteLeft = getLatencySamples(); }
        else                                gate.setTargetValue (0.0f);
    }
    else if (muteLeft <= 0 && gate.getTargetValue() < 1.0f)
        gate.setTargetValue (1.0f);

    const int lat = getLatencySamples(), start = dryWrite;
    float pk[2] { 0.0f, 0.0f };

    for (int i = 0; i < n; ++i)
    {
        const float gi = inGainHost.getNextValue();
        for (int c = 0; c < channels; ++c)
        {
            float x = io[c][i];
            if (! std::isfinite (x)) x = io[c][i] = 0.0f;
            dry.setSample (c, (start + i) & dryMask, x);
            pk[c] = juce::jmax (pk[c], std::abs (x * gi));
        }
    }
    dryWrite = (start + n) & dryMask;

    if (rate == 0)
        processCore (io, n);
    else
    {
        juce::dsp::AudioBlock<float> block (io, (size_t) channels, (size_t) n);
        auto& o = *os[(size_t) rate];
        auto up = o.processSamplesUp (block);
        float* ptr[2] = { up.getChannelPointer (0), channels > 1 ? up.getChannelPointer (1) : nullptr };
        processCore (ptr, (int) up.getNumSamples());
        o.processSamplesDown (block);
    }

    float po[2] { 0.0f, 0.0f };
    for (int i = 0; i < n; ++i)
    {
        const float by = bypass.getNextValue(), ce = ceilingHost.getNextValue();
        float ga = 0.0f;
        if (muteLeft > 0) --muteLeft; else ga = gate.getNextValue();

        // El FIR de bajada puede rebasar el techo entre muestras. En vez de recortar aquí (crearía
        // aliasing), se baja la ganancia al instante y se recupera en ~30 ms, igual en ambos canales.
        if (rate > 0)
        {
            float peak = std::abs (io[0][i]);
            if (channels > 1) peak = juce::jmax (peak, std::abs (io[1][i]));
            safety += (1.0f - safety) * safetyRelease;
            if (peak * safety > ce) safety = ce / peak;
        }
        else safety = 1.0f;

        for (int c = 0; c < channels; ++c)
        {
            const float d = dry.getSample (c, (start + i - lat) & dryMask);
            float y = io[c][i] * safety;
            if      (by >= 1.0f) y = d;                                         // bypass exacto, bit a bit
            else if (by >  0.0f) y += (d - y) * by;
            y *= ga;
            io[c][i] = y;
            po[c] = juce::jmax (po[c], std::abs (y));
        }
    }

    for (int c = 0; c < 2; ++c)
    {
        const int s = juce::jmin (c, channels - 1);
        MeterBus::raise (meters.in[c],  pk[s]);
        MeterBus::raise (meters.out[c], po[s]);
    }
}
} // namespace club
