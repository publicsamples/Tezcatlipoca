#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include "BipolarTone.h"
#include <array>
#include <atomic>
#include <cmath>
#include <memory>
#include <vector>

// Stereo delay with non-real-time, on-demand buffer growth. Old buffers stay
// alive until prepare/destruction so the audio thread never frees storage.
class TempoDelay {
public:
    void prepare(double rate) {
        sampleRate=rate; smoothing=1.0-std::exp(-1.0/(0.05*rate)); buffers.clear();
        auto initial=std::make_unique<juce::AudioBuffer<float>>(2,juce::jmax(4,(int)std::ceil(rate*6.0)+4)); initial->clear();
        auto* p=initial.get(); buffers.push_back(std::move(initial)); current.store(p,std::memory_order_release); requested.store(p->getNumSamples(),std::memory_order_relaxed); active=p; write=0; valid=0; time=0; target=1; phase=0; bbdInput={}; toneState={}; toneTiming=quetz::tone::Timing(rate); spread=targetSpread=0.0; reverseOffset=reverseOffsetTarget=0.0; reverseFade=reverseFadeTarget=2.0; bbdAlpha=(1.0f-std::exp(-juce::MathConstants<float>::twoPi*juce::jmin(12000.0f,(float)rate*0.45f)/(float)rate))*0.55f;
    }
    void clear() noexcept { valid=0; phase=0; bbdInput={}; toneState={}; }
    void setTime(double samples, bool reverse=false) noexcept {
        target=juce::jmax(1.0,samples); reverseMode=reverse; const int required=juce::jmax(4,(int)std::ceil(target*(reverse?3.0+0.5*std::abs(reverseOffsetTarget):1.0)+sampleRate*0.02)+3);
        if(required>requested.load(std::memory_order_relaxed)) requested.store(required,std::memory_order_release);
        if(time<=0) time=target;
    }
    void setReverseControls(float offset,float crossfade) noexcept { reverseOffsetTarget=juce::jlimit(-1.0f,1.0f,offset); reverseFadeTarget=6.0-5.0*juce::jlimit(0.0f,1.0f,crossfade); }
    void setColour(float amount,float stereoSpread) noexcept { tone=juce::jlimit(-1.0f,1.0f,amount); toneAlpha=quetz::tone::alpha(tone,sampleRate); targetSpread=juce::jlimit(0.0f,1.0f,stereoSpread)*sampleRate*0.02; }
    // Only the background worker calls this method.
    void serviceGrowth() {
        auto* currentBuffer=current.load(std::memory_order_acquire); const int wanted=requested.load(std::memory_order_acquire);
        if(!currentBuffer || wanted<=currentBuffer->getNumSamples()) return;
        try { auto next=std::make_unique<juce::AudioBuffer<float>>(2,wanted); next->clear(); auto* p=next.get(); buffers.push_back(std::move(next)); current.store(p,std::memory_order_release); } catch(const std::bad_alloc&) { requested.store(currentBuffer->getNumSamples(),std::memory_order_release); }
    }
    std::array<float,2> process(std::array<float,2> input, float feedback, int type=4) noexcept {
        auto* latest=current.load(std::memory_order_acquire); if(latest!=active) { active=latest; write=0; valid=0; time=target; phase=0; bbdInput={}; }
        const int count=active->getNumSamples(); const bool ready=target*(reverseMode?3.0+0.5*std::abs(reverseOffsetTarget):1.0)+(type==4?targetSpread:0.0)<=(double)count-2.0;
        time += (target-time)*smoothing; spread += (targetSpread-spread)*smoothing; reverseOffset += (reverseOffsetTarget-reverseOffset)*smoothing; reverseFade += (reverseFadeTarget-reverseFade)*smoothing; const double effective=juce::jlimit(1.0,(double)count-2.0,time);
        auto read=[&](int c,double delay) noexcept { delay=juce::jlimit(1.0,(double)count-2.0,delay); if(delay>(double)valid) return 0.0f; double position=write-delay; if(position<0) position+=count; const int first=(int)position, second=(first+1)%count; return juce::jmap((float)(position-first),active->getSample(c,first),active->getSample(c,second)); };
        std::array<float,2> wet{};
        if(type==12 && ready) { const double p1=phase,p2=std::fmod(phase+0.5,1.0), w1=std::pow(std::sin(juce::MathConstants<double>::pi*p1),reverseFade), w2=std::pow(std::sin(juce::MathConstants<double>::pi*p2),reverseFade), gain=juce::jmax(0.00001,w1+w2), offset=reverseOffset*effective*0.5; for(int c=0;c<2;++c) wet[(size_t)c]=(float)((read(c,effective*(1.0+2.0*p1)+offset)*w1+read(c,effective*(1.0+2.0*p2)+offset)*w2)/gain); phase+=1.0/effective; if(phase>=1.0) phase-=1.0; }
        else if(ready) for(int c=0;c<2;++c) { const double offset=type==4?(c==0?-spread:spread):0.0; wet[(size_t)c]=read(c,effective+offset); }
        if(type==4 || type==11) for(int c=0;c<2;++c) wet[(size_t)c]=quetz::tone::process(wet[(size_t)c],toneState[(size_t)c],tone,toneAlpha,toneTiming);
        for(int c=0;c<2;++c) { float feed=input[(size_t)c]; if(type==11) { bbdInput[(size_t)c]+=bbdAlpha*(feed+std::tanh(wet[(size_t)c]*1.12f)*juce::jlimit(0.0f,0.88f,feedback)-bbdInput[(size_t)c]); feed=bbdInput[(size_t)c]; } else feed+=wet[(size_t)c]*juce::jlimit(0.0f,type==12?0.85f:0.92f,feedback); active->setSample(c,write,feed); }
        if(++write>=count) write=0; if(valid<count) ++valid; return wet;
    }
private:
    std::vector<std::unique_ptr<juce::AudioBuffer<float>>> buffers;
    std::atomic<juce::AudioBuffer<float>*> current{nullptr}; std::atomic<int> requested{0}; juce::AudioBuffer<float>* active=nullptr;
    double sampleRate=44100,time=0,target=1,smoothing=0,phase=0,spread=0,targetSpread=0,reverseOffset=0,reverseOffsetTarget=0,reverseFade=2,reverseFadeTarget=2; quetz::tone::Timing toneTiming; std::array<quetz::tone::State,2> toneState{}; float tone=0,toneAlpha=0; int write=0,valid=0; bool reverseMode=false; std::array<float,2> bbdInput{}; float bbdAlpha=0;
};
