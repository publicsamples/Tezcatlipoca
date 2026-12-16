#include "Editor.h"
#include <cmath>
#include "engine/modulation/TempoDivisions.h"
#include <BinaryData.h>
void TezSlider::paintOverChildren(juce::Graphics& g)
{
    if(!isMouseOverOrDragging()) return;
    auto r=getLocalBounds().removeFromBottom(18).reduced(1);
    g.setColour(juce::Colour(0xee171613)); g.fillRoundedRectangle(r.toFloat(),3);
    g.setColour(juce::Colour(0xffeee2cf)); g.setFont(11.0f);
    g.drawFittedText(getTextFromValue(getValue()),r,juce::Justification::centred,1);
}
void TezLook::drawLinearSlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float,float,juce::Slider::SliderStyle style,juce::Slider& slider)
{
    if(style!=juce::Slider::LinearVertical) { juce::LookAndFeel_V4::drawLinearSlider(g,x,y,w,h,pos,0,0,style,slider); return; }
    auto area=juce::Rectangle<float>((float)x,(float)y,(float)w,(float)h).reduced(3.0f,5.0f); g.setColour(juce::Colour(0xff24221e)); g.fillRect(area); const float top=juce::jlimit(area.getY(),area.getBottom(),pos); auto fill=area.withY(top).withBottom(area.getBottom()); if(slider.getComponentID()=="depth") g.setColour(juce::Colour(0xffc55d53)); else g.setGradientFill(juce::ColourGradient(juce::Colour(0xffd0a475),fill.getX(),fill.getY(),juce::Colour(0xff704c37),fill.getX(),fill.getBottom(),false)); g.fillRect(fill);
}
void TezLook::drawComboBox(juce::Graphics& g,int w,int h,bool down,int bx,int by,int bw,int bh,juce::ComboBox& box)
{
    if(box.getComponentID()!="inputSource" && w>=40) { juce::LookAndFeel_V4::drawComboBox(g,w,h,down,bx,by,bw,bh,box); return; }
    g.setColour(juce::Colour(0xff242320)); g.fillRoundedRectangle(0,0,(float)w,(float)h,2.0f); g.setColour(juce::Colour(0xff827665)); g.drawRoundedRectangle(0.5f,0.5f,(float)w-1,(float)h-1,2.0f,1.0f); if(box.getComponentID()=="inputSource") { juce::Path arrow; arrow.startNewSubPath((float)w-12,(float)h*0.42f); arrow.lineTo((float)w-8,(float)h*0.58f); arrow.lineTo((float)w-4,(float)h*0.42f); g.strokePath(arrow,juce::PathStrokeType(1.2f)); }
}
void TezLook::positionComboBoxText(juce::ComboBox& box,juce::Label& label)
{
    if(box.getComponentID()=="inputSource") { label.setBounds(2,0,box.getWidth()-16,box.getHeight()); label.setJustificationType(juce::Justification::centredLeft); label.setFont(juce::Font(juce::FontOptions(10.0f))); return; }
    if(box.getWidth()>=40) { juce::LookAndFeel_V4::positionComboBoxText(box,label); return; }
    label.setBounds(0,0,box.getWidth(),box.getHeight()); label.setJustificationType(juce::Justification::centred); label.setFont(juce::Font(juce::FontOptions(11.0f)));
}
void TezLook::drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider&)
{
    auto bounds=juce::Rectangle<float>((float)x,(float)y,(float)w,(float)h).reduced(5); auto d=juce::jmin(bounds.getWidth(),bounds.getHeight()); auto r=bounds.withSizeKeepingCentre(d,d);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff353129),r.getX()+d*0.3f,r.getY()+d*0.2f,juce::Colour(0xff080909),r.getRight(),r.getBottom(),false)); g.fillEllipse(r); g.setColour(juce::Colour(0xffc7b79c)); g.drawEllipse(r,1.4f);
    auto a=start+pos*(end-start); auto c=r.getCentre(); g.setColour(juce::Colour(0xffd5a36e)); g.drawLine(c.x+std::sin(a)*d*0.28f,c.y-std::cos(a)*d*0.28f,c.x+std::sin(a)*d*0.40f,c.y-std::cos(a)*d*0.40f,2.0f);
}
void TezLook::drawToggleButton(juce::Graphics& g,juce::ToggleButton& b,bool over,bool)
{
    if(b.getName()=="lane") { auto r=b.getLocalBounds().toFloat().reduced(1); g.setColour(over?juce::Colour(0xff24221e):juce::Colour(0xff141514)); g.fillEllipse(r); auto active=b.getToggleState(); g.setColour(active?(b.getComponentID()=="record"?juce::Colour(0xffc55d53):juce::Colour(0xff68a39b)):juce::Colour(0xff887e6e)); g.drawEllipse(r,active?1.8f:1.0f); g.setColour(juce::Colour(0xffdbceb6)); g.setFont(13.0f); g.drawText(b.getButtonText(),b.getLocalBounds(),juce::Justification::centred); return; }
    juce::LookAndFeel_V4::drawToggleButton(g,b,over,false);
}
TezEditor::TezEditor(TezProcessor& p): AudioProcessorEditor(&p)
{
    setLookAndFeel(&look);
    mask=juce::ImageCache::getFromMemory(BinaryData::mask_png,BinaryData::mask_pngSize);
    startTimerHz(30);
    typeface=juce::Typeface::createSystemTypefaceFor(BinaryData::MontserratMedium_ttf,BinaryData::MontserratMedium_ttfSize);
    setSize(1024,768); setResizable(true,true); getConstrainer()->setFixedAspectRatio(4.0/3.0);
    auto slider=[&](juce::Slider& s,const char* id) { addAndMakeVisible(s); s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); s.setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xffc89562)); sliders.push_back(std::make_unique<SA>(p.state,id,s)); };
    slider(record,"record"); slider(play,"play"); slider(mix,"mix"); slider(input,"input"); slider(output,"output");
    record.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
    play.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
    // Match the lane buttons to the two stops of a non-continuous 270-degree sweep.
    const auto start=juce::MathConstants<float>::pi*1.25f;
    const auto end=juce::MathConstants<float>::pi*2.75f;
    record.setRotaryParameters(start,end,true);
    play.setRotaryParameters(start,end,true);
    mode.addItemList({"Replace","Overdub","Live"},1); transition.addItemList({"Switch","Stack"},1); addAndMakeVisible(mode); addAndMakeVisible(transition); combos.push_back(std::make_unique<CA>(p.state,"mode",mode)); combos.push_back(std::make_unique<CA>(p.state,"transition",transition));
    engine.addItemList({"Normal","Granular","Stretch","Granular Stretch"},1); engine.setComponentID("playbackEngine"); addAndMakeVisible(engine); combos.push_back(std::make_unique<CA>(p.state,"engine",engine)); engine.onChange=[this]{ if(selectedPage==2) showPage(2); };
    grainWindow.addItemList({"Hann","Triangle"},1); addChildComponent(grainWindow); combos.push_back(std::make_unique<CA>(p.state,"grainWindow",grainWindow));
    grainMax.addItemList({"4","8","16","32"},1); grainMax.setTooltip("Maximum simultaneous grains per lane"); addChildComponent(grainMax); combos.push_back(std::make_unique<CA>(p.state,"grainMax",grainMax));
    addChildComponent(grainGlobalSize); grainGlobalSize.setComponentID("grainGlobalSize"); grainGlobalSize.setTooltip("Grain size for all lanes"); grainGlobalSize.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); grainGlobalSize.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
    grainDensity.setTooltip("Density from sparse to the selected Max Grains"); addChildComponent(grainDensity); grainDensity.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); grainDensity.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); sliders.push_back(std::make_unique<SA>(p.state,"grainDensityNorm",grainDensity));
    grainSync.setComponentID("grainSync"); grainSync.setButtonText("SYNC"); grainSync.setTooltip("Synchronise grain size to tempo"); addChildComponent(grainSync); buttons.push_back(std::make_unique<BA>(p.state,"grainSizeSync",grainSync)); grainSync.onClick=[this]{ if(selectedPage==2) showPage(2); };
    grainStretchFreeze.setComponentID("grainStretchFreeze"); grainStretchFreeze.setButtonText("FREEZE"); grainStretchFreeze.setTooltip("Hold the grain playback position"); addChildComponent(grainStretchFreeze); buttons.push_back(std::make_unique<BA>(p.state,"grainStretchFreeze",grainStretchFreeze));
    stretchTransportLock.setComponentID("stretchTransportLock"); stretchTransportLock.setButtonText("TRANSPORT LOCK"); stretchTransportLock.setTooltip("Align stretch playback to the DAW transport when playing"); addChildComponent(stretchTransportLock); buttons.push_back(std::make_unique<BA>(p.state,"stretchTransportLock",stretchTransportLock));
    pitchScale.addItemList({"Off","Semitones","Major","Natural Minor","Major Pentatonic","Minor Pentatonic"},1); pitchScale.setTooltip("Pitch quantisation relative to the original recording"); addChildComponent(pitchScale); combos.push_back(std::make_unique<CA>(p.state,"pitchScale",pitchScale));
    auto auxiliary=[&](TezSlider& control,const char* id,const char* tip) { addChildComponent(control); control.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); control.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); control.setTooltip(tip); sliders.push_back(std::make_unique<SA>(p.state,id,control)); };
    auxiliary(panSpread,"grainPanSpread","Pan spread per grain"); auxiliary(detuneSpread,"grainDetuneSpread","Detune spread up to half a semitone per grain"); auxiliary(pitchDepth,"pitchDepth","Scales pitch offsets around zero"); auxiliary(stretchSpeedDepth,"stretchSpeedDepth","Scales the duration toward one whole note"); auxiliary(sizeDepth,"grainSizeDepth","Scales grain size"); auxiliary(positionDepth,"grainPositionDepth","Scales position offsets around the centre"); auxiliary(inputDepth,"inputLevelDepth","Scales all input levels"); auxiliary(recordLengthDepth,"recordLengthDepth","Scales record length divisions; Visit stays unchanged"); auxiliary(playLengthDepth,"playLengthDepth","Scales playback length divisions; Full stays unchanged"); auxiliary(fxDepth[0],"fx1Depth","Scales FX 1 cutoffs"); auxiliary(fxDepth[1],"fx2Depth","Scales FX 2 cutoffs");
    for(auto* control:{&pitchDepth,&sizeDepth,&positionDepth,&stretchSpeedDepth,&inputDepth,&recordLengthDepth,&playLengthDepth,&fxDepth[0],&fxDepth[1]}) { control->setComponentID("depth"); control->setSliderStyle(juce::Slider::LinearVertical); control->setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); }
    playCurve.addItemList({"RMS","Cosine","Linear","Switch","Stack"},1); addAndMakeVisible(playCurve); combos.push_back(std::make_unique<CA>(p.state,"playCurve",playCurve));
    maxRecord.addItemList({"5 s","10 s","30 s"},1); addAndMakeVisible(maxRecord); combos.push_back(std::make_unique<CA>(p.state,"maxRecord",maxRecord));
    latch.setButtonText("Latch"); addAndMakeVisible(latch); buttons.push_back(std::make_unique<BA>(p.state,"latch",latch));
    for(int i=0;i<8;++i) { auto n=juce::String(i+1); arm[(size_t)i].setButtonText(n); reverse[(size_t)i].setButtonText(n); arm[(size_t)i].setName("lane"); reverse[(size_t)i].setName("lane"); arm[(size_t)i].setComponentID("record"); addAndMakeVisible(arm[(size_t)i]); addAndMakeVisible(reverse[(size_t)i]); buttons.push_back(std::make_unique<BA>(p.state,"arm"+n,arm[(size_t)i])); buttons.push_back(std::make_unique<BA>(p.state,"reverse"+n,reverse[(size_t)i])); }
    for(auto* pack:{&levels,&secondaryLevels,&thirdLevels}) for(auto& level:*pack) { addAndMakeVisible(level); level.setSliderStyle(juce::Slider::LinearVertical); level.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); }
    for(int pack=0;pack<3;++pack) { auto* controls=pack==0?&levels:pack==1?&secondaryLevels:&thirdLevels; for(auto& control:*controls) control.packGesture=[this,pack](const juce::MouseEvent& e,int phase){handlePackGesture(pack,e,phase);}; }
    for (int i=0;i<8;++i) { auto& menu=inputMenus[(size_t)i]; menu.addItemList({"Main","In 2","In 3","In 4","In 5","In 6","In 7","In 8"},1); menu.setComponentID("inputSource"); menu.setTooltip("Lane input: main or an enabled auxiliary bus"); addChildComponent(menu); combos.push_back(std::make_unique<CA>(p.state,"source"+juce::String(i+1),menu)); }
    addAndMakeVisible(clear); clear.onClick=[&p]{ p.requestClearSelected(); }; clear.setTooltip("Clear the currently selected playback lane");
    const juce::StringArray tabLabels { "INPUTS", "PLAYBACK", "MODULATORS", "EFFECTS" };
    for(int i=0;i<4;++i) { auto& tab=tabs[(size_t)i]; tab.setButtonText(tabLabels[i]); tab.setComponentID("panel"+juce::String(i+1)); tab.setClickingTogglesState(false); tab.onClick=[this,i]{ showPage(i+1); }; addAndMakeVisible(tab); }
    for(auto& type:fxType) { type.addItemList({"Off","Low Pass","High Pass","Band Pass"},1); addChildComponent(type); }
    fxPosition.addItemList({"Pre Xfade","Post Xfade"},1); addChildComponent(fxPosition); combos.push_back(std::make_unique<CA>(p.state,"fxPosition",fxPosition));
    for(auto* bank:{&fxQ,&fxMix}) for(auto& knob:*bank) { addChildComponent(knob); knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); knob.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); }
    modPositionDepth.setComponentID("modPositionDepth"); modPositionDepth.setTooltip("Modulation amount for granular position depth");
    modSelect.addItemList({"M1","M2","M3","M4"},1); modSelect.setSelectedId(1,juce::dontSendNotification); modSelect.onChange=[this]{ selectModulator(); }; modShape.addItemList({"Sine","Triangle","Saw","Square","Sample & Hold","Table","Steps","Envelope"},1); modShape.onChange=[this]{ updateModView(); }; modSource.addItemList({"Main Input","Playback Sum"},1); juce::StringArray divisions; for(auto label:quetz::modulation::masterFxTempoDivisionLabels) divisions.add(label); modDivision.addItemList(divisions,1); modSync.setButtonText("DAW Sync"); modPattern.setButtonText("Edit pattern"); modPattern.onClick=[this]{ updateModView(); };
    for(auto* c:{static_cast<juce::Component*>(&modSelect),static_cast<juce::Component*>(&modShape),static_cast<juce::Component*>(&modDivision),static_cast<juce::Component*>(&modSync)}) addChildComponent(c);
    for(auto* s:{&modRate,&modShapeAmount,&modRecord,&modPlay,&modPositionDepth}) { addChildComponent(*s); s->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s->setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); }
    addChildComponent(modPattern); addChildComponent(modSource); modTrigger.addItemList({"Free","Transport","MIDI Note"},1); modTrigger.onChange=[this]{ updateModView(); }; addChildComponent(modTrigger); modOneShot.setButtonText("One shot"); addChildComponent(modOneShot);; for(auto* s:{&envAttack,&envRelease,&envGain}) { addChildComponent(*s); s->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s->setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); } for(auto& s:modPoints) { addChildComponent(s); s.setSliderStyle(juce::Slider::LinearVertical); s.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); }
    showPage(1);
}
void TezEditor::timerCallback()
{
    if(selectedPage!=1) return;
    const auto available=static_cast<TezProcessor*>(getAudioProcessor())->availableInputBuses.load(std::memory_order_relaxed);
    if(available!=lastAvailableInputs) {
        for(auto& menu:inputMenus) for(int bus=1;bus<8;++bus) menu.setItemEnabled(bus+1,(available & (1u<<bus))!=0);
        lastAvailableInputs=available;
    }
    repaint();
}
void TezEditor::showPage(int which)
{
    endPackGestures(); selectedPage=juce::jlimit(1,4,which); packAttachments.clear(); grainGlobalSizeAttachment.reset(); fxTypeAttachments.clear(); fxControlAttachments.clear();
    const bool mod=selectedPage==3, fx=selectedPage==4, granular=selectedPage==2 && engine.getSelectedId()==2, stretch=selectedPage==2 && engine.getSelectedId()==3, hybrid=selectedPage==2 && engine.getSelectedId()==4; const bool sync=grainSync.getToggleState(); auto& state=static_cast<TezProcessor*>(getAudioProcessor())->state;
    for(int i=0;i<4;++i) { tabs[(size_t)i].setToggleState(i+1==selectedPage,juce::dontSendNotification); tabs[(size_t)i].setColour(juce::TextButton::buttonColourId,i+1==selectedPage?juce::Colour(0xff594638):juce::Colour(0xff191918)); tabs[(size_t)i].setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff594638)); }
    for(int i=0;i<8;++i) {
        auto& first=levels[(size_t)i]; auto& second=secondaryLevels[(size_t)i]; auto& third=thirdLevels[(size_t)i]; third.setComponentID("packC"+juce::String(i+1)); third.setVisible(granular || stretch || hybrid); first.setComponentID("packA"+juce::String(i+1)); second.setComponentID("packB"+juce::String(i+1)); first.setVisible(!mod); second.setVisible(!mod);
        if(!mod) {
            const auto n=juce::String(i+1);
            const auto firstID=selectedPage==1?"level"+n:selectedPage==2?"pitch"+n:"fx1Cut"+n;
            const auto secondID=selectedPage==1?"recordLength"+n:granular?(sync?"grainSize"+n:"grainMs"+n):(stretch || hybrid)?"stretchDivision"+n:selectedPage==2?"playLength"+n:"fx2Cut"+n;
            first.textFromValueFunction=nullptr;
            if(granular && sync) second.textFromValueFunction=[](double value){return juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)juce::jlimit(0,23,(int)std::round(value))]);}; else if(granular) second.textFromValueFunction=[](double value){return juce::String(value,1)+" ms";}; else if(stretch || hybrid) second.textFromValueFunction=[](double value){return juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)juce::jlimit(0,23,(int)std::round(value))]);}; else if(!fx) second.textFromValueFunction=[which](double value){const int choice=juce::jlimit(0,24,(int)std::round(value)); return choice==0?juce::String(which==1?"Visit":"Full"):juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)(choice-1)]);}; else second.textFromValueFunction=nullptr;
            packGestures[0].parameters[(size_t)i]=state.getParameter(firstID); packGestures[1].parameters[(size_t)i]=state.getParameter(secondID); const auto thirdID=(granular || hybrid)?"grainPosition"+n:"playLength"+n; third.textFromValueFunction=stretch?std::function<juce::String(double)>([](double value){const int choice=juce::jlimit(0,24,(int)std::round(value)); return choice==0?juce::String("Full"):juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)(choice-1)]);}):nullptr; packGestures[2].parameters[(size_t)i]=(granular || stretch || hybrid)?state.getParameter(thirdID):nullptr; packAttachments.push_back(std::make_unique<SA>(state,firstID,first)); packAttachments.push_back(std::make_unique<SA>(state,secondID,second)); if(granular || stretch || hybrid) packAttachments.push_back(std::make_unique<SA>(state,thirdID,third));
        }
    }
    for(auto& menu:inputMenus) menu.setVisible(selectedPage==1);
    grainStretchFreeze.setVisible(hybrid); grainGlobalSize.setVisible(hybrid); if(hybrid) { grainGlobalSizeAttachment=std::make_unique<SA>(state,sync?"grainStretchSize":"grainStretchMs",grainGlobalSize); if(sync) grainGlobalSize.textFromValueFunction=[](double value){return juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)juce::jlimit(0,23,(int)std::round(value))]);}; else grainGlobalSize.textFromValueFunction=[](double value){return juce::String(value,1)+" ms";}; }
    stretchTransportLock.setVisible(stretch || hybrid); grainDensity.setVisible(granular || hybrid); grainWindow.setVisible(granular || hybrid); grainMax.setVisible(granular || hybrid); grainSync.setVisible(granular || hybrid); panSpread.setVisible(granular || hybrid); detuneSpread.setVisible(granular || hybrid); sizeDepth.setVisible(granular); positionDepth.setVisible(granular || hybrid); stretchSpeedDepth.setVisible(stretch || hybrid); pitchDepth.setVisible(selectedPage==2); pitchScale.setVisible(selectedPage==2); inputDepth.setVisible(selectedPage==1); recordLengthDepth.setVisible(selectedPage==1); playLengthDepth.setVisible(selectedPage==2 && !granular && !hybrid); for(auto& d:fxDepth) d.setVisible(fx);
    fxPosition.setVisible(fx); for(int i=0;i<2;++i) { fxType[(size_t)i].setVisible(fx); fxQ[(size_t)i].setVisible(fx); fxMix[(size_t)i].setVisible(fx); if(fx) { const auto id="fx"+juce::String(i+1); fxTypeAttachments.push_back(std::make_unique<CA>(state,id+"Type",fxType[(size_t)i])); fxControlAttachments.push_back(std::make_unique<SA>(state,id+"Q",fxQ[(size_t)i])); fxControlAttachments.push_back(std::make_unique<SA>(state,id+"Mix",fxMix[(size_t)i])); } }
    for(auto* c:{static_cast<juce::Component*>(&modSelect),static_cast<juce::Component*>(&modShape),static_cast<juce::Component*>(&modDivision),static_cast<juce::Component*>(&modSync),static_cast<juce::Component*>(&modRate),static_cast<juce::Component*>(&modShapeAmount),static_cast<juce::Component*>(&modRecord),static_cast<juce::Component*>(&modPlay),static_cast<juce::Component*>(&modPositionDepth)}) c->setVisible(mod);
    modPattern.setVisible(mod); if(mod) selectModulator(); updateModView(); resized(); repaint();
}
void TezEditor::endPackGestures()
{
    for(auto& gesture:packGestures) { for(size_t i=0;i<gesture.touched.size();++i) if(gesture.touched[i] && gesture.parameters[i]) gesture.parameters[i]->endChangeGesture(); gesture.touched.fill(false); gesture.active=false; }
}
void TezEditor::handlePackGesture(int pack,const juce::MouseEvent& event,int phase)
{
    auto& gesture=packGestures[(size_t)pack]; auto& controls=pack==0?levels:pack==1?secondaryLevels:thirdLevels;
    if(phase==2) { for(size_t i=0;i<8;++i) if(gesture.touched[i] && gesture.parameters[i]) gesture.parameters[i]->endChangeGesture(); gesture.touched.fill(false); gesture.active=false; return; }
    const auto point=event.getEventRelativeTo(this).position; const auto previous=phase==0?point:gesture.last; gesture.last=point; gesture.active=true;
    const float dx=point.x-previous.x; const float low=juce::jmin(previous.x,point.x), high=juce::jmax(previous.x,point.x);
    for(size_t i=0;i<8;++i) { auto& slider=controls[i]; auto* parameter=gesture.parameters[i]; if(!parameter || !slider.isVisible()) continue; const auto bounds=slider.getBounds().toFloat(); const bool under=point.x>=bounds.getX() && point.x<bounds.getRight(); const float middle=bounds.getCentreX(); const bool crossed=std::abs(dx)>0.001f && middle>=low && middle<=high; if(!under && !crossed) continue; const float t=crossed?juce::jlimit(0.0f,1.0f,(middle-previous.x)/dx):1.0f; const float y=previous.y+(point.y-previous.y)*t; const double proportion=juce::jlimit(0.0,1.0,1.0-(double)(y-bounds.getY()-5.0f)/juce::jmax(1.0,(double)bounds.getHeight()-10.0)); const auto value=(float)slider.proportionOfLengthToValue(proportion); const auto snapped=parameter->getNormalisableRange().snapToLegalValue(value); if(!gesture.touched[i]) { parameter->beginChangeGesture(); gesture.touched[i]=true; } parameter->setValueNotifyingHost(parameter->convertTo0to1(snapped)); }
}
void TezEditor::selectModulator()
{
    modSliders.clear(); modCombos.clear(); modSyncAttachment.reset(); modOneShotAttachment.reset(); auto& s=static_cast<TezProcessor*>(getAudioProcessor())->state; const auto id="mod"+juce::String(modSelect.getSelectedId());
    modCombos.push_back(std::make_unique<CA>(s,id+"Shape",modShape)); modCombos.push_back(std::make_unique<CA>(s,id+"Division",modDivision)); modSyncAttachment=std::make_unique<BA>(s,id+"Sync",modSync); modSliders.push_back(std::make_unique<SA>(s,id+"Rate",modRate)); modSliders.push_back(std::make_unique<SA>(s,id+"ShapeAmount",modShapeAmount)); modSliders.push_back(std::make_unique<SA>(s,id+"Record",modRecord)); modSliders.push_back(std::make_unique<SA>(s,id+"Play",modPlay)); modSliders.push_back(std::make_unique<SA>(s,id+"PositionDepth",modPositionDepth));
    for(int i=0;i<8;++i) modSliders.push_back(std::make_unique<SA>(s,id+"Step"+juce::String(i+1),modPoints[(size_t)i]));
    modCombos.push_back(std::make_unique<CA>(s,id+"Source",modSource)); modCombos.push_back(std::make_unique<CA>(s,id+"Trigger",modTrigger)); modOneShotAttachment=std::make_unique<BA>(s,id+"OneShot",modOneShot); modSliders.push_back(std::make_unique<SA>(s,id+"Attack",envAttack)); modSliders.push_back(std::make_unique<SA>(s,id+"Release",envRelease)); modSliders.push_back(std::make_unique<SA>(s,id+"InputGain",envGain)); updateModView();
}
void TezEditor::updateModView() { const bool mod=selectedPage==3, env=mod && modShape.getSelectedId()==8, pattern=mod && !env && modPattern.getToggleState(); modPattern.setVisible(mod && !env); modSync.setVisible(false); modDivision.setVisible(mod && !env); modTrigger.setVisible(mod && !env); modOneShot.setVisible(mod && !env); modSource.setVisible(env); modRate.setVisible(false); modShapeAmount.setVisible(mod && !env && !pattern); modRecord.setVisible(mod && !pattern); modPlay.setVisible(mod && !pattern); modPositionDepth.setVisible(mod && !pattern); for(auto* s:{&envAttack,&envRelease,&envGain}) s->setVisible(env); for(auto& s:modPoints) s.setVisible(pattern); repaint(); }
void TezEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff090a09)); g.addTransform(juce::AffineTransform::scale(getWidth()/1024.0f,getHeight()/768.0f));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff24211c),512.0f,-200.0f,juce::Colour(0xff090a09),512.0f,600.0f,false)); g.fillAll();
    g.setColour(juce::Colour(0xffe5d9c1)); g.setFont(22); g.drawText("T E Z C A T L I P O C A",25,15,420,40,juce::Justification::centredLeft);
    if(mask.isValid()) { g.setOpacity(0.35f); g.drawImageWithin(mask,400,8,50,52,juce::RectanglePlacement::centred); g.setOpacity(1.0f); }
    if(typeface) g.setFont(juce::Font(juce::FontOptions(typeface).withHeight(13.0f))); else g.setFont(13.0f); g.drawText("RECORD SELECT",200,85,250,28,juce::Justification::centred); g.drawText("PLAYBACK SELECT",575,85,250,28,juce::Justification::centred);
    g.setColour(juce::Colour(0xffa79b87)); g.setFont(12); g.drawText("RECORDER",24,119,130,22,juce::Justification::centredLeft); g.drawText("MAX RECORD",24,258,130,20,juce::Justification::centredLeft); g.drawText("PLAYBACK",864,119,135,22,juce::Justification::centredLeft); g.drawText("INPUT",650,27,48,20,juce::Justification::centredRight); g.drawText("OUTPUT",750,27,52,20,juce::Justification::centredRight); g.drawText("ENGINE",864,145,130,20,juce::Justification::centredLeft); g.drawText("XFADE",864,205,130,20,juce::Justification::centredLeft); g.drawText("MIX",870,27,38,20,juce::Justification::centredRight); if(selectedPage==1 || selectedPage==2) {
        g.setColour(juce::Colour(0xffcdbda5)); g.setFont(12.0f); const bool granular=selectedPage==2 && engine.getSelectedId()==2, stretch=selectedPage==2 && engine.getSelectedId()==3, hybrid=selectedPage==2 && engine.getSelectedId()==4;
        if(granular || stretch || hybrid) {
            g.drawText("PITCH",25,553,200,20,juce::Justification::centredLeft); g.drawText((stretch || hybrid)?"SPEED":"GRAIN SIZE",360,553,200,20,juce::Justification::centredLeft); g.drawText(stretch?"PLAYBACK LENGTH":"POSITION",690,553,200,20,juce::Justification::centredLeft);
            g.setFont(9.0f); for(int x:{302,637,967}) g.drawText("DEPTH",x,690,30,16,juce::Justification::centred);
            g.drawText("SCALE",25,708,90,16,juce::Justification::centredLeft); if(granular) { g.drawText("WINDOW",360,708,80,16,juce::Justification::centredLeft); g.drawText("DENSITY",690,708,52,16,juce::Justification::centredLeft); g.drawText("MAX",755,708,50,16,juce::Justification::centredLeft); g.drawText("PAN",830,708,50,16,juce::Justification::centredLeft); g.drawText("DETUNE",905,708,60,16,juce::Justification::centredLeft); } else if(hybrid) { g.drawText("SIZE",185,708,48,16,juce::Justification::centredLeft); g.drawText("WINDOW",315,708,65,16,juce::Justification::centredLeft); g.drawText("DENSITY",555,708,52,16,juce::Justification::centredLeft); g.drawText("MAX",610,708,45,16,juce::Justification::centredLeft); g.drawText("PAN",680,708,45,16,juce::Justification::centredLeft); g.drawText("DETUNE",745,708,55,16,juce::Justification::centredLeft); }
        } else { g.drawText(selectedPage==1?"INPUT LEVEL":"PITCH",30,553,400,20,juce::Justification::centredLeft); g.drawText(selectedPage==1?"RECORD LENGTH":"PLAYBACK LENGTH",530,553,380,20,juce::Justification::centredLeft); g.setFont(9.0f); g.drawText("DEPTH",470,704,30,16,juce::Justification::centred); g.drawText("DEPTH",970,704,30,16,juce::Justification::centred); if(selectedPage==2) g.drawText("SCALE",30,708,90,16,juce::Justification::centredLeft); }
        g.setFont(10.0f); for(int i=0;i<8;++i) { if(granular || stretch || hybrid) { for(int start:{25,360,690}) g.drawText(juce::String(i+1),start+i*34,690,29,16,juce::Justification::centred); } else { g.drawText(juce::String(i+1),30+i*55,704,45,16,juce::Justification::centred); g.drawText(juce::String(i+1),530+i*55,704,45,16,juce::Justification::centred); } }
    } else if(selectedPage==4) {
        g.setColour(juce::Colour(0xffcdbda5)); g.setFont(12.0f); g.drawText("FX 1",30,553,50,24,juce::Justification::centredLeft); g.drawText("FX 2",530,553,50,24,juce::Justification::centredLeft);
        g.setFont(10.0f); for(int i=0;i<8;++i) { g.drawText(juce::String(i+1),30+i*55,724,45,16,juce::Justification::centred); g.drawText(juce::String(i+1),530+i*55,724,45,16,juce::Justification::centred); } g.drawText("Q",280,563,35,15,juce::Justification::centred); g.drawText("MIX",350,563,35,15,juce::Justification::centred); g.drawText("DEPTH",470,724,30,16,juce::Justification::centred); g.drawText("DEPTH",970,724,30,16,juce::Justification::centred); g.drawText("Q",780,563,35,15,juce::Justification::centred); g.drawText("MIX",850,563,35,15,juce::Justification::centred);
    } else if(selectedPage==3 && !modPattern.getToggleState()) { g.drawText("TO RECORD",495,620,120,20,juce::Justification::centred); g.drawText("TO PLAYBACK",705,620,120,20,juce::Justification::centred); g.drawText("POSITION DEPTH",875,620,135,20,juce::Justification::centred); if(modShape.getSelectedId()==8) { g.drawText("ATTACK ms",30,620,95,20,juce::Justification::centred); g.drawText("RELEASE ms",175,620,95,20,juce::Justification::centred); g.drawText("INPUT dB",320,620,95,20,juce::Justification::centred); } else g.drawText("SHAPE",285,620,120,20,juce::Justification::centred); }
    g.setColour(juce::Colour(0xff696155)); g.drawHorizontalLine(69,25,999); g.drawHorizontalLine(503,25,999); g.drawEllipse(210,150,230,230,1.0f); g.drawEllipse(585,150,230,230,1.0f);
}
void TezEditor::resized()
{
    auto sx=getWidth()/1024.0f, sy=getHeight()/768.0f; auto rect=[&](int x,int y,int w,int h){return juce::Rectangle<int>(juce::roundToInt(x*sx),juce::roundToInt(y*sy),juce::roundToInt(w*sx),juce::roundToInt(h*sy));};
    record.setBounds(rect(260,200,130,130)); play.setBounds(rect(635,200,130,130)); input.setBounds(rect(700,13,48,48)); output.setBounds(rect(805,13,48,48)); mix.setBounds(rect(910,13,48,48)); mode.setBounds(rect(24,150,130,30)); transition.setBounds(rect(24,190,130,30)); latch.setBounds(rect(24,225,130,27)); maxRecord.setBounds(rect(24,280,130,30)); engine.setBounds(rect(864,168,135,30)); playCurve.setBounds(rect(864,228,135,30)); clear.setBounds(rect(864,275,135,32));
    const bool hybridPage=selectedPage==2 && engine.getSelectedId()==4; grainGlobalSize.setBounds(rect(185,725,38,36)); grainDensity.setBounds(hybridPage?rect(555,725,36,36):rect(690,725,36,36)); grainMax.setBounds(hybridPage?rect(610,728,55,26):rect(755,728,60,26)); panSpread.setBounds(hybridPage?rect(680,725,36,36):rect(830,725,36,36)); detuneSpread.setBounds(hybridPage?rect(745,725,36,36):rect(905,725,36,36));
    grainStretchFreeze.setBounds(rect(790,727,75,27)); stretchTransportLock.setBounds(hybridPage?rect(870,727,145,27):rect(360,727,165,27)); grainWindow.setBounds(hybridPage?rect(315,728,105,26):rect(360,728,105,26)); grainSync.setBounds(hybridPage?rect(230,727,80,27):rect(480,727,80,27)); pitchScale.setBounds(rect(selectedPage==2 && engine.getSelectedId()!=1?25:30,728,150,26));
    const bool granularPage=selectedPage==2 && engine.getSelectedId()!=1; const bool stretchPage=selectedPage==2 && engine.getSelectedId()==3;
    pitchDepth.setBounds(granularPage?rect(307,588,22,95):rect(475,578,22,120)); sizeDepth.setBounds(rect(642,588,22,95)); stretchSpeedDepth.setBounds(rect(642,588,22,95)); positionDepth.setBounds(rect(972,588,22,95)); inputDepth.setBounds(rect(475,578,22,120)); recordLengthDepth.setBounds(rect(975,578,22,120)); playLengthDepth.setBounds(stretchPage?rect(972,588,22,95):rect(975,578,22,120)); fxDepth[0].setBounds(rect(475,625,22,95)); fxDepth[1].setBounds(rect(975,625,22,95));
    for(int i=0;i<4;++i) tabs[(size_t)i].setBounds(rect(25+i*160,510,150,32));
    fxPosition.setBounds(rect(815,512,175,28));
    for(int i=0;i<2;++i) { const int x=i*500; fxType[(size_t)i].setBounds(rect(80+x,550,160,28)); fxQ[(size_t)i].setBounds(rect(275+x,578,45,45)); fxMix[(size_t)i].setBounds(rect(345+x,578,45,45)); }
    modSelect.setBounds(rect(25,557,100,30)); modShape.setBounds(rect(150,557,155,30)); modTrigger.setBounds(rect(330,557,145,30)); modDivision.setBounds(rect(500,557,130,30)); modOneShot.setBounds(rect(660,557,120,30)); modPattern.setBounds(rect(810,557,140,30));
    modRate.setBounds(rect(95,642,80,90)); modShapeAmount.setBounds(rect(305,642,80,90)); modRecord.setBounds(rect(515,642,80,90)); modPlay.setBounds(rect(725,642,80,90)); modPositionDepth.setBounds(rect(902,642,80,90)); for(int i=0;i<8;++i) modPoints[(size_t)i].setBounds(rect(60+i*115,622,45,115));
    modSource.setBounds(rect(500,557,180,30)); envAttack.setBounds(rect(40,642,75,90)); envRelease.setBounds(rect(185,642,75,90)); envGain.setBounds(rect(330,642,75,90));
    for(int i=0;i<8;++i) { float a=juce::MathConstants<float>::pi*(1.25f+1.5f*(static_cast<float>(i)+0.5f)/8.0f); int x=juce::roundToInt(std::sin(a)*115),y=juce::roundToInt(-std::cos(a)*115); arm[(size_t)i].setBounds(rect(304+x,244+y,42,42)); reverse[(size_t)i].setBounds(rect(679+x,244+y,42,42));
        const bool fx=selectedPage==4, granular=selectedPage==2 && engine.getSelectedId()!=1; levels[(size_t)i].setBounds(granular?rect(25+i*34,588,29,95):rect(30+i*55,fx?625:578,45,fx?95:120)); secondaryLevels[(size_t)i].setBounds(granular?rect(360+i*34,588,29,95):rect(530+i*55,fx?625:578,45,fx?95:120)); thirdLevels[(size_t)i].setBounds(rect(690+i*34,588,29,95)); inputMenus[(size_t)i].setBounds(rect(27+i*55,724,51,26)); }

}
