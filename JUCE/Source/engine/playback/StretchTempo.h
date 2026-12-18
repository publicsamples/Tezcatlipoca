#pragma once
#include "../modulation/TempoDivisions.h"
#include <algorithm>
#include <cmath>

// Choices run from slowest (128 whole notes) to fastest (a quarter note).
inline constexpr std::array<double,13> stretchDivisionBeats {512,256,128,64,32,16,8,4,3,2,1.5,4.0/3.0,1};
inline constexpr std::array<const char*,13> stretchDivisionLabels {"x128","x64","x32","x16","x8","x4","x2","1/1","1/2D","1/2","1/4D","1/2T","1/4"};
// Normal/Tape tempo-synced pitch has a wider, faster range than Stretch.
// Keep the first 13 indices unchanged for existing saved values.
inline constexpr auto tapeDivisionBeats = [] {
    std::array<double,26> result {};
    for(std::size_t i=0;i<stretchDivisionBeats.size();++i) result[i]=stretchDivisionBeats[i];
    for(std::size_t i=0;i<13;++i) result[i+13]=quetz::modulation::tempoDivisionBeats[i+6];
    return result;
}();
inline constexpr auto tapeDivisionLabels = [] {
    std::array<const char*,26> result {};
    for(std::size_t i=0;i<stretchDivisionLabels.size();++i) result[i]=stretchDivisionLabels[i];
    for(std::size_t i=0;i<13;++i) result[i+13]=quetz::modulation::tempoDivisionLabels[i+6];
    return result;
}();
inline double tapeTempoBeats(int division,float depth,int minimum=0) noexcept {
    division=std::clamp(division,0,25); depth=std::clamp(depth,0.0f,1.0f); minimum=std::clamp(minimum,0,25);
    return tapeDivisionBeats[(std::size_t)std::max(minimum,std::clamp((int)std::round(division*depth),0,25))];
}
inline double stretchTempoBeats(int division, float depth) noexcept {
    division=std::clamp(division,0,12);
    depth=std::clamp(depth,0.0f,1.0f);
    const int scaled=std::clamp(static_cast<int>(std::round(division*depth)),0,12);
    return stretchDivisionBeats[static_cast<std::size_t>(scaled)];
}
inline double stretchTempoSpeed(int loopSamples, double sampleRate, double bpm, int division, float depth) noexcept {
    return static_cast<double>(loopSamples)*bpm/(sampleRate*60.0*stretchTempoBeats(division,depth));
}
inline int migrateStretchDivision(int oldIndex) noexcept {
    const double oldBeats=quetz::modulation::masterFxTempoDivisionBeats[(std::size_t)std::clamp(oldIndex,0,23)];
    int best=0; double distance=1e9;
    for(int i=0;i<13;++i) { const double d=std::abs(std::log2(stretchDivisionBeats[(std::size_t)i]/oldBeats)); if(d<distance) { distance=d; best=i; } }
    return best;
}
