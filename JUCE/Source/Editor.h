#pragma once
#include "Processor.h"
juce::Colour tezThemeColour(int theme,juce::uint32 colour);
inline int tezComponentTheme(TezProcessor* p) { return p?(int)p->state.getRawParameterValue("uiTheme")->load():3; }
class TezSlider : public juce::Slider
{
public:
    void mouseEnter(const juce::MouseEvent& e) override { juce::Slider::mouseEnter(e); repaint(); }
    void mouseExit(const juce::MouseEvent& e) override { juce::Slider::mouseExit(e); repaint(); }
    std::function<void(const juce::MouseEvent&,int)> packGesture;
    std::function<double(double)> snapControl;
    std::function<double(double)> effectiveValue;
    std::function<double(double,double)> effectiveValueWithDepth;
    std::function<double()> visualMinimum, visualMaximum;
    double proportionOfLengthToValue(double p) override { if(visualMinimum) return visualMinimum()+((visualMaximum?visualMaximum():getMaximum())-visualMinimum())*p; return juce::Slider::proportionOfLengthToValue(p); }
    double valueToProportionOfLength(double v) override { if(visualMinimum) { const auto lo=visualMinimum(); const auto hi=visualMaximum?visualMaximum():getMaximum(); return std::abs(hi-lo)>1.0e-9?juce::jlimit(0.0,1.0,(v-lo)/(hi-lo)):0.0; } return juce::Slider::valueToProportionOfLength(v); }
    TezSlider* depthIndicator=nullptr;
    juce::String displayedText(double value) { return getTextFromValue(effectiveValue?effectiveValue(value):value); }
    juce::String modulationTarget;
    std::function<void(const juce::String&)> showModulationMenu;
    const std::atomic<float>* modulationPosition=nullptr;
    bool popupGesture=false;
    bool showValueOnHover = true;
    double snapValue(double value, DragMode) override { return snapControl ? snapControl(value) : value; }
    void mouseDown(const juce::MouseEvent& e) override { popupGesture=e.mods.isPopupMenu() && showModulationMenu && modulationTarget.isNotEmpty(); if(popupGesture) showModulationMenu(modulationTarget); else if(packGesture) packGesture(e,0); else juce::Slider::mouseDown(e); repaint(); }
    void mouseDrag(const juce::MouseEvent& e) override { if(popupGesture) return; if(packGesture) packGesture(e,1); else juce::Slider::mouseDrag(e); repaint(); }
    void mouseUp(const juce::MouseEvent& e) override { if(popupGesture) { popupGesture=false; return; } if(packGesture) packGesture(e,2); else juce::Slider::mouseUp(e); repaint(); }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override { if(onDragStart) onDragStart(); juce::Slider::mouseWheelMove(e,wheel); if(onDragEnd) onDragEnd(); }
    void paintOverChildren(juce::Graphics&) override;
};
class TezLaneButton : public juce::ToggleButton {
public:
    const std::array<std::atomic<float>,64>* samples=nullptr;
    const std::atomic<unsigned>* cursor=nullptr;
    const std::atomic<bool>* scopeActive=nullptr;
    void paintOverChildren(juce::Graphics& g) override {
        if(!samples || !cursor || (scopeActive && !scopeActive->load(std::memory_order_relaxed))) return;
        const auto bounds=getLocalBounds().toFloat(); const float width=bounds.getWidth()*0.72f, left=bounds.getCentreX()-width*0.5f, mid=bounds.getHeight()*0.68f, amplitude=bounds.getHeight()*0.20f;
        const unsigned end=cursor->load(std::memory_order_relaxed); float peak=0.03f; for(unsigned i=0;i<32;++i) peak=juce::jmax(peak,std::abs((*samples)[(end-32u+i)%64u].load(std::memory_order_relaxed))); juce::Path path;
        for(unsigned i=0;i<32;++i) { float x=left+width*(float)i/31.0f; float v=(*samples)[(end-32u+i)%64u].load(std::memory_order_relaxed); float y=mid-juce::jlimit(-1.0f,1.0f,v/peak)*amplitude; if(i==0) path.startNewSubPath(x,y); else path.lineTo(x,y); }
        g.setColour(juce::Colour((juce::uint32)(int)getProperties().getWithDefault("scopeColour",(int)0xffffc983))); g.strokePath(path,juce::PathStrokeType(1.35f));
    }
};
class TezSourceMenu : public juce::ComboBox {
public:
    TezProcessor* processor=nullptr;
    void showPopup() override {
        juce::PopupMenu menu, inputs, playback; menu.setLookAndFeel(&getLookAndFeel());
        const unsigned available=processor?processor->availableInputBuses.load(std::memory_order_relaxed):1u;
        for(int i=0;i<8;++i) { const int id=i==0?1:i+2; inputs.addItem(id,"Input "+juce::String(i+1),(available & (1u<<(unsigned)i))!=0,getSelectedId()==id); }
        playback.addItem(2,"Follow Selector",true,getSelectedId()==2);
        for(int i=0;i<8;++i) { const int id=i+10; playback.addItem(id,"Playback "+juce::String(i+1),true,getSelectedId()==id); }
        menu.addSubMenu("Inputs",inputs); menu.addSubMenu("Playback",playback);
        if(getSelectedId()==18) menu.addItem(18,"Legacy Playback Sum",true,true);
        juce::Component::SafePointer<TezSourceMenu> safe(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withMinimumWidth(240).withStandardItemHeight(32).withMaximumNumColumns(1).withTargetComponent(this),[safe](int id){ if(!safe) return; safe->hidePopup(); if(id>0) safe->setSelectedId(id,juce::sendNotificationSync); });
    }
};
// In standalone the compact field shows channel numbers, while the popup
// exposes the selected device's full channel names and mono/stereo choices.
class TezInputMenu : public juce::ComboBox {
public:
    TezProcessor* processor=nullptr; int lane=0; bool standalone=false;
    void refreshStandalone() {
        if(!standalone || !processor) return; juce::StringArray names; juce::BigInteger active; processor->getStandaloneDeviceInputs(names,active);
        clear(juce::dontSendNotification); int firstMono=-1, firstPair=-1;
        for(int i=0;i<names.size();++i) { const int id=2*i+1; addItem(juce::String(i+1),id); setItemEnabled(id,active[i]); if(active[i] && firstMono<0) firstMono=2*i; }
        for(int i=0;i+1<names.size();i+=2) { const int id=2*i+2; addItem(juce::String(i+1)+"/"+juce::String(i+2),id); const bool enabled=active[i] && active[i+1]; setItemEnabled(id,enabled); if(enabled && firstPair<0) firstPair=2*i+1; }
        int selected=processor->standaloneSources[(size_t)lane].load(std::memory_order_relaxed); if(selected<0) { selected=firstPair>=0?firstPair:firstMono; if(selected>=0) processor->standaloneSources[(size_t)lane].store(selected,std::memory_order_relaxed); }
        if(selected>=0) { if(indexOfItemId(selected+1)<0) { addItem("-",selected+1); setItemEnabled(selected+1,false); } setSelectedId(selected+1,juce::dontSendNotification); }
    }
    void showPopup() override {
        if(!standalone || !processor) { juce::ComboBox::showPopup(); return; }
        juce::StringArray names; juce::BigInteger active; processor->getStandaloneDeviceInputs(names,active);
        juce::PopupMenu menu,mono,stereo; menu.setLookAndFeel(&getLookAndFeel());
        for(int i=0;i<names.size();++i) { const int id=2*i+1; mono.addItem(id,juce::String(i+1)+"  "+names[i],active[i],getSelectedId()==id); }
        for(int i=0;i+1<names.size();i+=2) { const int id=2*i+2; stereo.addItem(id,juce::String(i+1)+" / "+juce::String(i+2)+"  "+names[i]+" / "+names[i+1],active[i] && active[i+1],getSelectedId()==id); }
        menu.addSubMenu("Mono",mono); menu.addSubMenu("Stereo",stereo); juce::Component::SafePointer<TezInputMenu> safe(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withMinimumWidth(240).withStandardItemHeight(32).withMaximumNumColumns(1).withTargetComponent(this),[safe](int id){ if(!safe) return; safe->hidePopup(); if(id>0) safe->setSelectedId(id,juce::sendNotificationSync); });
    }
};
class TezModScope : public juce::Component {
public:
    TezProcessor* processor=nullptr;
    int modulator=0;
    void paint(juce::Graphics& g) override {
        g.fillAll(tezThemeColour(tezComponentTheme(processor),0xff111110));
        auto bounds=getLocalBounds().toFloat().reduced(5.0f);
        g.setColour(tezThemeColour(tezComponentTheme(processor),0xff61594e)); g.drawRect(bounds,1.0f);
        g.setColour(tezThemeColour(tezComponentTheme(processor),0xff38332d)); g.drawHorizontalLine((int)bounds.getCentreY(),bounds.getX(),bounds.getRight());
        if(!processor) return;
        const auto end=processor->modDisplayWrite[(size_t)juce::jlimit(0,3,modulator)].load(std::memory_order_relaxed);
        juce::Path line;
        for(unsigned i=0;i<256;++i) { const float sample=processor->modDisplaySamples[(size_t)juce::jlimit(0,3,modulator)][(end+i)%256u].load(std::memory_order_relaxed); const float x=bounds.getX()+bounds.getWidth()*(float)i/255.0f; const float y=bounds.getCentreY()-juce::jlimit(-1.0f,1.0f,sample)*bounds.getHeight()*0.46f; if(i==0) line.startNewSubPath(x,y); else line.lineTo(x,y); }
        g.setColour(tezThemeColour(tezComponentTheme(processor),0xffffc983)); g.strokePath(line,juce::PathStrokeType(1.4f));
    }
};
class TezPatternGraph : public juce::Component, public juce::SettableTooltipClient {
public:
    TezProcessor* processor=nullptr;
    int modulator=0, count=2;
    bool sequence=false;
    std::array<juce::RangedAudioParameter*,16> parameters {}, xParameters {}, curves {};
    bool dragging=false, rightGesture=false, curveDragging=false; int dragIndex=-1, curveIndex=-1; float curveStart=0.0f;
    ~TezPatternGraph() override { finish(); }
    void configure(int mod,bool steps,int size) {
        if(modulator==mod && sequence==steps && count==size && parameters[0]) return;
        finish(); modulator=mod; sequence=steps; count=juce::jlimit(1,16,size); parameters.fill(nullptr); xParameters.fill(nullptr); curves.fill(nullptr);
        if(processor) for(int i=0;i<16;++i) { const auto id="mod"+juce::String(modulator+1); const auto n=juce::String(i+1); parameters[(size_t)i]=processor->state.getParameter(id+(sequence?"Sequence":"TableY")+n); if(!sequence) { xParameters[(size_t)i]=processor->state.getParameter(id+"TableX"+n); curves[(size_t)i]=processor->state.getParameter(id+"TableCurve"+n); } } repaint();
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(tezThemeColour(tezComponentTheme(processor),0xff111110)); auto r=getLocalBounds().toFloat().reduced(6.0f);
        g.setColour(tezThemeColour(tezComponentTheme(processor),0xff61594e)); g.drawRect(r,1.0f); g.setColour(tezThemeColour(tezComponentTheme(processor),0xff38332d)); g.drawHorizontalLine((int)r.getCentreY(),r.getX(),r.getRight());
        g.setColour(tezThemeColour(tezComponentTheme(processor),0xffd9a471));
        if(sequence) { for(int i=0;i<count;++i) if(auto* p=parameters[(size_t)i]) { const float width=r.getWidth()/(float)count, y=r.getBottom()-p->getValue()*r.getHeight(); g.fillRect(r.getX()+width*(float)i+2.0f,y,juce::jmax(1.0f,width-4.0f),r.getBottom()-y); } }
        else { std::array<quetz::modulation::CurveNode,16> nodes{}; for(int i=0;i<count;++i) { nodes[(size_t)i]={xParameters[(size_t)i]->getValue(),parameters[(size_t)i]->getValue(),curves[(size_t)i]->convertFrom0to1(curves[(size_t)i]->getValue())}; } quetz::modulation::CurveTable table; if(table.setNodes(std::span<const quetz::modulation::CurveNode>(nodes.data(),(size_t)count))) { juce::Path line; for(int n=0;n<=256;++n) { const float phase=(float)n/256.0f, x=r.getX()+r.getWidth()*phase, y=r.getBottom()-table.valueAt(phase)*r.getHeight(); if(n==0) line.startNewSubPath(x,y); else line.lineTo(x,y); } g.strokePath(line,juce::PathStrokeType(1.5f)); for(int i=0;i<count-1;++i) if(std::abs(nodes[(size_t)i].y-nodes[(size_t)(i+1)].y)<1.0e-6f) { const float y=r.getBottom()-r.getHeight()*nodes[(size_t)i].y; g.drawLine(r.getX()+r.getWidth()*nodes[(size_t)i].x,y,r.getX()+r.getWidth()*nodes[(size_t)(i+1)].x,y,1.5f); } } for(int i=0;i<count;++i) { const float x=r.getX()+r.getWidth()*nodes[(size_t)i].x, y=r.getBottom()-r.getHeight()*nodes[(size_t)i].y; g.fillEllipse(x-3.5f,y-3.5f,7.0f,7.0f); } if(dragging && dragIndex>=0 && dragIndex<count) { const auto& node=nodes[(size_t)dragIndex]; const float x=r.getX()+r.getWidth()*node.x, y=r.getBottom()-r.getHeight()*node.y; auto bubble=juce::Rectangle<float>(juce::jlimit(r.getX(),juce::jmax(r.getX(),r.getRight()-112.0f),x+8.0f),juce::jlimit(r.getY(),juce::jmax(r.getY(),r.getBottom()-22.0f),y-25.0f),112.0f,22.0f); g.setColour(tezThemeColour(tezComponentTheme(processor),0xff24211c)); g.fillRoundedRectangle(bubble,3.0f); g.setColour(tezThemeColour(tezComponentTheme(processor),0xffeee2cf)); g.setFont(11.0f); g.drawText("X "+juce::String(node.x,3)+"  Y "+juce::String(node.y,3),bubble,juce::Justification::centred); } }
        if(processor) { const float x=r.getX()+r.getWidth()*juce::jlimit(0.0f,1.0f,processor->modPhase[(size_t)modulator].load(std::memory_order_relaxed)); g.setColour(tezThemeColour(tezComponentTheme(processor),0xff7cc7bc).withAlpha(0.8f)); g.drawVerticalLine((int)x,r.getY(),r.getBottom()); }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        finish(); dragging=false; rightGesture=e.mods.isPopupMenu(); curveDragging=false; dragIndex=-1; curveIndex=-1;
        if(sequence) { if(!rightGesture) { dragging=true; update(e); } return; }
        const int near=nearestNode(e.position);
        if(rightGesture) { curveIndex=segmentAt(e.position.x); if(curveIndex>=0) curveStart=curves[(size_t)curveIndex]->convertFrom0to1(curves[(size_t)curveIndex]->getValue()); return; }
        if(e.getNumberOfClicks()>1) return;
        dragIndex=near>=0?near:insertNode(e.position); if(dragIndex>=0) { dragging=true; update(e); }
    }
    void mouseDoubleClick(const juce::MouseEvent& e) override { if(!sequence) { dragging=false; finish(); removeNode(nearestNode(e.position)); } }
    void mouseDrag(const juce::MouseEvent& e) override {
        if(rightGesture && !sequence && curveIndex>=0 && e.getDistanceFromDragStart()>2) { auto* p=curves[(size_t)curveIndex]; if(!curveDragging) { p->beginChangeGesture(); curveDragging=true; } const float delta=(float)e.getDistanceFromDragStartY()/juce::jmax(1.0f,(float)getHeight()); p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(-1.0f,1.0f,curveStart-delta*3.0f))); repaint(); }
        else if(dragging) update(e);
    }
    void mouseUp(const juce::MouseEvent& e) override { if(rightGesture && !curveDragging && !sequence) removeNode(nearestNode(e.position)); dragging=false; rightGesture=false; finish(); }
