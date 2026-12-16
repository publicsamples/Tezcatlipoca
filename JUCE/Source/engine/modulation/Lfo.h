#pragma once

#include "engine/modulation/CurveTable.h"

#include <array>
#include <cstdint>

namespace quetz::modulation
{
enum class LfoShape { triangle, sine, saw, square, sampleAndHold, table, step };

struct LfoParameters
{
    LfoShape shape = LfoShape::sine;
    float frequencyHz = 1.0f;
    float modifier = 0.0f;
    int stepCount = 8;
    bool oneShot = false;
    CurveTable table;
    std::array<float, 16> steps { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f,
                                  0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f };
};

class Lfo
{
public:
    void prepare (double newSampleRate) noexcept;
    void reset (float initialPhase = 0.0f) noexcept;
    float process (const LfoParameters&, bool evaluateOutput = true) noexcept;
    float getPhase() const noexcept { return phase >= 1.0 ? 1.0f : static_cast<float>(phase); }

private:
    static float baseWave (LfoShape, float phase, float modifier) noexcept;
    static float fold (float value, float amount) noexcept;
    float nextNoise() noexcept;

    double sampleRate = 44100.0;
    double phase = 0.0;
    float heldValue = 0.0f;
    float lastOutput = 0.0f;
    uint32_t randomState = 0x6d2b79f5u;
    bool finished = false;
};
}
