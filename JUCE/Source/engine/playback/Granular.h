#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <cstdint>

// Grain scheduling and windowing adapted from Quetzalcoatl's MasterFxChain.
// The reader addresses a completed lane buffer rather than a delay line.
class GranularLane
{
public:
    void setSeed(std::uint32_t seed) noexcept { randomState=seed ? seed : 1u; }
    void reset() noexcept { grains = {}; remaining = 0.0; previousInterval = 0.0; nextVoice = 0; previousPan = previousDetune = -1.0f; }

    template <typename Reader>
    std::array<float,2> process(int loopLength, int grainLength, float position,
                                float pitchRatio, bool reverse, float density, int maxGrains,
                                int window, Reader&& read, bool render=true, float panSpread=0.0f, float detuneSpread=0.0f, int smoothingSamples=64) noexcept
    {
        if(loopLength < 1) { reset(); return {}; }
        grainLength=std::max(2,grainLength);
        maxGrains=std::clamp(maxGrains,1,(int)grains.size());
        density=std::clamp(density,0.0f,1.0f);
        const double overlap=1.0+(double)density*(double)(maxGrains-1);
        const double interval=std::max(1.0,(double)grainLength/overlap);
        if(previousInterval>0.0 && interval!=previousInterval) remaining*=interval/previousInterval;
        previousInterval=interval;
        panSpread=std::clamp(panSpread,0.0f,1.0f); detuneSpread=std::clamp(detuneSpread,0.0f,1.0f);
        const int smoothing=std::max(1,smoothingSamples);
        auto setTargets=[&](Grain& grain, bool immediate) {
            grain.targetPan=grain.randomPan*panSpread;
            grain.targetIncrement=grain.baseIncrement*std::exp2(grain.randomDetune*0.5*detuneSpread/12.0);
            if(immediate) { grain.pan=grain.targetPan; grain.panNorm=1.0/std::sqrt(1.0+grain.pan*grain.pan); grain.increment=grain.targetIncrement; grain.smoothing=0; }
            else { grain.panStep=(grain.targetPan-grain.pan)/smoothing; grain.incrementStep=(grain.targetIncrement-grain.increment)/smoothing; grain.smoothing=smoothing; }
        };
        if(panSpread!=previousPan || detuneSpread!=previousDetune) { for(auto& grain:grains) if(grain.active) setTargets(grain,false); previousPan=panSpread; previousDetune=detuneSpread; }
        if(remaining<=0.0) {
            nextVoice%=static_cast<size_t>(maxGrains);
            auto& g=grains[nextVoice];
            auto nextRandom=[&] { randomState=randomState*1664525u+1013904223u; return (double)((randomState>>8)&0x00ffffffu)/8388608.0-1.0; };
            g.randomDetune=nextRandom(); g.randomPan=nextRandom();
            g.baseIncrement=(reverse?-1.0:1.0)*(double)pitchRatio;
            setTargets(g,true);
            // Centre grain travel around the chosen point. Spread launches
            // symmetrically and wrap them across the seam rather than
            // clamping many grains onto either boundary.
            const double randomSigned=nextRandom();
            const double travel=(double)grainLength*std::abs(g.increment);
            const double spread=(double)density*std::min((double)loopLength*0.35,travel*0.75);
            const double centre=std::clamp((double)position,0.0,1.0)*(double)loopLength;
            g.position=std::fmod(centre-g.increment*(double)(grainLength-1)*0.5+randomSigned*spread,(double)loopLength);
            if(g.position<0.0) g.position+=loopLength;
            g.length=grainLength; g.age=0; g.active=true;
            const double step=2.0*std::numbers::pi/(double)(grainLength-1);
            g.cosPhase=1.0; g.sinPhase=0.0; g.cosStep=std::cos(step); g.sinStep=std::sin(step);
            nextVoice=(nextVoice+1)%(size_t)maxGrains;
            remaining+=interval;
        }
        remaining-=1.0;
        std::array<float,2> output{}; float totalWindow=0.0f, windowPower=0.0f;
        for(auto& g:grains) if(g.active) {
            // Use a zero-valued first and last sample for click-free grains.
            if(render) {
                const float phase=(float)g.age/(float)(g.length-1);
                const float cosine=(float)g.cosPhase;
                float envelope=0.5f-0.5f*cosine; // Hann
                if(window==1) envelope=1.0f-std::abs(2.0f*phase-1.0f); // Triangle
                else if(window==2) envelope=std::sqrt(std::max(0.0f,envelope)); // Sine
                else if(window==3) envelope=std::max(0.0f,0.42f-0.5f*cosine+0.08f*(2.0f*cosine*cosine-1.0f)); // Blackman
                else if(window==4) envelope=std::clamp(std::min(phase,1.0f-phase)*10.0f,0.0f,1.0f); // Gate with 10% edge fades
                const float left=read(0,g.position), right=read(1,g.position);
                const float pan=(float)g.pan;
                const float norm=(float)g.panNorm;
                const float outLeft=pan>=0 ? left*(1.0f-pan)*norm : (left-right*pan)*norm;
                const float outRight=pan>=0 ? (right+left*pan)*norm : right*(1.0f+pan)*norm;
                output[0]+=outLeft*envelope; output[1]+=outRight*envelope;
                totalWindow+=envelope; windowPower+=envelope*envelope;
            }
            if(g.smoothing>0) { g.pan+=g.panStep; g.panNorm=1.0/std::sqrt(1.0+g.pan*g.pan); g.increment+=g.incrementStep; if(--g.smoothing==0) { g.pan=g.targetPan; g.increment=g.targetIncrement; } }
            const double nextCos=g.cosPhase*g.cosStep-g.sinPhase*g.sinStep;
            g.sinPhase=g.sinPhase*g.cosStep+g.cosPhase*g.sinStep; g.cosPhase=nextCos;
            g.position+=g.increment;
            while(g.position>=loopLength) g.position-=loopLength;
            while(g.position<0.0) g.position+=loopLength;
            if(++g.age>=g.length) g.active=false;
        }
        // Power compensation helps independent grains remain audible. Cap it
        // at twice the old weighted average so coherent grains cannot grow
        // without bound as the grain count rises.
        const float gain=std::min(1.0f/std::max(1.0f,std::sqrt(windowPower)),2.0f/std::max(1.0f,totalWindow));
        output[0]*=gain; output[1]*=gain; return output;
    }
private:
    struct Grain { double position=0, increment=1, baseIncrement=1, targetIncrement=1, incrementStep=0, pan=0, panNorm=1, targetPan=0, panStep=0, randomPan=0, randomDetune=0, cosPhase=1, sinPhase=0, cosStep=1, sinStep=0; int age=0, length=0, smoothing=0; bool active=false; };
    std::array<Grain,32> grains {};
    double remaining=0, previousInterval=0; size_t nextVoice=0; float previousPan=-1, previousDetune=-1; std::uint32_t randomState=0x9e3779b9u;
};