private:
    int nearestNode(juce::Point<float> position) const { const auto r=getLocalBounds().toFloat().reduced(6.0f); for(int i=0;i<count;++i) { const auto point=juce::Point<float>(r.getX()+r.getWidth()*xParameters[(size_t)i]->getValue(),r.getBottom()-r.getHeight()*parameters[(size_t)i]->getValue()); if(point.getDistanceFrom(position)<12.0f) return i; } return -1; }
    int segmentAt(float x) const { const auto r=getLocalBounds().toFloat().reduced(6.0f); const float phase=juce::jlimit(0.0f,1.0f,(x-r.getX())/juce::jmax(1.0f,r.getWidth())); for(int i=0;i<count-1;++i) if(phase>=xParameters[(size_t)i]->getValue() && phase<=xParameters[(size_t)(i+1)]->getValue()) return i; return -1; }
    void update(const juce::MouseEvent& e) { auto r=getLocalBounds().toFloat().reduced(6.0f); const float x=juce::jlimit(0.0f,1.0f,(e.position.x-r.getX())/juce::jmax(1.0f,r.getWidth())); const int index=sequence?juce::jlimit(0,count-1,(int)(x*(float)count)):dragIndex; if(index<0 || index>=count) return; auto* p=parameters[(size_t)index]; if(!p) return; if(!touched[(size_t)index]) { p->beginChangeGesture(); if(!sequence && index>0 && index<count-1) xParameters[(size_t)index]->beginChangeGesture(); touched[(size_t)index]=true; } if(!sequence && index>0 && index<count-1) { const float lo=xParameters[(size_t)(index-1)]->getValue()+0.001f,hi=xParameters[(size_t)(index+1)]->getValue()-0.001f; if(lo<=hi) xParameters[(size_t)index]->setValueNotifyingHost(juce::jlimit(lo,hi,x)); } p->setValueNotifyingHost(juce::jlimit(0.0f,1.0f,(r.getBottom()-e.position.y)/juce::jmax(1.0f,r.getHeight()))); repaint(); }
    std::array<bool,16> touched{};
    void finish() { for(size_t i=0;i<touched.size();++i) if(touched[i]) { if(parameters[i]) parameters[i]->endChangeGesture(); if(!sequence && i>0 && i<(size_t)(count-1) && xParameters[i]) xParameters[i]->endChangeGesture(); touched[i]=false; } if(curveDragging && curveIndex>=0 && curves[(size_t)curveIndex]) curves[(size_t)curveIndex]->endChangeGesture(); curveDragging=false; }
    static void setParameter(juce::RangedAudioParameter* p,float value) { if(!p) return; p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(value)); p->endChangeGesture(); }
    void setNodeCount(int size) { auto* p=processor->state.getParameter("mod"+juce::String(modulator+1)+"TableCount"); setParameter(p,(float)size); count=size; repaint(); }
    int insertNode(juce::Point<float> position) { if(!processor || count>=16) return -1; auto r=getLocalBounds().toFloat().reduced(6.0f); const float x=juce::jlimit(0.001f,0.999f,(position.x-r.getX())/juce::jmax(1.0f,r.getWidth())); const float y=juce::jlimit(0.0f,1.0f,(r.getBottom()-position.y)/juce::jmax(1.0f,r.getHeight())); int index=1; while(index<count && xParameters[(size_t)index]->getValue()<x) ++index; if(index>=count || x-xParameters[(size_t)(index-1)]->getValue()<0.001f || xParameters[(size_t)index]->getValue()-x<0.001f) return -1; for(int i=count;i>index;--i) { setParameter(xParameters[(size_t)i],xParameters[(size_t)(i-1)]->getValue()); setParameter(parameters[(size_t)i],parameters[(size_t)(i-1)]->getValue()); setParameter(curves[(size_t)i],curves[(size_t)(i-1)]->convertFrom0to1(curves[(size_t)(i-1)]->getValue())); } setParameter(xParameters[(size_t)index],x); setParameter(parameters[(size_t)index],y); setParameter(curves[(size_t)index],0.0f); setNodeCount(count+1); return index; }
    void removeNode(int index) { if(!processor || index<=0 || index>=count-1) return; finish(); for(int i=index;i<count-1;++i) { setParameter(xParameters[(size_t)i],xParameters[(size_t)(i+1)]->getValue()); setParameter(parameters[(size_t)i],parameters[(size_t)(i+1)]->getValue()); setParameter(curves[(size_t)i],curves[(size_t)(i+1)]->convertFrom0to1(curves[(size_t)(i+1)]->getValue())); } setNodeCount(count-1); }
};
class TezIconButton : public juce::TextButton {
public:
    void setSvg(const void* data,size_t size) { icon=juce::Drawable::createFromImageData(data,size); if(icon) { icon->replaceColour(juce::Colours::black,juce::Colour(0xffded1b9)); icon->replaceColour(juce::Colour(0xff363a44),juce::Colour(0xffded1b9)); } }
    void setIconColour(juce::Colour colour) { if(icon) icon->replaceColour(iconColour,colour); iconColour=colour; repaint(); }
    void paintButton(juce::Graphics& g,bool over,bool down) override { if(over || down) { g.setColour(juce::Colour(0xff302b25)); g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(2),3); } if(icon) icon->drawWithin(g,getLocalBounds().toFloat().reduced(6),juce::RectanglePlacement::centred,1.0f); }
