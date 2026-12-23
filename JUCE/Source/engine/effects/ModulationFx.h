#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>

// Per-lane flanger and four-stage phaser adapted from Quetzalcoatl's master FX.
class ModulationFx {
public:
    void prepare(double sr) { rate=sr; buffer.setSize(2,juce::jmax(8,(int)std::ceil(sr*0.02)+4)); buffer.clear(); write=valid=0; phase=0; stages={}; previous={}; depth.reset(sr,0.02); depth.setCurrentAndTargetValue(0.5f); spread.reset(sr,0.02); spread.setCurrentAndTargetValue(0.5f); }
    void clear() noexcept { valid=0; stages={}; previous={}; }
    void set(double period,float amount,float fb,float stereoSpread=0.5f) noexcept { increment=juce::MathConstants<double>::twoPi/(rate*juce::jmax(0.005,period)); depth.setTargetValue(juce::jlimit(0.0f,1.0f,amount)); feedback=juce::jlimit(-0.85f,0.85f,fb); spread.setTargetValue(juce::jlimit(0.0f,1.0f,stereoSpread)); }
    std::array<float,2> process(std::array<float,2> input,int type) noexcept {
        const float amount=depth.getNextValue(), stereoPhase=spread.getNextValue()*juce::MathConstants<float>::pi; std::array<float,2> output{};
        for(int c=0;c<2;++c) { const double p=phase+(c==0?0.0:stereoPhase); const float movement=(float)std::sin(p);
            if(type==9) { const int count=buffer.getNumSamples(); const double samples=(0.00035+(0.0001+amount*0.0079)*(0.5+0.5*movement))*rate; double pos=write-samples; while(pos<0) pos+=count; const int i=(int)pos,next=(i+1)%count; const float delayed=samples<=(double)valid?juce::jmap((float)(pos-i),buffer.getSample(c,i),buffer.getSample(c,next)):0.0f; buffer.setSample(c,write,input[(size_t)c]+delayed*feedback); output[(size_t)c]=input[(size_t)c]+delayed; }
            else { const float upper=juce::jmax(1.0f,(float)(rate*0.42)); const float hz=juce::jlimit(juce::jmin(35.0f,upper),upper,700.0f*std::pow(2.0f,movement*(0.25f+amount*6.0f))); const float tangent=std::tan(juce::MathConstants<float>::pi*hz/(float)rate), coefficient=(1.0f-tangent)/(1.0f+tangent); float signal=input[(size_t)c]+previous[(size_t)c]*feedback; for(auto& state:stages[(size_t)c]) { const float next=-coefficient*signal+state; state=signal+coefficient*next; signal=next; } previous[(size_t)c]=signal; output[(size_t)c]=input[(size_t)c]+(signal-input[(size_t)c])*(0.45f+amount*0.25f); }
        }
        if(type==9) { if(++write>=buffer.getNumSamples()) write=0; if(valid<buffer.getNumSamples()) ++valid; } phase+=increment; if(phase>=juce::MathConstants<double>::twoPi) phase-=juce::MathConstants<double>::twoPi; return output;
    }
private:
    juce::AudioBuffer<float> buffer; juce::SmoothedValue<float> depth,spread; double rate=44100, phase=0, increment=0; float feedback=0; int write=0,valid=0; std::array<std::array<float,4>,2> stages{}; std::array<float,2> previous{};
};
