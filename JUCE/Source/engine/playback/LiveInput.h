#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <vector>
#include <cstdint>
#include "Granular.h"

// Independent, bounded real-time history for each live input lane.
class LiveInputLane {
public:
    void prepare(double sampleRate, unsigned seed) { rate=sampleRate; history.setSize(2,juce::jmax(8,(int)std::ceil(rate*4.0))); history.clear(); stamps.assign((size_t)history.getNumSamples(),0); epoch=1; write=0; phase=0; previous={}; grains.setSeed(seed); grains.reset(); }
    void reset() noexcept { if(++epoch==0) { std::fill(stamps.begin(),stamps.end(),0); epoch=1; } write=0; phase=0; previous={}; grains.reset(); }
    std::array<float,2> process(std::array<float,2> input, int engine, float pitch, int grainSize, float position, float density, int maxGrains, int window, float pan, float detune, float feedback, double pitchWindow) noexcept {
        const int length=history.getNumSamples(); for(int c=0;c<2;++c) history.setSample(c,write,input[(size_t)c]+(engine==0?0.0f:feedback*0.95f*std::tanh(previous[(size_t)c]))); stamps[(size_t)write]=epoch;
        auto read=[&](int channel,double where) noexcept { where=std::fmod(where,(double)length); if(where<0) where+=length; const int i=(int)where, next=(i+1)%length; const float f=(float)(where-i); const float a=stamps[(size_t)i]==epoch?history.getSample(channel,i):0.0f, b=stamps[(size_t)next]==epoch?history.getSample(channel,next):0.0f; return a*(1-f)+b*f; };
        std::array<float,2> result=input;
        if(engine==1) {
            const int size=juce::jlimit(2,juce::jmax(2,(int)(rate*0.5)),grainSize);
            // Keep grains behind the write head, including at extreme pitch.
            const double lookback=juce::jmin((double)length-2.0,rate*0.01+(double)size*juce::jmax(1.0f,pitch)*1.25+position*rate*0.05);
            double centre=std::fmod((double)write-lookback+(double)length,(double)length);
            result=grains.process(length,size,(float)(centre/length),pitch,false,density,maxGrains,window,read,true,pan,detune,juce::jmax(1,(int)(rate*0.01)));
        } else if(engine==2) {
            const double windowSamples=juce::jlimit(16.0,(double)length-3.0,pitchWindow); phase+=(1.0-(double)pitch)/windowSamples; phase-=std::floor(phase);
            const double other=std::fmod(phase+0.5,1.0); const float w=(float)(0.5-0.5*std::cos(phase*juce::MathConstants<double>::twoPi));
            for(int c=0;c<2;++c) result[(size_t)c]=w*read(c,write-2-phase*windowSamples)+(1-w)*read(c,write-2-other*windowSamples);
        }
        previous=result; if(++write>=length) write=0; return result;
    }
private:
    juce::AudioBuffer<float> history; std::vector<std::uint32_t> stamps; std::uint32_t epoch=1; GranularLane grains; std::array<float,2> previous{}; double rate=44100,phase=0; int write=0;
};
