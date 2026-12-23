#include "Processor.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <cmath>
#include <memory>
#include <vector>

#if JUCE_MAC && !defined(TEZ_STANDALONE_TEST)
void tezSetStandaloneDockIcon();
#endif

namespace {
class StandaloneSession final : public juce::AudioIODeviceCallback,
                                public std::enable_shared_from_this<StandaloneSession> {
public:
    explicit StandaloneSession(juce::PropertiesFile* settingsIn) : settings(settingsIn) {
        juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
        processor=std::make_unique<TezProcessor>();
        juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Undefined);
        if(settings) {
            processor->standaloneClock.bpm.store(juce::jlimit(5.0,400.0,settings->getDoubleValue("tempo",120.0)));
            processor->standaloneClock.metronome.store(settings->getBoolValue("metronome",false));
            for(int i=0;i<8;++i) processor->standaloneSources[(size_t)i].store(settings->getIntValue("input"+juce::String(i+1),-1));
        }
    }
    ~StandaloneSession() override {
        processor->standaloneDeviceSettings={}; processor->standaloneClearWhenOffline={}; settingsDialog.reset();
        if(settings) {
            if(auto xml=devices.createStateXml()) settings->setValue("audioDevice",xml.get());
            settings->setValue("tempo",processor->standaloneClock.bpm.load());
            settings->setValue("metronome",processor->standaloneClock.metronome.load());
            for(int i=0;i<8;++i) settings->setValue("input"+juce::String(i+1),processor->standaloneSources[(size_t)i].load());
            settings->saveIfNeeded();
        }
        devices.removeMidiInputDeviceCallback({},&midi);
        devices.removeAudioCallback(this);
    }
    void start() {
        const auto weak=weak_from_this();
        processor->standaloneDeviceSettings=[weak] { if(auto self=weak.lock()) self->showDeviceSettings(); };
        processor->standaloneClearWhenOffline=[weak] { if(auto self=weak.lock()) self->clearIfOffline(); };
        auto initialise=[weak](bool inputAllowed) {
            if(auto self=weak.lock()) {
                auto saved=self->settings?self->settings->getXmlValue("audioDevice"):nullptr;
                const auto error=self->devices.initialise(inputAllowed?1024:0,2,saved.get(),true);
                self->devices.addMidiInputDeviceCallback({},&self->midi);
                self->devices.addAudioCallback(self.get());
                if(error.isNotEmpty()) juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Audio device",error);
            }
        };
        if(juce::RuntimePermissions::isRequired(juce::RuntimePermissions::recordAudio) && !juce::RuntimePermissions::isGranted(juce::RuntimePermissions::recordAudio))
            juce::RuntimePermissions::request(juce::RuntimePermissions::recordAudio,initialise);
        else initialise(true);
    }
    TezProcessor& getProcessor() noexcept { return *processor; }
    void showDeviceSettings() {
        if(settingsDialog) { settingsDialog->setVisible(true); settingsDialog->toFront(true); return; }
        auto component=std::make_unique<juce::AudioDeviceSelectorComponent>(devices,0,1024,0,2,true,false,false,false);
        component->setSize(540,600);
        juce::DialogWindow::LaunchOptions options;
        options.content.setOwned(component.release()); options.dialogTitle="Audio and MIDI Settings";
        options.dialogBackgroundColour=juce::Colour(0xff191918); options.escapeKeyTriggersCloseButton=true; options.useNativeTitleBar=true; options.resizable=true;
        settingsDialog.reset(options.create()); settingsDialog->setVisible(true);
    }
    void audioDeviceAboutToStart(juce::AudioIODevice* device) override {
        const juce::ScopedLock callbackLock(processor->getCallbackLock());
        const double newRate=device->getCurrentSampleRate();
        if(newRate<=0.0) { renderEnabled.store(false,std::memory_order_release); return; }
        const int newBlock=juce::jmax(1,device->getCurrentBufferSizeSamples());
        if(!standaloneRateAllowed(preparedRate,newRate,processor->standaloneHasRecordings.load(std::memory_order_acquire))) {
            renderEnabled.store(false,std::memory_order_release);
            if(!revertPending.exchange(true)) {
                const auto weak=weak_from_this();
                juce::MessageManager::callAsync([weak] { if(auto self=weak.lock()) self->restoreDeviceAfterRejectedRate(); });
            }
            return;
        }
        const auto names=device->getInputChannelNames(); const auto active=device->getActiveInputChannels();
        physicalToActive.assign((size_t)names.size(),-1); int ordinal=0;
        for(int i=0;i<names.size();++i) if(active[i]) physicalToActive[(size_t)i]=ordinal++;
        physicalPointers.assign((size_t)names.size(),nullptr);
        processor->prepareStandaloneInputBlock(names.size());
        int defaultSource=-1; for(int i=0;i+1<names.size();i+=2) if(active[i] && active[i+1]) { defaultSource=2*i+1; break; } if(defaultSource<0) for(int i=0;i<names.size();++i) if(active[i]) { defaultSource=2*i; break; } if(defaultSource>=0) for(auto& source:processor->standaloneSources) { int unset=-1; source.compare_exchange_strong(unset,defaultSource,std::memory_order_relaxed); }
        processor->setStandaloneDeviceInputs(names,active);
        scratch.setSize(2,newBlock,false,true,false); midi.reset(newRate); incoming.ensureSize(65536);
        processor->setRateAndBufferSizeDetails(newRate,newBlock);
        if(preparedRate<=0.0 || std::abs(newRate-preparedRate)>0.01) { processor->prepareToPlay(newRate,newBlock); preparedRate=newRate; }
        { const juce::ScopedLock lock(lastGoodLock); lastGoodSetup=devices.getAudioDeviceSetup(); lastGoodSetup.sampleRate=newRate; lastGoodSetup.bufferSize=newBlock;
          lastGoodSetup.inputChannels=device->getActiveInputChannels(); lastGoodSetup.outputChannels=device->getActiveOutputChannels();
          lastGoodSetup.useDefaultInputChannels=false; lastGoodSetup.useDefaultOutputChannels=false; lastGoodType=device->getTypeName(); }
        renderEnabled.store(true,std::memory_order_release);
    }
    void audioDeviceStopped() override { renderEnabled.store(false,std::memory_order_release); }
    void audioDeviceIOCallbackWithContext(const float* const* inputs,int numInputs,float* const* outputs,int numOutputs,int samples,const juce::AudioIODeviceCallbackContext&) override {
        if(!renderEnabled.load(std::memory_order_acquire)) { for(int c=0;c<numOutputs;++c) if(outputs[c]) juce::FloatVectorOperations::clear(outputs[c],samples); return; }
        for(size_t physical=0;physical<physicalToActive.size();++physical) { const int index=physicalToActive[physical]; physicalPointers[physical]=index>=0 && index<numInputs && inputs?inputs[index]:nullptr; }
        for(int offset=0;offset<samples;) {
            const int count=juce::jmin(samples-offset,scratch.getNumSamples());
            const float* left=numInputs>0 && inputs?inputs[0]:nullptr; const float* right=numInputs>1 && inputs?inputs[1]:left;
            if(left) scratch.copyFrom(0,0,left+offset,count); else scratch.clear(0,0,count);
            if(right) scratch.copyFrom(1,0,right+offset,count); else scratch.clear(1,0,count);
            processor->setStandaloneInputBlock(physicalPointers.data(),(int)physicalPointers.size(),offset);
            incoming.clear(); midi.removeNextBlockOfMessages(incoming,count);
            juce::AudioBuffer<float> block(scratch.getArrayOfWritePointers(),2,count);
            { const juce::ScopedLock callbackLock(processor->getCallbackLock()); processor->processBlock(block,incoming); }
            if(numOutputs==1 && outputs[0]) { for(int i=0;i<count;++i) outputs[0][offset+i]=0.5f*(block.getSample(0,i)+block.getSample(1,i)); }
            else for(int c=0;c<numOutputs;++c) if(outputs[c]) { if(c<2) juce::FloatVectorOperations::copy(outputs[c]+offset,block.getReadPointer(c),count); else juce::FloatVectorOperations::clear(outputs[c]+offset,count); }
            offset+=count;
        }
    }
private:
    void clearIfOffline() { if(renderEnabled.load(std::memory_order_acquire)) return; const juce::ScopedLock callbackLock(processor->getCallbackLock()); if(!renderEnabled.load(std::memory_order_acquire)) processor->clearStandaloneWhenOffline(); }
    void restoreDeviceAfterRejectedRate() {
        juce::AudioDeviceManager::AudioDeviceSetup setup; juce::String type; { const juce::ScopedLock lock(lastGoodLock); setup=lastGoodSetup; type=lastGoodType; }
        if(type.isNotEmpty() && devices.getCurrentAudioDeviceType()!=type) devices.setCurrentAudioDeviceType(type,true);
        const auto error=devices.setAudioDeviceSetup(setup,true); revertPending.store(false);
        const auto message=error.isEmpty()?juce::String("Clear the recordings before changing the audio sample rate."):juce::String("The previous audio device could not be restored. Recordings are preserved; choose a device at the previous sample rate.\n\n")+error;
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Sample rate unchanged",message);
    }
    juce::PropertiesFile* settings=nullptr; std::unique_ptr<TezProcessor> processor;
    juce::AudioDeviceManager devices; juce::MidiMessageCollector midi; juce::MidiBuffer incoming; juce::AudioBuffer<float> scratch;
    std::vector<int> physicalToActive; std::vector<const float*> physicalPointers;
    std::unique_ptr<juce::DialogWindow> settingsDialog; juce::CriticalSection lastGoodLock;
    juce::AudioDeviceManager::AudioDeviceSetup lastGoodSetup; juce::String lastGoodType;
    double preparedRate=0.0; std::atomic<bool> renderEnabled{false},revertPending{false};
};

