#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include "engine/modulation/Lfo.h"
#include "engine/playback/Granular.h"
#include "engine/playback/GrainTraversal.h"
#include "engine/playback/Stretch.h"

class TezProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    TezProcessor();
    ~TezProcessor() override { stopTimer(); }
    const juce::String getName() const override { return "Tezcatlipoca"; }
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorValueTreeState state;
    static juce::AudioProcessorValueTreeState::ParameterLayout makeParameters();
    void requestClear(int lane) noexcept { if (lane >= 0 && lane < 8) clearRequests.fetch_or(1u << static_cast<unsigned>(lane), std::memory_order_relaxed); }
    void requestClearSelected() noexcept { requestClear(selectedPlaybackLane.load(std::memory_order_relaxed)); }
    std::atomic<unsigned> availableInputBuses { 1 };
    std::array<std::atomic<float>, 256> scopeSamples {};
    std::atomic<unsigned> scopeWrite { 0 };
    void servicePendingDisarms(); // message thread only
private:
    struct Lane { juce::AudioBuffer<float> audio, capture; GranularLane granular; GrainTraversal grainTraversal; StretchLane stretch; int visitCount=0, length=0, write=0, start=0; double read=0, oldRead=0; int directionFade=0; bool directionReverse=false, oldReverse=false, recording=false, latchSpent=false, clearHold=false; };
    std::array<Lane, 8> lanes;
    std::array<std::array<juce::dsp::StateVariableTPTFilter<float>, 8>, 2> filters;
    std::atomic<unsigned> clearRequests { 0 };
    std::atomic<unsigned> pendingDisarms { 0 };
    std::array<juce::RangedAudioParameter*,8> armParameters {};
    void timerCallback() override;
    juce::SmoothedValue<float> inputGainSmooth, outputGainSmooth, mixSmooth;
    std::array<juce::SmoothedValue<float>, 8> playbackGains;
    std::array<juce::SmoothedValue<float>, 8> playbackSpeeds, engineBlend;
    std::atomic<int> selectedPlaybackLane { 0 };
    std::array<quetz::modulation::Lfo,4> lfos;
    struct ModRefs { std::atomic<float>* shape{}; std::atomic<float>* rate{}; std::atomic<float>* sync{}; std::atomic<float>* division{}; std::atomic<float>* modifier{}; std::atomic<float>* record{}; std::atomic<float>* play{}; std::atomic<float>* positionDepth{}; std::atomic<float>* attack{}; std::atomic<float>* release{}; std::atomic<float>* inputGain{}; std::atomic<float>* source{}; std::atomic<float>* trigger{}; std::atomic<float>* note{}; std::atomic<float>* oneShot{}; std::array<std::atomic<float>*,8> points{}; };
    std::array<ModRefs,4> modRefs;
    std::array<float,4> envelope{};
    std::array<float,2> previousWet{};
    struct FxRefs { std::atomic<float>* type{}; std::atomic<float>* q{}; std::atomic<float>* mix{}; std::array<std::atomic<float>*,8> cutoff{}; };
    std::array<FxRefs,2> fxRefs;
    std::array<std::atomic<float>*,8> arms{}, reverses{}, recordLevels{}, speeds{}, inputSources{}, playLengths{}, recordLengths{}, grainPitch{}, grainSize{}, grainMs{}, grainPosition{}, stretchDivisions{};
    std::array<double,8> lastStretchBeats {};
    std::array<float,4> modOutput {};
    int modulationTick = 0, lastEngine = -1; bool lastStretchLock = false, lastGrainFreeze = false;
    std::array<int,4> lastTrigger { -1,-1,-1,-1 };
    std::array<bool,4> lastSync {}, triggered {};
    bool wasPlaying = false, hadPpq = false;
    double expectedPpq = 0.0;
    int modulatedRecord = 0;
    double rate = 44100;
    float param (const juce::String& id) const { return state.getRawParameterValue(id)->load(); }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TezProcessor)
};
