#pragma once
#include <algorithm>
#include <array>
#include <cmath>

inline int selectedLane(float position) noexcept
{
    return std::min(7, static_cast<int>(std::clamp(position,0.0f,7.0f) * (8.0f/7.0f) + 0.000001f));
}

inline std::array<float, 8> playbackWeights(float position, int mode) noexcept
{
    std::array<float,8> result{};
    const float p=std::clamp(position*(8.0f/7.0f)-0.5f,0.0f,7.0f);
    for (int i=0;i<8;++i) {
        const float d=std::abs(p-static_cast<float>(i));
        const float x=std::clamp(1.0f-d,0.0f,1.0f);
        switch(mode) {
            case 0: result[(size_t)i]=std::sqrt(x); break;
            case 1: result[(size_t)i]=d<1.0f ? 0.5f*(1.0f+std::cos(3.14159265358979323846f*d)) : 0.0f; break;
            case 2: result[(size_t)i]=x; break;
            case 3: result[(size_t)i]=i==selectedLane(position) ? 1.0f : 0.0f; break;
            case 4: result[(size_t)i]=i<=selectedLane(position) ? 1.0f : 0.0f; break;
            default: result[(size_t)i]=x; break;
        }
    }
    return result;
}
