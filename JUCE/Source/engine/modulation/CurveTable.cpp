#include "engine/modulation/CurveTable.h"

#include <algorithm>
#include <cmath>

namespace quetz::modulation
{
namespace
{
float clamp01 (float value) noexcept { return std::clamp (value, 0.0f, 1.0f); }
}

CurveTable::CurveTable() noexcept
{
    // CurveTable is used only by LFO and Poly Mod tables. Their fresh state
    // is the simple, useful two-point unipolar ramp.
    data[0] = { 0.0f, 0.0f, 0.0f };
    data[1] = { 1.0f, 1.0f, 0.0f };
}

bool CurveTable::setNodes (std::span<const CurveNode> source) noexcept
{
    if (source.size() < 2 || source.size() > maximumNodes)
        return false;

    for (size_t index = 1; index < source.size(); ++index)
        if (! std::isfinite (source[index].x) || source[index].x <= source[index - 1].x)
            return false;

    nodeCount = source.size();
    for (size_t index = 0; index < nodeCount; ++index)
    {
        data[index] = source[index];
        data[index].x = clamp01 (data[index].x);
        data[index].y = clamp01 (data[index].y);
        data[index].curve = std::clamp (data[index].curve, -1.0f, 1.0f);
    }
    data.front().x = 0.0f;
    data[nodeCount - 1].x = 1.0f;
    return true;
}

float CurveTable::shapeProgress (float progress, float curve) noexcept
{
    const auto t = clamp01 (progress);
    const auto amount = std::clamp (curve, -1.0f, 1.0f);
    if (std::abs (amount) < 1.0e-5f)
        return t;
    const auto exponent = 1.0f + 5.0f * std::abs (amount);
    return amount > 0.0f ? 1.0f - std::pow (1.0f - t, exponent)
                         : std::pow (t, exponent);
}

float CurveTable::randomTarget (size_t index) noexcept
{
    auto value = static_cast<unsigned int> (index + 1) * 0x9e3779b9u + 0x85ebca6bu;
    value ^= value >> 16;
    value *= 0x7feb352du;
    value ^= value >> 15;
    return static_cast<float> (value & 0xffffu) / 65535.0f;
}

float CurveTable::valueAt (float phase, float randomiseAmount) const noexcept
{
    const auto p = clamp01 (phase);
    auto right = size_t { 1 };
    while (right + 1 < nodeCount && p > data[right].x)
        ++right;
    const auto left = right - 1;
    const auto width = std::max (1.0e-6f, data[right].x - data[left].x);
    const auto progress = shapeProgress ((p - data[left].x) / width, data[left].curve);
    const auto amount = clamp01 (randomiseAmount);
    const auto leftY = std::lerp (data[left].y, randomTarget (left), amount);
    const auto rightY = std::lerp (data[right].y, randomTarget (right), amount);
    return clamp01 (std::lerp (leftY, rightY, progress));
}
}
