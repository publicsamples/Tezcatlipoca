#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include "BipolarTone.h"
#include <array>
#include <cmath>

// Three-tap chorus adapted from Quetzalcoatl's master effect.
class Chorus {
public:
    void prepare(double sr) { rate=sr; buffer.setSize(2,juce::jmax(8,(int)std::ceil(sr*0.080)+4)); buffer.clear(); write=valid=0; phases={0.0,2.0943951024,4.1887902048}; range.reset(sr,0.02); range.setCurrentAndTargetValue(0.007f); spread.reset(sr,0.02); spread.setCurrentAndTargetValue(0.5f); timing=quetz::tone::Timing(sr); toneState={}; }
    void clear() noexcept { valid=0; toneState={}; }
    void set(double periodSeconds,float amount,float stereoSpread=0.5f,float toneAmount=0.0f) noexcept { increment=juce::MathConstants<double>::twoPi/(rate*juce::jmax(0.005,periodSeconds)); range.setTargetValue(juce::jlimit(0.0f,1.0f,amount)*0.04f); spread.setTargetValue(juce::jlimit(0.0f,1.0f,stereoSpread)); tone=juce::jlimit(-1.0f,1.0f,toneAmount); toneAlpha=quetz::tone::alpha(tone,rate); }
    std::array<float,2> process(std::array<float,2> input) noexcept { const int size=buffer.getNumSamples(); const float width=range.getNextValue(), stereoSpread=spread.getNextValue(); constexpr float base[]{0.005f,0.013f,0.023f}; std::array<float,2> out{}; for(int c=0;c<2;++c) { float wet=0; for(int h=0;h<3;++h) { const double movement=0.5+0.5*std::sin(phases[(size_t)h]+(c==0?-0.375:0.375)*stereoSpread); double at=write-(base[h]+width*movement)*rate; while(at<0) at+=size; const int i=(int)at,next=(i+1)%size; const double delay=(base[h]+width*movement)*rate; if(delay<=(double)valid) wet+=juce::jmap((float)(at-i),buffer.getSample(c,i),buffer.getSample(c,next)); } out[(size_t)c]=quetz::tone::process(wet/3.0f,toneState[(size_t)c],tone,toneAlpha,timing); buffer.setSample(c,write,input[(size_t)c]); } if(++write>=size) write=0; if(valid<size) ++valid; for(auto& phase:phases) { phase+=increment; if(phase>=juce::MathConstants<double>::twoPi) phase-=juce::MathConstants<double>::twoPi; } return out; }
private:
    juce::AudioBuffer<float> buffer; juce::SmoothedValue<float> range,spread; quetz::tone::Timing timing; std::array<quetz::tone::State,2> toneState{}; float tone=0.0f,toneAlpha=0.0f; double rate=44100,increment=0; std::array<double,3> phases{}; int write=0,valid=0;
};
