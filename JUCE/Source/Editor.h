#pragma once
#include "Processor.h"
class TezSlider : public juce::Slider
{
public:
    void mouseEnter(const juce::MouseEvent& e) override { juce::Slider::mouseEnter(e); repaint(); }
    void mouseExit(const juce::MouseEvent& e) override { juce::Slider::mouseExit(e); repaint(); }
    std::function<void(const juce::MouseEvent&,int)> packGesture;
    void mouseDown(const juce::MouseEvent& e) override { if(packGesture) packGesture(e,0); else juce::Slider::mouseDown(e); repaint(); }
    void mouseDrag(const juce::MouseEvent& e) override { if(packGesture) packGesture(e,1); else juce::Slider::mouseDrag(e); repaint(); }
    void mouseUp(const juce::MouseEvent& e) override { if(packGesture) packGesture(e,2); else juce::Slider::mouseUp(e); repaint(); }
    void paintOverChildren(juce::Graphics&) override;
};
class TezLook : public juce::LookAndFeel_V4
{
public:
    void drawComboBox(juce::Graphics&,int,int,bool,int,int,int,int,juce::ComboBox&) override;
    void positionComboBoxText(juce::ComboBox&,juce::Label&) override;
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawLinearSlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider::SliderStyle,juce::Slider&) override;
};
class TezEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TezEditor(TezProcessor&);
    ~TezEditor() override { endPackGestures(); setLookAndFeel(nullptr); }
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    TezLook look;
    juce::Image mask;
    juce::Typeface::Ptr typeface;
    TezSlider record, play, mix, input, output;
    juce::ComboBox mode, transition, playCurve, fxPosition, maxRecord, engine, grainWindow, grainMax, pitchScale;
    TezSlider grainGlobalSize, grainDensity, panSpread, detuneSpread, pitchDepth, sizeDepth, positionDepth, stretchSpeedDepth, inputDepth, recordLengthDepth, playLengthDepth;
    std::array<TezSlider,2> fxDepth;
    juce::ToggleButton grainSync, stretchTransportLock, grainStretchFreeze;
    std::array<juce::ComboBox,2> fxType;
    std::array<TezSlider,2> fxQ, fxMix;
    std::array<juce::TextButton,4> tabs;
    int selectedPage = 1;
    juce::ComboBox modSelect, modShape, modDivision, modSource, modTrigger;
    TezSlider modRate, modShapeAmount, modRecord, modPlay, modPositionDepth;
    TezSlider envAttack, envRelease, envGain;
    juce::ToggleButton modSync;
    juce::ToggleButton modPattern;
    juce::ToggleButton modOneShot;
    std::array<TezSlider,8> modPoints;
    juce::ToggleButton latch;
    std::array<juce::ToggleButton,8> arm, reverse;
    std::array<TezSlider,8> levels, secondaryLevels, thirdLevels;
    std::array<juce::ComboBox,8> inputMenus;
    void timerCallback() override;
    unsigned lastAvailableInputs = ~0u;
    juce::TextButton clear { "Clear" };
    using SA=juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA=juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA=juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::vector<std::unique_ptr<SA>> sliders;
    std::vector<std::unique_ptr<BA>> buttons;
    std::vector<std::unique_ptr<CA>> combos;
    std::vector<std::unique_ptr<SA>> packAttachments;
    std::unique_ptr<SA> grainGlobalSizeAttachment;
    std::vector<std::unique_ptr<CA>> fxTypeAttachments;
    std::vector<std::unique_ptr<SA>> fxControlAttachments;
    std::vector<std::unique_ptr<SA>> modSliders;
    std::vector<std::unique_ptr<CA>> modCombos;
    std::unique_ptr<BA> modSyncAttachment;
    std::unique_ptr<BA> modOneShotAttachment;
    struct PackGesture { std::array<juce::RangedAudioParameter*,8> parameters{}; std::array<bool,8> touched{}; juce::Point<float> last{}; bool active=false; };
    std::array<PackGesture,3> packGestures;
    void handlePackGesture(int,const juce::MouseEvent&,int);
    void endPackGestures();
    void showPage(int);
    void selectModulator();
    void updateModView();
};
