#pragma once

#include <juce_core/juce_core.h>
#include <cmath>

namespace quetz::tone
{
inline constexpr double lowPassMinimumRatio = 0.01;
// Shared cutoff law. Each caller owns per-voice or per-channel filter state.
// Amount is normalised to -1..1.
inline float alpha (float amount, double sampleRate) noexcept
{
    const auto highpass = amount > 0.0f;
    const auto travel = highpass ? amount : 1.0f + amount;
    const auto cutoff = highpass ? 20.0 * std::pow (2.0, 9.0 * travel)
                                 : sampleRate * 0.45 * std::pow (lowPassMinimumRatio, 1.0 - travel);
    return static_cast<float> (std::exp (-juce::MathConstants<double>::twoPi
        * juce::jlimit (20.0, sampleRate * 0.45, cutoff) / sampleRate));
}

// Low and high paths retain independent histories. Their gains and cutoff
// coefficients move over approximately 2 ms; this avoids a discontinuity when
// a gesture or modulation switches sides at the neutral point.
struct State
{
    float low = 0.0f, highLow = 0.0f;
    float lowGain = 0.0f, highGain = 0.0f;
    float lowAlpha = 0.0f, highAlpha = 0.0f;
    bool initialised = false;
};
struct Timing
{
    float neutralHighAlpha = 0.0f;
    float slew = 1.0f;
    explicit Timing (double sampleRate = 44100.0) noexcept
        : neutralHighAlpha (static_cast<float> (std::exp (-juce::MathConstants<double>::twoPi * 20.0 / sampleRate))),
          slew (static_cast<float> (1.0 - std::exp (-1.0 / (0.002 * sampleRate)))) {}
};
inline float process (float input, State& state, float amount, float coefficient, const Timing& timing) noexcept
{
    constexpr float centreWidth = 0.02f;
    const auto targetLowGain = juce::jlimit (0.0f, 1.0f, -amount / centreWidth);
    const auto targetHighGain = juce::jlimit (0.0f, 1.0f, amount / centreWidth);
    const auto targetLowAlpha = amount < 0.0f ? coefficient : 0.0f;
    const auto targetHighAlpha = amount > 0.0f ? coefficient : timing.neutralHighAlpha;
    if (! state.initialised)
    {
        state.lowGain = targetLowGain; state.highGain = targetHighGain;
        state.lowAlpha = targetLowAlpha; state.highAlpha = targetHighAlpha;
        state.initialised = true;
    }
    else
    {
        state.lowGain += (targetLowGain - state.lowGain) * timing.slew;
        state.highGain += (targetHighGain - state.highGain) * timing.slew;
        state.lowAlpha += (targetLowAlpha - state.lowAlpha) * timing.slew;
        state.highAlpha += (targetHighAlpha - state.highAlpha) * timing.slew;
    }
    state.low += (1.0f - state.lowAlpha) * (input - state.low);
    state.highLow += (1.0f - state.highAlpha) * (input - state.highLow);
    const auto high = input - state.highLow;
    return input + state.lowGain * (state.low - input) + state.highGain * (high - input);
}
}
