#include "engine/modulation/Lfo.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace quetz::modulation
{
namespace
{
float triangle (float phase) noexcept { return 1.0f - 4.0f * std::abs (phase - 0.5f); }
float saw (float phase) noexcept { return phase * 2.0f - 1.0f; }
float sine (float phase) noexcept { return std::sin (2.0f * std::numbers::pi_v<float> * phase); }
}

void Lfo::prepare (double newSampleRate) noexcept { sampleRate = std::max (1.0, newSampleRate); }

void Lfo::reset (float initialPhase) noexcept
{
    phase = std::clamp (static_cast<double>(initialPhase), 0.0, 0.999999);
    heldValue = nextNoise();
    lastOutput = 0.0f;
    finished = false;
}

float Lfo::nextNoise() noexcept
{
    randomState ^= randomState << 13;
    randomState ^= randomState >> 17;
    randomState ^= randomState << 5;
    return static_cast<float> (static_cast<int32_t> (randomState)) / 2147483648.0f;
}

float Lfo::fold (float value, float amount) noexcept
{
    auto driven = value * (1.0f + 5.0f * std::clamp (amount, 0.0f, 1.0f));
    driven = std::fmod (driven + 1.0f, 4.0f);
    if (driven < 0.0f) driven += 4.0f;
    return driven <= 2.0f ? driven - 1.0f : 3.0f - driven;
}

float Lfo::baseWave (LfoShape shape, float p, float modifier) noexcept
{
    switch (shape)
    {
        case LfoShape::triangle: return fold (triangle (p), modifier);
        case LfoShape::sine: return fold (sine (p), modifier);
        case LfoShape::saw: return fold (saw (p), modifier);
        case LfoShape::square:
        {
            const auto width = 0.05f + 0.90f * std::clamp (modifier, 0.0f, 1.0f);
            return p < width ? 1.0f : -1.0f;
        }
        case LfoShape::sampleAndHold:
        case LfoShape::table:
        case LfoShape::step: return 0.0f;
    }
    return 0.0f;
}

float Lfo::process (const LfoParameters& parameters, bool evaluateOutput) noexcept
{
    // A completed one-shot must resume when Loop is enabled again.
    if (finished && ! parameters.oneShot)
    {
        phase = 0.0f;
        finished = false;
    }
    const auto increment = std::clamp (parameters.frequencyHz, 0.0f, 220.0f)
                         / sampleRate;
    const auto priorPhase = phase;
    if (! finished)
    {
        phase += increment;
        if (phase >= 1.0f)
        {
            if (parameters.oneShot)
            {
                phase = 1.0f;
                finished = true;
            }
            else
                phase -= std::floor (phase);
            if (parameters.shape == LfoShape::sampleAndHold)
                heldValue = nextNoise();
        }
    }

    if (! evaluateOutput) return lastOutput;
    const auto p = parameters.oneShot && finished ? 1.0f : static_cast<float>(priorPhase);
    switch (parameters.shape)
    {
        case LfoShape::sampleAndHold: lastOutput = heldValue; break;
        case LfoShape::table: lastOutput = parameters.table.valueAt (p) * 2.0f - 1.0f; break;
        case LfoShape::step:
        {
            const auto count = std::clamp (parameters.stepCount, 2, 16);
            const auto index = std::min (count - 1, static_cast<int> (p * static_cast<float> (count)));
            lastOutput = std::clamp (parameters.steps[static_cast<size_t> (index)], 0.0f, 1.0f) * 2.0f - 1.0f;
            break;
        }
        case LfoShape::triangle:
        case LfoShape::sine:
        case LfoShape::saw:
        case LfoShape::square: lastOutput = baseWave (parameters.shape, p, parameters.modifier); break;
        default: lastOutput = 0.0f; break;
    }
    return lastOutput;
}
}
