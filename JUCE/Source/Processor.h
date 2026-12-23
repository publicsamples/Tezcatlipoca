#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <unordered_map>
#include "engine/modulation/Lfo.h"
#include "engine/playback/Granular.h"
#include "engine/playback/GrainTraversal.h"
#include "engine/playback/Stretch.h"
#include "engine/playback/Tape.h"
#include "engine/playback/LiveInput.h"
#include "engine/effects/TempoDelay.h"
#include "engine/effects/ColorFx.h"
#include "engine/effects/DigitalReverb.h"
#include "engine/effects/Chorus.h"
#include "engine/effects/ModulationFx.h"
#include "engine/effects/FxPackSchema.h"
#include "engine/StandaloneClock.h"

class TezProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    TezProcessor();
    ~TezProcessor() override { stopTimer(); delayWorker.stopThread(-1); }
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
    static const juce::StringArray& modulationTargetIds();
    static const juce::StringArray& modulationTargetNames();
    bool addModulationRoute(int modulator, const juce::String& targetId);
    void requestClear(int lane) noexcept { if (lane >= 0 && lane < 8) clearRequests.fetch_or(1u << static_cast<unsigned>(lane), std::memory_order_relaxed); }
    void requestClearAll() noexcept { clearRequests.fetch_or(0xffu, std::memory_order_relaxed); }
    std::atomic<int> lastEditorPage { 2 }, lastEditorModulator { 1 };
    StandaloneClock standaloneClock;
    std::function<void()> standaloneDeviceSettings, standaloneClearWhenOffline;
    void clearStandaloneWhenOffline() noexcept;
    std::array<std::atomic<int>,8> standaloneSources {{-1,-1,-1,-1,-1,-1,-1,-1}};
    std::atomic<bool> standaloneHasRecordings { false };
    std::atomic<unsigned> standaloneDeviceRevision { 0 };
    void setStandaloneDeviceInputs(const juce::StringArray& names,const juce::BigInteger& active);
    void getStandaloneDeviceInputs(juce::StringArray& names,juce::BigInteger& active) const;
    void prepareStandaloneInputBlock(int physicalChannels);
    void setStandaloneInputBlock(const float* const* channels,int count,int sampleOffset) noexcept;

    std::atomic<unsigned> availableInputBuses { 1 };
    std::atomic<unsigned> fixedLengthTooLong { 0 };
    std::atomic<double> recordingTempo { 0.0 };
    void constrainRecordLengths();
    std::array<std::atomic<float>, 256> scopeSamples {};
    std::atomic<unsigned> scopeWrite { 0 };
    std::array<std::array<std::atomic<float>,64>,8> recordScopes {}, playbackScopes {};
    std::array<std::array<std::atomic<float>,256>,4> modScopes {};
    std::atomic<unsigned> modScopeWrite { 0 };
    std::array<std::array<std::atomic<float>,256>,4> modDisplaySamples {};
    std::array<std::atomic<unsigned>,4> modDisplayWrite {};
    std::array<std::atomic<float>,4> modPhase {};
    std::array<std::atomic<bool>,8> playbackScopeActive {};
    std::atomic<float> recordModPosition { -1.0f }, playbackModPosition { -1.0f };
    std::array<std::atomic<float>,2048> modulationPositions {};
    void servicePendingDisarms(); // message thread only
