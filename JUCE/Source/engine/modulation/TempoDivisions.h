#pragma once

#include <array>
#include <cstddef>

namespace quetz::modulation
{
// Shared by sequencers, LFOs and Poly Mods. Values are quarter-note
// beats, in the same order as the musical choices displayed by the UI.
inline constexpr std::array<float, 19> tempoDivisionBeats {
    4.0f, 3.0f, 2.0f, 4.0f / 3.0f, 1.5f, 1.0f, 2.0f / 3.0f,
    0.75f, 0.5f, 1.0f / 3.0f, 0.375f, 0.25f, 1.0f / 6.0f,
    0.1875f, 0.125f, 1.0f / 12.0f, 0.09375f, 0.0625f, 1.0f / 24.0f
};
inline constexpr std::array<const char*, 19> tempoDivisionLabels {
    "1/1", "1/2D", "1/2", "1/2T", "1/4D", "1/4", "1/4T",
    "1/8D", "1/8", "1/8T", "1/16D", "1/16", "1/16T",
    "1/32D", "1/32", "1/32T", "1/64D", "1/64", "1/64T"
};
// Envelope faders increase in duration, while the LFO menu is rate-ordered.
// These indices retain exactly the same set of musical divisions.
inline constexpr std::array<std::size_t, 19> envelopeTempoDivisionIndices {
    18, 17, 15, 16, 14, 12, 13, 11, 9, 10, 8, 6, 7, 5, 3, 4, 2, 1, 0
};
inline constexpr auto masterFxTempoDivisionBeats = [] {
    std::array<float, 24> values { 128.0f, 64.0f, 32.0f, 16.0f, 8.0f };
    for (std::size_t index = 0; index < tempoDivisionBeats.size(); ++index)
        values[index + 5] = tempoDivisionBeats[index];
    return values;
}();
inline constexpr auto masterFxTempoDivisionLabels = [] {
    std::array<const char*, 24> values { "x32", "x16", "x8", "x4", "x2" };
    for (std::size_t index = 0; index < tempoDivisionLabels.size(); ++index)
        values[index + 5] = tempoDivisionLabels[index];
    return values;
}();
inline constexpr int masterFxTempoDivisionOffset = 5;
inline constexpr int defaultTempoDivisionIndex = 8; // 1/8
}
