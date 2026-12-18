#pragma once

#include "TempoDivisions.h"
#include <algorithm>
#include <cmath>

namespace quetz::modulation
{
// Record-length choice 0 is Visit; choices 1..24 refer to the shared division table.
// The table is not sorted by duration (dotted and triplet values are interleaved).
inline int longestFittingRecordChoice(double tempo, double maxSeconds) noexcept
{
    if (!std::isfinite(tempo) || !std::isfinite(maxSeconds) || tempo <= 0.0 || maxSeconds <= 0.0)
        return 0;
    const double maxBeats = maxSeconds * tempo / 60.0;
    float longest = 0.0f;
    int choice = 0;
    for (std::size_t i = 0; i < masterFxTempoDivisionBeats.size(); ++i)
    {
        const float beats = masterFxTempoDivisionBeats[i];
        if (beats <= maxBeats + 1.0e-9 && beats > longest)
        {
            longest = beats;
            choice = static_cast<int>(i) + 1;
        }
    }
    return choice;
}

inline int fittingRecordChoice(int requested, double tempo, double maxSeconds) noexcept
{
    if (requested <= 0)
        return 0;
    requested = std::min(requested, static_cast<int>(masterFxTempoDivisionBeats.size()));
    if (!std::isfinite(tempo) || !std::isfinite(maxSeconds) || tempo <= 0.0 || maxSeconds <= 0.0)
        return 0;
    const double maxBeats = maxSeconds * tempo / 60.0;
    if (masterFxTempoDivisionBeats[static_cast<std::size_t>(requested - 1)] <= maxBeats + 1.0e-9)
        return requested;
    return longestFittingRecordChoice(tempo, maxSeconds);
}
}