private:
    void clearLane(int lane) noexcept;
    mutable juce::CriticalSection standaloneInputLock;
    juce::StringArray standaloneInputNames;
    juce::BigInteger standaloneInputActive;
    std::vector<const float*> standaloneInputPointers;
    bool standaloneDirectInputs=false;
    struct Lane { juce::AudioBuffer<float> audio, capture; GranularLane granular; GrainTraversal grainTraversal; StretchLane stretch; LiveInputLane live; TapeLane tape; int visitCount=0, length=0, write=0, start=0, fixedTarget=0; double read=0, oldRead=0; int directionFade=0; bool directionReverse=false, oldReverse=false, recording=false, latchSpent=false, clearHold=false, fixedCapture=false, fixedSawLeave=false, fixedBlocked=false, playbackActive=false, playbackRetriggerPending=false; };
    std::array<Lane, 8> lanes;
    std::array<std::array<juce::dsp::StateVariableTPTFilter<float>, 8>, 2> filters;
    std::array<std::array<TempoDelay,8>,2> delays;
    std::array<std::array<ColorFx,8>,2> colorFx;
    std::array<std::array<DigitalReverb,8>,2> reverbs;
    std::array<std::array<Chorus,8>,2> choruses;
    std::array<std::array<std::array<ModulationFx,8>,2>,2> modulationFx;
    struct DelayWorker : juce::Thread { explicit DelayWorker(TezProcessor& p):juce::Thread("Tez delay allocation"), owner(p) {} void run() override { while(!threadShouldExit()) { for(auto& stage:owner.delays) for(auto& delay:stage) { if(threadShouldExit()) return; delay.serviceGrowth(); } wait(30); } } TezProcessor& owner; };
    DelayWorker delayWorker { *this };
    std::atomic<unsigned> clearRequests { 0 };
    std::atomic<unsigned> pendingDisarms { 0 };
    std::array<juce::RangedAudioParameter*,8> armParameters {};
    void timerCallback() override;
    juce::SmoothedValue<float> inputGainSmooth, outputGainSmooth, mixSmooth, liveFeedbackSmooth;
    std::array<juce::SmoothedValue<float>, 8> playbackGains, laneOutputGains;
    std::array<juce::SmoothedValue<float>, 8> playbackSpeeds, engineBlend, tapePitch, liveWindowSmooth, liveMixDetuneBlend;
    std::atomic<int> selectedPlaybackLane { 0 };
    std::array<quetz::modulation::Lfo,4> lfos;
    struct ModRefs { std::atomic<float>* shape{}; std::atomic<float>* rate{}; std::atomic<float>* sync{}; std::atomic<float>* division{}; std::atomic<float>* modifier{}; std::atomic<float>* record{}; std::atomic<float>* play{}; std::atomic<float>* positionDepth{}; std::atomic<float>* attack{}; std::atomic<float>* release{}; std::atomic<float>* inputGain{}; std::atomic<float>* source{}; std::atomic<float>* trigger{}; std::atomic<float>* note{}; std::atomic<float>* oneShot{}; std::array<std::atomic<float>*,8> points{}; std::atomic<float>* stepCount{}; std::array<std::atomic<float>*,16> sequence{}; std::atomic<float>* tableCount{}; std::array<std::atomic<float>*,16> tableX{},tableY{},tableCurve{}; };
    std::array<ModRefs,4> modRefs;
    struct RouteRefs { std::atomic<float>* target{}; std::atomic<float>* depth{}; std::atomic<float>* bipolar{}; };
    std::array<std::array<RouteRefs,8>,4> routeRefs {};
    std::unordered_map<const std::atomic<float>*,int> matrixParameterIndices;
    std::unordered_map<const std::atomic<float>*,int> fxSharedTargetIndices;
    std::vector<juce::RangedAudioParameter*> matrixParameters;
    std::array<float,4> envelope{};
    std::array<float,2> previousWet{}, previousSelector{};
    std::array<std::array<float,2>,8> previousPlaybackLane{};
    struct GenericFxPackRefs { std::atomic<float>* choice{}; std::atomic<float>* global{}; std::atomic<float>* globalMs{}; std::array<std::array<std::atomic<float>*,8>,4> lanes{}; };
    struct FxRefs { std::array<GenericFxPackRefs,7> generic{}; std::atomic<float>* type{}; std::atomic<float>* q{}; std::atomic<float>* mix{}; std::atomic<float>* delayFeedback{}; std::atomic<float>* delaySync{}; std::atomic<float>* delayTone{}; std::atomic<float>* delaySpread{}; std::atomic<float>* bbdTone{}; std::atomic<float>* reverseOffset{}; std::atomic<float>* reverseCrossfade{}; std::atomic<float>* driveTone{}; std::atomic<float>* driveOutput{}; std::atomic<float>* crushRate{}; std::atomic<float>* crushDrive{}; std::atomic<float>* crushTone{}; std::atomic<float>* reverbDecay{}; std::atomic<float>* reverbDamping{}; std::atomic<float>* reverbPreDelay{}; std::atomic<float>* chorusSync{}; std::atomic<float>* chorusRange{}; std::atomic<float>* chorusTone{}; std::atomic<float>* chorusPack{}; std::atomic<float>* chorusGlobalRate{}; std::atomic<float>* chorusGlobalMs{}; std::array<std::array<std::atomic<float>*,8>,4> chorusAlternates{}; std::array<std::atomic<float>*,3> stereoSpread{}; std::array<std::atomic<float>*,2> delayVariantSync{},delayVariantFeedback{}; std::array<std::array<std::atomic<float>*,8>,2> delayVariantTime{},delayVariantMs{}; std::array<std::atomic<float>*,2> modSync{},modDepth{},modFeedback{},modPack{},modGlobalRate{},modGlobalMs{}; std::array<std::array<std::atomic<float>*,8>,2> modSweep{}; std::array<std::array<std::array<std::atomic<float>*,8>,3>,2> modAlternates{}; std::array<std::array<std::atomic<float>*,8>,2> modRate{},modMs{}; std::array<std::atomic<float>*,8> cutoff{}, delayTime{}, delayMs{}, drive{}, bits{}, reverbSize{}, chorusRate{}, chorusMs{}; };
    std::array<FxRefs,2> fxRefs;
    std::array<std::atomic<float>*,8> arms{}, liveMutes{}, reverses{}, recordLevels{}, laneOutputLevels{}, speeds{}, inputSources{}, playLengths{}, recordLengths{}, grainPitch{}, grainSize{}, grainMs{}, grainPosition{}, stretchDivisions{}, liveWindows{}, tapeDrifts{}, tapeDivisions{};
    std::array<double,8> lastStretchBeats {};
    std::array<float,4> modOutput {};
    std::array<double,4> modDisplayCountdown {};
    int modulationTick = 0, lastEngine = -1, lastLiveEngine = -1, lastRecordMode = -1; bool lastStretchLock = false, lastGrainFreeze = false;
    std::array<int,4> lastTrigger { -1,-1,-1,-1 };
    std::array<bool,4> lastSync {}, triggered {};
    bool wasPlaying = false, hadPpq = false;
    double expectedPpq = 0.0;
    int modulatedRecord = 0;
    std::array<bool,2048> previousModulationIndicators {};
    float limiterGain = 1.0f;
    double rate = 44100;
    float param (const juce::String& id) const { return state.getRawParameterValue(id)->load(); }
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TezProcessor)
};
