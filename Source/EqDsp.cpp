#include "EqDsp.h"

namespace
{
    constexpr double butterworthQ = 0.70710678118654752;

    std::pair<double, double> crossovers (float lowHz, float highHz)
    {
        const double a = juce::jlimit (30.0f, 1000.0f, lowHz), b = juce::jlimit (1000.0f, 15000.0f, highHz);
        return { a, b };
    }
}

void EqDsp::Bank::configure (double lo, double hi, double sr)
{
    for (auto* f : { &lowA, &lowB })   f->set (Svf::Mode::lowpass,  lo, butterworthQ, 0.0, sr);
    for (auto* f : { &upA, &upB })     f->set (Svf::Mode::highpass, lo, butterworthQ, 0.0, sr);
    allpass.set (Svf::Mode::allpass, hi, butterworthQ, 0.0, sr);
    for (auto* f : { &midA, &midB })   f->set (Svf::Mode::lowpass,  hi, butterworthQ, 0.0, sr);
    for (auto* f : { &highA, &highB }) f->set (Svf::Mode::highpass, hi, butterworthQ, 0.0, sr);
}

void EqDsp::Bank::reset()
{
    for (auto* f : { &lowA, &lowB, &upA, &upB, &allpass, &midA, &midB, &highA, &highB })
        f->reset();
}

void EqDsp::prepare (double sr, int, int)
{
    sampleRate = sr;
    for (auto* s : { &lowGain, &midGain, &highGain })
        s->reset (sr, 0.02);
    lowHz.reset (sr, 0.03);
    highHz.reset (sr, 0.03);
    reset();
}

void EqDsp::reset()
{
    for (auto* s : { &lowGain, &midGain, &highGain, &lowHz, &highHz })
        s->setCurrentAndTargetValue (s->getTargetValue());
    for (auto& b : banks)
    {
        b.reset();
        b.configure (lowHz.getCurrentValue(), highHz.getCurrentValue(), sampleRate);
    }
}

void EqDsp::process (juce::AudioBuffer<float>& buffer, const Settings& s)
{
    const auto [lo, hi] = crossovers (s.lowFreq, s.highFreq);
    lowHz.setTargetValue ((float) lo);
    highHz.setTargetValue ((float) hi);
    lowGain.setTargetValue (juce::Decibels::decibelsToGain (juce::jlimit (-15.0f, 15.0f, s.lowDb)));
    midGain.setTargetValue (juce::Decibels::decibelsToGain (juce::jlimit (-15.0f, 15.0f, s.midDb)));
    highGain.setTargetValue (juce::Decibels::decibelsToGain (juce::jlimit (-15.0f, 15.0f, s.highDb)));

    const int n = buffer.getNumSamples();
    const int numChannels = juce::jmin (2, buffer.getNumChannels());

    for (int i = 0; i < n; ++i)
    {
        if (lowHz.isSmoothing() || highHz.isSmoothing())
        {
            const double a = lowHz.getNextValue(), b = highHz.getNextValue();
            for (int ch = 0; ch < numChannels; ++ch)
                banks[ch].configure (a, b, sampleRate);
        }

        const float gl = lowGain.getNextValue(), gm = midGain.getNextValue(), gh = highGain.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& f = banks[ch];
            auto* x = buffer.getWritePointer (ch);
            const float in = x[i];
            const float low = f.allpass.process (f.lowB.process (f.lowA.process (in)));
            const float rest = f.upB.process (f.upA.process (in));
            const float mid = f.midB.process (f.midA.process (rest));
            const float high = f.highB.process (f.highA.process (rest));
            x[i] = gl * low + gm * mid + gh * high;
        }
    }
}

double EqDsp::responseDb (const Settings& s, double hz, double sr)
{
    const auto [lo, hi] = crossovers (s.lowFreq, s.highFreq);
    Bank b;
    b.configure (lo, hi, sr);
    const auto r = [&] (const Svf& f) { return f.response (hz, sr); };
    const auto gain = [] (float db) { return (double) juce::Decibels::decibelsToGain (juce::jlimit (-15.0f, 15.0f, db)); };

    const auto low = r (b.lowA) * r (b.lowB) * r (b.allpass);
    const auto rest = r (b.upA) * r (b.upB);
    const auto mid = rest * r (b.midA) * r (b.midB);
    const auto high = rest * r (b.highA) * r (b.highB);
    const auto h = gain (s.lowDb) * low + gain (s.midDb) * mid + gain (s.highDb) * high;
    return 20.0 * std::log10 (std::max (1.0e-9, std::abs (h)));
}
