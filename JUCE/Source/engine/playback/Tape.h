#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// Playback coloration and tempo-synced feedback, one instance per lane.
class TapeLane {
public:
    void prepare(double sampleRate, unsigned seed) {
        rate=sampleRate; state=seed?seed:1; phase=std::fmod(seed*0.173,1.0); filter={}; write=0; epoch=1;
        delay.setSize(2,juce::jmax(2,(int)std::ceil(sampleRate*3.0)+2)); delay.clear(); stamps.assign((size_t)delay.getNumSamples(),0);
    }
    void clear() noexcept { if(++epoch==0) { std::fill(stamps.begin(),stamps.end(),0); epoch=1; } filter={}; }
    double drift(float amount) noexcept {
        if(amount<=0.0f) return 1.0;
        phase+=0.19/rate; if(phase>=1.0) phase-=1.0;
        return std::exp2((double)amount*0.25*std::sin(phase*juce::MathConstants<double>::twoPi)/12.0);
    }
    static int feedbackDelaySamples(double sourceSamples, int capacity) noexcept {
        const double available=juce::jmax(1,capacity-1);
        if(!std::isfinite(sourceSamples) || sourceSamples<=1.0) return 1;
        const double subdivisions=std::ceil(sourceSamples/available);
        return juce::jlimit(1,(int)available,(int)std::round(sourceSamples/subdivisions));
    }
    void configure(float d, float q, float f, double delaySamples) noexcept {
        dirt=juce::jlimit(0.0f,1.0f,d); quality=juce::jlimit(0.0f,1.0f,q); feedback=juce::jlimit(0.0f,0.95f,f*0.9f);
        duration=feedbackDelaySamples(delaySamples,delay.getNumSamples());
        const float cutoff=juce::jmin((float)rate*0.45f,1800.0f+quality*quality*16200.0f); alpha=1.0f-std::exp(-juce::MathConstants<float>::twoPi*cutoff/(float)rate);
        drive=1.0f+dirt*5.0f; gain=1.0f/std::sqrt(drive);
        // Keep the feedback loop stable even when saturation boosts quiet signals.
        feedback /= juce::jmax(1.0f, drive*gain);
    }
    std::array<float,2> process(std::array<float,2> input) noexcept {
        const int count=delay.getNumSamples(); const int read=(write+count-duration)%count;
        for(int c=0;c<2;++c) {
            const float echo=stamps[(size_t)read]==epoch?delay.getSample(c,read):0.0f; float v=input[(size_t)c]+feedback*echo;
            if(dirt>0.00001f) v=std::tanh(v*drive)*gain;
            filter[(size_t)c]+=alpha*(v-filter[(size_t)c]);
            v=quality>=0.999f? v:filter[(size_t)c];
            state=1664525u*state+1013904223u; const float noise=(float)((state>>8)&0xffffffu)/8388608.0f-1.0f;
            v+=noise*(1.0f-quality)*0.0005f;
            delay.setSample(c,write,std::tanh(v)); input[(size_t)c]=v;
        }
        stamps[(size_t)write]=epoch; if(++write>=count) write=0; return input;
    }
private:
    juce::AudioBuffer<float> delay; std::vector<std::uint32_t> stamps; std::uint32_t epoch=1; std::array<float,2> filter{}; double rate=44100,phase=0; int write=0,duration=1; float dirt=0,quality=1,feedback=0,alpha=1,drive=1,gain=1; std::uint32_t state=1;
};
