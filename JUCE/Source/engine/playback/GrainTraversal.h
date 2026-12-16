#pragma once
#include <cmath>

// The grain centre traverses the source independently of grain pitch.
class GrainTraversal {
    double phase=0.0;
    bool align=true;
public:
    void reset() noexcept { phase=0.0; align=true; }
    void resync() noexcept { align=true; }
    double next(int length, double speed, bool reverse, float offset, double transportPhase=-1.0, bool frozen=false) noexcept {
        if (align && !frozen) { if (transportPhase>=0.0) phase=reverse ? -transportPhase : transportPhase; align=false; }
        double result=phase+offset-0.5;
        result-=std::floor(result);
        if (!frozen) { phase+=(reverse?-speed:speed)/length; phase-=std::floor(phase); }
        return result;
    }
    bool needsSync() const noexcept { return align; }
};
