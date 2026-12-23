#pragma once
#include <juce_core/juce_core.h>
#include <atomic>
#include <cmath>
#include <cstdint>

inline bool standaloneRateAllowed(double preparedRate,double proposedRate,bool hasRecordings) noexcept { return !hasRecordings || preparedRate<=0.0 || std::abs(proposedRate-preparedRate)<=0.01; }

// Standalone transport. The audio thread owns position and click state; the
// editor only exchanges bounded controls and reset requests through atomics.
class StandaloneClock {
public:
    struct Block { double ppq=0.0, bpm=120.0; bool playing=false, reset=false; };
    std::atomic<bool> playing{false}, metronome{false};
    std::atomic<double> bpm{120.0}, displayedPpq{0.0};
    void requestReset() noexcept { resetCount.fetch_add(1,std::memory_order_release); }
    Block beginBlock(int samples,double sampleRate) noexcept {
        const auto generation=resetCount.load(std::memory_order_acquire);
        const bool reset=generation!=seenReset; if(reset) { seenReset=generation; position=0; nextBeat=0; clickRemaining=0; wasPlaying=false; }
        const bool running=playing.load(std::memory_order_relaxed);
        const double tempo=juce::jlimit(5.0,400.0,bpm.load(std::memory_order_relaxed));
        if(running && !wasPlaying) { const auto nearest=std::round(position); nextBeat=(std::int64_t)(std::abs(position-nearest)<1.0e-9?nearest:std::floor(position)+1.0); }
        if(!running) clickRemaining=0;
        const Block block{position,tempo,running,reset};
        if(running && sampleRate>0) position+=juce::jmax(0,samples)*tempo/(60.0*sampleRate);
        if(!metronome.load(std::memory_order_relaxed)) nextBeat=(std::int64_t)std::floor(position)+1;
        displayedPpq.store(position,std::memory_order_relaxed); wasPlaying=running; return block;
    }
    float click(const Block& block,int sample,double sampleRate) noexcept {
        if(!block.playing || !metronome.load(std::memory_order_relaxed) || sampleRate<=0) { clickRemaining=0; return 0.0f; }
        const double ppq=block.ppq+(double)sample*block.bpm/(60.0*sampleRate);
        if(ppq+1.0e-10 >= (double)nextBeat) { const bool downbeat=(nextBeat%4)==0; ++nextBeat; clickLength=juce::jmax(1,(int)std::round(sampleRate*0.025)); clickRemaining=clickLength; clickPhase=0; clickIncrement=juce::MathConstants<double>::twoPi*(downbeat?1800.0:1200.0)/sampleRate; clickLevel=downbeat?0.22f:0.14f; }
        if(clickRemaining<=0) return 0.0f;
        const float envelope=(float)clickRemaining/(float)clickLength; const float result=clickLevel*envelope*(float)std::sin(clickPhase); clickPhase+=clickIncrement; --clickRemaining; return result;
    }
private:
    std::atomic<std::uint64_t> resetCount{0}; std::uint64_t seenReset=0; double position=0,clickPhase=0,clickIncrement=0; std::int64_t nextBeat=0; int clickRemaining=0,clickLength=1; float clickLevel=0; bool wasPlaying=false;
};