#ifndef TEZ_STANDALONE_TEST
class MainWindow final : public juce::DocumentWindow {
public:
    explicit MainWindow(TezProcessor& processor) : juce::DocumentWindow("Tezcatlipoca",juce::Colour(0xff191918),juce::DocumentWindow::allButtons) {
        setUsingNativeTitleBar(true); setContentOwned(processor.createEditor(),true); setResizable(true,false); getConstrainer()->setFixedAspectRatio(4.0/3.0); centreWithSize(getWidth(),getHeight()); setVisible(true);
    }
    void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
};
class TezStandaloneApplication final : public juce::JUCEApplication {
public:
    const juce::String getApplicationName() override { return "Tezcatlipoca"; }
    const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void initialise(const juce::String&) override {
#if JUCE_MAC
        tezSetStandaloneDockIcon();
#endif
        juce::PropertiesFile::Options options; options.applicationName="Tezcatlipoca"; options.filenameSuffix="settings"; options.folderName="modularsamples"; options.osxLibrarySubFolder="Application Support"; properties.setStorageParameters(options);
        session=std::make_shared<StandaloneSession>(properties.getUserSettings()); session->start(); window=std::make_unique<MainWindow>(session->getProcessor());
    }
    void shutdown() override { window.reset(); session.reset(); properties.saveIfNeeded(); }
    void systemRequestedQuit() override { quit(); }
private:
    juce::ApplicationProperties properties; std::shared_ptr<StandaloneSession> session; std::unique_ptr<MainWindow> window;
};
#endif
}
#ifndef TEZ_STANDALONE_TEST
JUCE_CREATE_APPLICATION_DEFINE(TezStandaloneApplication)
#endif
