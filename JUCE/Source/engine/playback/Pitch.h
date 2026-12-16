#pragma once
#include <algorithm>
#include <cmath>

// Scale degrees are relative to the untransposed recording, not MIDI C.
inline float quantisePitch(float semitones,int scale) noexcept
{
    semitones=std::clamp(semitones,-24.0f,24.0f);
    if(scale<=0) return semitones;
    constexpr unsigned masks[] { 0xfff, 0xab5, 0x5ad, 0x295, 0x4a9 };
    const unsigned mask=masks[std::clamp(scale-1,0,4)];
    int best=0; float distance=1000;
    for(int n=-24;n<=24;++n) { const int note=(n%12+12)%12; if((mask&(1u<<note))==0) continue; const float d=std::abs(semitones-(float)n); if(d<distance) { distance=d; best=n; } }
    return (float)best;
}