private:
    std::unique_ptr<juce::Drawable> icon;
    juce::Colour iconColour{0xffded1b9};
};
class TezPolarityButton : public juce::ToggleButton {
public:
    void paintButton(juce::Graphics& g,bool over,bool) override { const auto r=getLocalBounds().toFloat().reduced(6); if(over) { g.setColour(juce::Colour(0xff302b25)); g.fillRoundedRectangle(r.expanded(3),3); } g.setColour(juce::Colour((juce::uint32)(int)getProperties().getWithDefault("themeAccent",(int)0xffd5a36e))); const float cy=r.getCentreY(), left=r.getX()+3, right=r.getRight()-3; g.drawLine(left,cy,right,cy,1.6f); g.drawLine(right-5,cy-4,right,cy,1.6f); g.drawLine(right-5,cy+4,right,cy,1.6f); if(getToggleState()) { g.drawLine(left+5,cy-4,left,cy,1.6f); g.drawLine(left+5,cy+4,left,cy,1.6f); } }
};
class TezRouteRow : public juce::Component {
public:
    juce::Label target;
    TezSlider depth;
    TezPolarityButton polarity;
    TezIconButton remove;
    TezRouteRow() { addAndMakeVisible(target); addAndMakeVisible(depth); addAndMakeVisible(polarity); addAndMakeVisible(remove); depth.setSliderStyle(juce::Slider::LinearHorizontal); depth.setTextBoxStyle(juce::Slider::TextBoxRight,false,120,20); depth.setNumDecimalPlacesToDisplay(2); depth.showValueOnHover=false; depth.setColour(juce::Slider::thumbColourId,juce::Colour(0xffd5a36e)); depth.setColour(juce::Slider::trackColourId,juce::Colour(0xff8d6d51)); polarity.setButtonText("BI"); polarity.setTooltip("Bipolar when checked; unipolar when unchecked"); remove.setTooltip("Remove modulation route"); }
    void resized() override { auto r=getLocalBounds().reduced(2); remove.setBounds(r.removeFromRight(26)); polarity.setBounds(r.removeFromRight(42)); depth.setBounds(r.removeFromRight(190)); target.setBounds(r); }
};
class TezLook : public juce::LookAndFeel_V4
{
public:
    TezLook();
    int theme=0;
    bool largeText=false;
    void setTheme(int);
    juce::Colour themed(juce::uint32) const;
    juce::Font uiFont(float size, bool title=false) const;
    void drawComboBox(juce::Graphics&,int,int,bool,int,int,int,int,juce::ComboBox&) override;
    void drawComboBoxTextWhenNothingSelected(juce::Graphics&,juce::ComboBox&,juce::Label&) override;
    void drawButtonBackground(juce::Graphics&,juce::Button&,const juce::Colour&,bool,bool) override;
    void drawButtonText(juce::Graphics&,juce::TextButton&,bool,bool) override;
    void positionComboBoxText(juce::ComboBox&,juce::Label&) override;
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawLinearSlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider::SliderStyle,juce::Slider&) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground(juce::Graphics&,int,int) override;
    void drawPopupMenuItem(juce::Graphics&,const juce::Rectangle<int>&,bool,bool,bool,bool,bool,const juce::String&,const juce::String&,const juce::Drawable*,const juce::Colour*) override;
    void getIdealPopupMenuItemSize(const juce::String&,bool,int,int&,int&) override;
    juce::PopupMenu::Options getOptionsForComboBoxPopupMenu(juce::ComboBox&,juce::Label&) override;
    void drawAlertBox(juce::Graphics&,juce::AlertWindow&,const juce::Rectangle<int>&,juce::TextLayout&) override;
    juce::Font getAlertWindowTitleFont() override;
    juce::Font getAlertWindowMessageFont() override;
    juce::Font getAlertWindowFont() override;
