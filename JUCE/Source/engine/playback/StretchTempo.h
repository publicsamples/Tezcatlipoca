#pragma once
#include "../modulation/TempoDivisions.h"
#include <algorithm>
#include <cmath>

// A division specifies the time for one pass through the selected loop region.
inline double stretchTempoBeats(int division, float depth) noexcept {
    division=std::clamp(division,0,23);
    depth=std::clamp(depth,0.0f,1.0f);
    constexpr int wholeNote=5;
    const int scaled=std::clamp(wholeNote+static_cast<int>(std::round((division-wholeNote)*depth)),0,23);
    return quetz::modulation::masterFxTempoDivisionBeats[static_cast<std::size_t>(scaled)];
}
inline double stretchTempoSpeed(int loopSamples, double sampleRate, double bpm, int division, float depth) noexcept {
    return static_cast<double>(loopSamples)*bpm/(sampleRate*60.0*stretchTempoBeats(division,depth));
}
