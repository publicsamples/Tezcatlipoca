#pragma once

#include <array>
#include <cstddef>
#include <span>

namespace quetz::modulation
{
struct CurveNode
{
    float x = 0.0f;
    float y = 0.5f;
    float curve = 0.0f;
};

class CurveTable
{
public:
    static constexpr size_t maximumNodes = 32;

    CurveTable() noexcept;
    bool setNodes (std::span<const CurveNode>) noexcept;
    float valueAt (float phase, float randomiseAmount = 0.0f) const noexcept;
    std::span<const CurveNode> nodes() const noexcept { return { data.data(), nodeCount }; }

private:
    static float shapeProgress (float progress, float curve) noexcept;
    static float randomTarget (size_t index) noexcept;

    std::array<CurveNode, maximumNodes> data {};
    size_t nodeCount = 2;
};
}