private:
    std::array<std::unique_ptr<juce::Drawable>,7> toggleIcons;
};
struct TezSettingsMenu
{
    static juce::PopupMenu create(TezProcessor&);
    static void toggle(TezProcessor&, int);
};
struct TezPresetFile
{
    static bool save(TezProcessor&, const juce::File&);
};
class TezEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TezEditor(TezProcessor&);
    ~TezEditor() override { if(saveDialog) { saveDialog->setLookAndFeel(nullptr); saveDialog->exitModalState(0); } endPackGestures(); endGlobalSizeGesture(); setLookAndFeel(nullptr); }
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    TezLook look;
    juce::Image mask;
    int appliedTheme=-1;
    juce::ComboBox presetMenu, overlayFxPosition;
    juce::TextButton settingsButton {"SETTINGS"}, presetSave {"SAVE"};
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;
    juce::Component::SafePointer<juce::AlertWindow> saveDialog;
    juce::Array<juce::File> presetFiles;
    juce::File currentPreset;
    juce::File presetDirectory() const;
    void refreshPresets(const juce::File& selected = {});
    void showSettingsMenu();
    void showSavePresetDialog();
    void saveNamedPreset(const juce::String& name);
    void deleteCurrentPreset();
    juce::Typeface::Ptr typeface;
    TezSlider record, play, mix, input, output;
    juce::ComboBox mode, transition, playCurve, fxPosition, maxRecord, levelsPack, engine, grainWindow, grainMax, pitchScale, scrubQuality, grainPack;
    TezSlider grainGlobalSize, liveFeedback, tapeDirt, tapeQuality, tapeFeedback, tapeDivisionDepth, tapeDriftDepth, grainDensity, panSpread, detuneSpread, lanePanSpread, laneDetuneSpread, pitchDepth, pitchMinimum, tapeDivisionMinimum, sizeDepth, positionDepth, stretchSpeedDepth, inputDepth, laneOutputDepth, recordLengthDepth, playLengthDepth;
    std::array<TezSlider,2> fxDepth;
    juce::ToggleButton fixedTake, tapeLag, grainSync, grainStretchFreeze, stretchFreeze, scrubSwitch, scanSwitch, tapeSync;
    std::array<juce::ComboBox,2> fxType, fxPack;
    std::array<juce::ToggleButton,2> fxDelaySync;
    std::array<int,2> lastShownFxSync { -1,-1 }, lastShownFxPack { -1,-1 };
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> fxButtonAttachments;
    std::array<TezSlider,2> fxQ, fxMix, fxExtra, fxTone, fxSpread;
    juce::TextButton clockPlay, clockReset, clockMetronome;
    juce::Slider clockBpm;
    std::array<juce::TextButton,4> tabs;
    std::array<int,2> lastShownFxType { -1, -1 };
    int selectedPage = 1, lastShownEngine = -1, lastShownRecordMode = -1, lastShownLiveKind = -1; bool engineMenuLive = false; bool lastShownTapeSync = false, globalSizeDragging = false, globalSizeSync = false;
    juce::ComboBox modSelect, modMode, modShape, modDivision, modTrigger;
    TezSlider modStepCount;
    juce::TextButton previousMod { "<" }, nextMod { ">" };
    juce::TextButton previousPlayback { "<" }, nextPlayback { ">" };
    int playbackPackOffset=0, levelsPackOffset=0;
    juce::StringArray currentPacks;
    TezSourceMenu modSource;
    TezModScope modScope;
    TezPatternGraph modGraph;
    juce::Viewport routeViewport;
    juce::Component routeContent;
    std::array<TezRouteRow,8> routeRows;
    juce::TextButton addRouteButton { "+ ADD ROUTE" };
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> routeDepthAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> routePolarityAttachments;
    void updateRouteLayout();
    void showModAssignment(const juce::String&,juce::Component*);
    using SecondaryItem = std::pair<juce::Component*,juce::String>;
    std::vector<SecondaryItem> playbackSecondary();
    std::vector<SecondaryItem> levelsSecondary();
    std::vector<SecondaryItem> effectSecondary(int);
    std::vector<SecondaryItem> modulationSecondary();
    std::vector<int> secondaryWidths(const std::vector<SecondaryItem>&,int);
    TezSlider modRate, modShapeAmount, modRecord, modPlay, modPositionDepth;
    TezSlider envAttack, envRelease, envGain;
    juce::ToggleButton modSync;
    juce::ToggleButton modPattern;
    juce::ToggleButton modOneShot;
    std::array<TezSlider,16> modPoints;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> modPointAttachments;
    int boundPointMod=0, boundPointShape=0;
    void bindModPoints();
    juce::ToggleButton latch, playbackRetrigger;
    std::array<TezLaneButton,8> arm, liveMute, reverse;
    std::array<TezSlider,8> levels, secondaryLevels, thirdLevels;
    std::array<TezInputMenu,8> inputMenus;
    void timerCallback() override;
    unsigned lastAvailableInputs = ~0u, lastStandaloneDeviceRevision = ~0u;
    TezIconButton clear;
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
    void endGlobalSizeGesture();
    int engineMode() const;
    void selectEngineMode(int);
    void syncEngineControls();
    void showPage(int);
    void selectModulator();
    void updateModView();
};
