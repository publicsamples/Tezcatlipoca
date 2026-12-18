#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <vector>

// Digital reverb adapted from Quetzalcoatl's four-comb/two-allpass network.
class DigitalReverb {
public:
    void prepare(double sr) { rate=sr; constexpr float combTime[]{0.0297f,0.0371f,0.0411f,0.0437f}, allTime[]{0.0050f,0.0017f}; for(int c=0;c<2;++c) { const float stereo=c==0?1.0f:1.035f; for(int i=0;i<4;++i) comb[(size_t)c][(size_t)i].assign((size_t)juce::jmax(1,juce::roundToInt(sr*combTime[i]*stereo)),0); for(int i=0;i<2;++i) allpass[(size_t)c][(size_t)i].assign((size_t)juce::jmax(1,juce::roundToInt(sr*allTime[i]*stereo)),0); } combIndex={}; allIndex={}; filter={}; combValid={}; allValid={}; }
    void clear() noexcept { combValid={}; allValid={}; filter={}; }
    void set(float size,float decay,float damping) noexcept { const float scale=0.72f+juce::jlimit(0.0f,1.0f,size)*0.56f, dec=0.25f+juce::jlimit(0.0f,1.0f,decay)*0.72f; constexpr float base[]{0.773f,0.802f,0.753f,0.733f}; for(int i=0;i<4;++i) gains[(size_t)i]=juce::jlimit(0.1f,0.97f,base[i]*dec*scale); const float hz=juce::jlimit(20.0f,20000.0f,1200.0f+juce::jlimit(0.0f,1.0f,damping)*13800.0f); alpha=1.0f-std::exp(-juce::MathConstants<float>::twoPi*hz/(float)rate); }
    std::array<float,2> process(std::array<float,2> input) noexcept { std::array<float,2> out{}; for(int c=0;c<2;++c) { float wet=0; for(int i=0;i<4;++i) { auto& line=comb[(size_t)c][(size_t)i]; auto& at=combIndex[(size_t)c][(size_t)i]; auto& state=filter[(size_t)c][(size_t)i]; auto& valid=combValid[(size_t)c][(size_t)i]; const float delayed=valid>=line.size()?line[at]:0.0f; if(valid<line.size()) ++valid; state+=alpha*(delayed-state); line[at]=input[(size_t)c]+state*gains[(size_t)i]; if(++at==line.size()) at=0; wet+=delayed; } wet*=0.25f; for(int i=0;i<2;++i) { auto& line=allpass[(size_t)c][(size_t)i]; auto& at=allIndex[(size_t)c][(size_t)i]; auto& valid=allValid[(size_t)c][(size_t)i]; const float delayed=valid>=line.size()?line[at]:0.0f, feedback=i==0?0.70f:0.50f; if(valid<line.size()) ++valid; line[at]=wet+delayed*feedback; wet=delayed-wet*feedback; if(++at==line.size()) at=0; } out[(size_t)c]=wet; } return out; }
private:
    double rate=44100; float alpha=0; std::array<float,4> gains{}; std::array<std::array<std::vector<float>,4>,2> comb; std::array<std::array<std::vector<float>,2>,2> allpass; std::array<std::array<size_t,4>,2> combIndex{}; std::array<std::array<size_t,2>,2> allIndex{}; std::array<std::array<float,4>,2> filter{}; std::array<std::array<size_t,4>,2> combValid{}; std::array<std::array<size_t,2>,2> allValid{};
};
