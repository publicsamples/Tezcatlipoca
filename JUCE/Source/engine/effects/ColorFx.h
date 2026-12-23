#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include "BipolarTone.h"

// Per-lane adaptations of the Quetzalcoatl master overdrive and bitcrusher.
class ColorFx {
public:
    void prepare(double sr) noexcept { rate=sr; timing=quetz::tone::Timing(sr); toneState={}; held={}; counter=0; drive.reset(sr,0.02); drive.setCurrentAndTargetValue(1.0f); }
    void clear() noexcept { toneState={}; held={}; counter=0; }
    void set(int type,float lane,float shared,float extra=-1.0f,float extra2=0.0f) noexcept {
        if(type==5) { drive.setTargetValue(1.0f+15.0f*juce::jlimit(0.0f,1.0f,lane)); tone=juce::jlimit(-1.0f,1.0f,shared); toneAlpha=quetz::tone::alpha(tone,rate); output=juce::jlimit(0.0f,2.0f,extra<0.0f?1.0f:extra); }
        else { drive.setTargetValue(1.0f+11.0f*juce::jlimit(0.0f,1.0f,extra)); tone=juce::jlimit(-1.0f,1.0f,extra2); toneAlpha=quetz::tone::alpha(tone,rate); bits=juce::jlimit(1,16,juce::roundToInt(lane)); downsample=juce::jlimit(1,64,juce::roundToInt(shared)); }
    }
    std::array<float,2> process(std::array<float,2> input,int type) noexcept {
        std::array<float,2> wet{};
        if(type==5) { const auto gain=drive.getNextValue(); for(int c=0;c<2;++c) wet[(size_t)c]=quetz::tone::process(std::tanh(input[(size_t)c]*gain),toneState[(size_t)c],tone,toneAlpha,timing)*output; }
        else { const auto gain=drive.getNextValue(); const float levels=(float)(1 << juce::jmin(bits,15)); if(counter--<=0) { for(int c=0;c<2;++c) held[(size_t)c]=std::tanh(input[(size_t)c]*gain); counter=downsample-1; } for(int c=0;c<2;++c) wet[(size_t)c]=quetz::tone::process(std::round(held[(size_t)c]*levels)/levels,toneState[(size_t)c],tone,toneAlpha,timing); }
        return wet;
    }
private:
    double rate=44100; quetz::tone::Timing timing{}; std::array<quetz::tone::State,2> toneState{}; std::array<float,2> held{}; juce::SmoothedValue<float> drive; float tone=0,toneAlpha=0,output=1; int bits=8,downsample=1,counter=0;
};
