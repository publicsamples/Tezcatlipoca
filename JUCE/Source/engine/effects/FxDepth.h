#pragma once
#include <algorithm>
#include <cmath>

namespace tez::fx
{
// Depth scales each pack from its lowest available setting to the lane value.
inline int scaleSyncedDivision(int lane, float depth) noexcept
{
    return std::clamp(static_cast<int>(std::round(std::clamp(lane,0,20)*std::clamp(depth,0.0f,1.0f))),0,20);
}
inline float scaleBits(float lane, float depth) noexcept
{
    return 1.0f+(std::clamp(lane,1.0f,16.0f)-1.0f)*std::clamp(depth,0.0f,1.0f);
}
}
