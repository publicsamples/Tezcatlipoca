#include "Editor.h"
#include <cmath>
#include "engine/modulation/TempoDivisions.h"
#include "engine/modulation/RecordingLimits.h"
#include "engine/playback/StretchTempo.h"
#include "engine/playback/Pitch.h"
#include "engine/effects/FxDepth.h"
#include <BinaryData.h>
static juce::Font tezFont(float size,float tracking=0.0f) { static const auto face=juce::Typeface::createSystemTypefaceFor(BinaryData::MontserratMedium_ttf,BinaryData::MontserratMedium_ttfSize); return face ? juce::Font(juce::FontOptions(face).withHeight(size).withKerningFactor(tracking)) : juce::Font(juce::FontOptions(size).withKerningFactor(tracking)); }
static int secondaryControlWidth(juce::Component* control) { return dynamic_cast<juce::ComboBox*>(control) ? (control->getComponentID()=="grainMax"?38:65) : 44; }
static int secondaryLabelWidth(const juce::String& text,int unit) { const juce::Font font(juce::FontOptions(12.0f)); float width=0.0f; for(const auto& word:juce::StringArray::fromTokens(text," ","")) width=juce::jmax(width,juce::GlyphArrangement::getStringWidth(font,word)); return juce::jlimit(1,juce::jmax(1,unit/2),(int)std::ceil(width)+8); }
static juce::String fxSyncName(int slot,int type) { return "fx"+juce::String(slot)+(type==8?"Chorus":type==9?"Flanger":type==10?"Phaser":type==11?"Bbd":type==12?"Reverse":"Delay")+"Sync"; }
// Resolve a shared FX lane route against the currently selected effect and sync state.
static juce::String fxLaneParameter(juce::AudioProcessorValueTreeState& state,const juce::String& id)
{
    if(!(id.startsWith("fx1Lane") || id.startsWith("fx2Lane"))) return id;
    const int slot=id.substring(2,3).getIntValue(), lane=id.getTrailingIntValue();
    if(slot<1 || slot>2 || lane<1 || lane>8) return {};
    const auto prefix="fx"+juce::String(slot); const int type=(int)state.getRawParameterValue(prefix+"Type")->load();
    if(type>=1 && type<=3) return prefix+"Cut"+juce::String(lane);
    if(type==5) return prefix+"Drive"+juce::String(lane);
    if(type==6) return prefix+"Bits"+juce::String(lane);
    if(type==7) return prefix+"ReverbSize"+juce::String(lane);
    if(type==4 || (type>=8 && type<=12)) { const bool sync=state.getRawParameterValue(fxSyncName(slot,type))->load()>0.5f; const auto name=type==4?"Delay":type==8?"Chorus":type==9?"Flanger":type==10?"Phaser":type==11?"Bbd":"Reverse"; const bool rate=type>=8 && type<=10; return prefix+name+(sync?(rate?"Rate":"Time"):"Ms")+juce::String(lane); }
    return {};
}
void TezSlider::paintOverChildren(juce::Graphics& g)
{
    if(getComponentID().startsWith("routeDepth")) { const float trackWidth=juce::jmax(0.0f,(float)getWidth()-(float)getTextBoxWidth()); const float centre=trackWidth*0.5f; auto* themeLook=dynamic_cast<TezLook*>(&getLookAndFeel()); g.setColour((themeLook?themeLook->themed(0xffded1b9):juce::Colour(0xffded1b9)).withAlpha(0.8f)); g.drawLine(centre,(float)getHeight()*0.5f-6.0f,centre,(float)getHeight()*0.5f+6.0f,1.0f); }
    if(modulationPosition) {
        float value=modulationPosition->load(std::memory_order_relaxed);
        if(value>=0.0f) {
            if(effectiveValue) value=(float)valueToProportionOfLength(effectiveValue(proportionOfLengthToValue(value)));
            value=juce::jlimit(0.0f,1.0f,value);
            auto* themeLook=dynamic_cast<TezLook*>(&getLookAndFeel()); g.setColour(themeLook?themeLook->themed(getComponentID()=="recordSelect"?0xffc55d53:0xff79c7be):juce::Colour(0xff79c7be));
            if(getSliderStyle()==juce::Slider::LinearVertical) { const auto r=getLocalBounds().toFloat().reduced(3.0f,5.0f); const float y=r.getBottom()-value*r.getHeight(); g.fillRect(r.getX(),juce::jlimit(r.getY(),r.getBottom()-2.0f,y-1.0f),r.getWidth(),2.0f); }
            else { const auto r=getLocalBounds().toFloat().reduced(5.0f); const float d=juce::jmin(r.getWidth(),r.getHeight()); const auto params=getRotaryParameters(); const float angle=params.startAngleRadians+value*(params.endAngleRadians-params.startAngleRadians); const auto centre=r.getCentre(); const float radius=d*0.42f, dot=juce::jlimit(3.0f,6.0f,d*0.075f); g.fillEllipse(centre.x+std::sin(angle)*radius-dot*0.5f,centre.y-std::cos(angle)*radius-dot*0.5f,dot,dot); }
        }
    }
    if(!showValueOnHover || !isMouseOverOrDragging()) return;
    auto r=getLocalBounds().removeFromBottom(18).reduced(1);
    auto* valueLook=dynamic_cast<TezLook*>(&getLookAndFeel()); g.setColour(valueLook && valueLook->theme==2?juce::Colour(0xffead8b6):valueLook?valueLook->themed(0xee171613):juce::Colour(0xee171613)); g.fillRoundedRectangle(r.toFloat(),3);
    g.setColour(valueLook?valueLook->themed(0xffeee2cf):juce::Colour(0xffeee2cf)); g.setFont(12.0f);
    g.drawFittedText(displayedText(getValue()),r,juce::Justification::centred,1);
}
juce::Colour tezThemeColour(int theme,juce::uint32 c)
{
    if(theme>=4) theme=theme==4?0:theme==5?2:3; else if(theme==1) theme=0;
    if(theme==0) return juce::Colour(c);
    if(theme==3) { if(c==0xffc55d53) return juce::Colour(0xffd23a38); if(c==0xffd5a36e || c==0xffd7a673) return juce::Colour(0xfff03b36); if(c==0xffffc983 || c==0xffd9a471) return juce::Colour(0xffff6a5f); if(c==0xff68a39b || c==0xff79c7be || c==0xff7cc7bc) return juce::Colour(0xff79c7be); if(c==0xff7f9fd1) return juce::Colour(0xff7f9fd1); if(c==0xffe07b6d) return juce::Colour(0xffff8075); const auto old=juce::Colour(c); const float grey=(old.getFloatRed()+old.getFloatGreen()+old.getFloatBlue())/3.0f; return juce::Colours::black.interpolatedWith(juce::Colours::white,grey).withAlpha(old.getFloatAlpha()); }

    const bool text=c==0xffe5d9c1 || c==0xffded1b9 || c==0xffcdbda5 || c==0xffdbceb6 || c==0xffeee2cf || c==0xffa79b87 || c==0xffa99d8b || c==0xffb5a48a || c==0xffc1ac8e || c==0xffc7b79c;
    const bool accent=c==0xffd5a36e || c==0xffffc983 || c==0xffd7a673;
    const bool background=c==0xff090a09 || c==0xff24211c;
    const bool panel=c==0xff191918 || c==0xff1b1a17 || c==0xff171715 || c==0xff141514;
    const bool border=c==0xff817563 || c==0xff696155 || c==0xff887e6e || c==0xff8a7c69 || c==0xff61594e;
    if(theme==1) { if(c==0xffd9a471) return juce::Colour(0xff8bc9b9); if(c==0xff7cc7bc) return juce::Colour(0xffe6c892); if(c==0xffd0a475) return juce::Colour(0xff75b7aa); if(c==0xff704c37) return juce::Colour(0xff285e59); if(accent) return juce::Colour(0xff8bc9b9); if(border) return juce::Colour(0xff638f85); if(background) return juce::Colour(c==0xff090a09?0xff090e0d:0xff1d302b); if(panel) return juce::Colour(0xff14201d); }
    if(theme==2) { if(c==0xffd9a471) return juce::Colour(0xff477764); if(c==0xff7cc7bc) return juce::Colour(0xffa04631); if(text) return juce::Colour(0xff342d22); if(accent) return juce::Colour(0xff477764); if(background) return juce::Colour(c==0xff090a09?0xffdfc69b:0xfff4e4c0); if(panel) return juce::Colour(0xffe6d1ab); if(border) return juce::Colour(0xff806f53); if(c==0xffd0a475) return juce::Colour(0xff64927b); if(c==0xff704c37) return juce::Colour(0xff365e4c); if(c==0xff24221e) return juce::Colour(0xffc6ad83); if(c==0xff353129) return juce::Colour(0xff7f755f); if(c==0xff080909) return juce::Colour(0xff3b372e); if(c==0xff171715 || c==0xff11110f) return juce::Colour(0xffead8b6); }
    if(theme==3) { if(text) return juce::Colour(0xffeeeeea); if(accent) return juce::Colour(0xffef2929); if(background) return juce::Colour(0xff080909); if(panel) return juce::Colour(0xff181818); if(border) return juce::Colour(0xff898989); if(c==0xffd0a475) return juce::Colour(0xfff1f1ed); if(c==0xff704c37) return juce::Colour(0xffa7a7a2); }
    return juce::Colour(c);
}
juce::Colour TezLook::themed(juce::uint32 c) const { return tezThemeColour(theme,c); }
juce::Font TezLook::uiFont(float size,bool title) const
{
    if(largeText) size*=1.13f;
    if(theme!=3 && theme!=2) return juce::Font(juce::FontOptions(size));
    static const auto book=juce::Typeface::createSystemTypefaceFor(BinaryData::standardbookwebfont_ttf,BinaryData::standardbookwebfont_ttfSize);
    static const auto bold=juce::Typeface::createSystemTypefaceFor(BinaryData::standardboldwebfont_ttf,BinaryData::standardboldwebfont_ttfSize);
    auto face=title?bold:book; return face?juce::Font(juce::FontOptions(face).withHeight(size)):juce::Font(juce::FontOptions(size));
}
void TezLook::drawLinearSlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float,float,juce::Slider::SliderStyle style,juce::Slider& slider)
{
    if(style!=juce::Slider::LinearVertical) { juce::LookAndFeel_V4::drawLinearSlider(g,x,y,w,h,pos,0,0,style,slider); return; }
    auto area=juce::Rectangle<float>((float)x,(float)y,(float)w,(float)h).reduced(3.0f,5.0f); g.setColour(themed(0xff24221e)); g.fillRect(area); const float top=juce::jlimit(area.getY(),area.getBottom(),pos); auto fill=area.withY(top).withBottom(area.getBottom()); if(slider.getComponentID()=="pitchMinimum" || slider.getComponentID()=="tapeDivisionMinimum") g.setColour(themed(0xff68a39b)); else if(slider.getComponentID()=="depth") g.setColour(themed(0xffc55d53)); else g.setGradientFill(juce::ColourGradient(themed(0xffd0a475),fill.getX(),fill.getY(),themed(0xff704c37),fill.getX(),fill.getBottom(),false)); g.fillRect(fill);
    if(theme==1 && slider.getComponentID()!="depth" && slider.getComponentID()!="pitchMinimum" && slider.getComponentID()!="tapeDivisionMinimum") { g.saveState(); g.reduceClipRegion(fill.toNearestInt()); const int seed=slider.getComponentID().getTrailingIntValue(); for(int row=0;row<(int)area.getHeight()/7+1;++row) for(int col=0;col<(int)area.getWidth()/7+1;++col) { const int v=(row*17+col*31+seed*7)%11; const float size=3.0f+(float)(v%3); g.setColour(juce::Colour(v%2?0xffc0dbbe:0xff1a615b).withAlpha(0.18f)); g.fillRect(area.getX()+col*7.0f+(row%2)*2.0f,area.getY()+row*7.0f,size,size); } g.restoreState(); }
}
void TezLook::drawComboBox(juce::Graphics& g,int w,int h,bool down,int bx,int by,int bw,int bh,juce::ComboBox& box)
{
    const bool source=box.getComponentID()=="inputSource", row=(bool)box.getProperties().getWithDefault("topRow",false);
    juce::ignoreUnused(down,bx,by,bw,bh,source);
    if(box.getComponentID()=="presetMenu") { auto bounds=juce::Rectangle<float>(0.0f,0.0f,(float)w,(float)h); g.setColour(themed(0xff1b1a17)); g.fillRect(bounds); g.setColour(themed(0xff8a7c69)); g.fillRect(0.0f,0.0f,1.0f,(float)h); const float x=(float)w-11.0f, y=(float)h*0.5f; juce::Path arrow; arrow.startNewSubPath(x-5.0f,y-2.0f); arrow.lineTo(x-2.5f,y+1.5f); arrow.lineTo(x,y-2.0f); g.setColour(themed(0xffc1ac8e)); g.strokePath(arrow,juce::PathStrokeType(1.3f)); return; }
    g.setColour(themed(0xffb5a48a));
    float right=(float)w-6.0f;
    if(!row) { const float scale=(float)box.getProperties().getWithDefault("secondaryScale",1.0); const juce::Font font=uiFont(12.0f*scale); const auto text=box.getText().isNotEmpty()?box.getText():box.getTextWhenNothingSelected(); right=juce::jmin((float)w-3.0f,juce::GlyphArrangement::getStringWidth(font,text)+14.0f); }
    const float centre=(float)h*0.5f; juce::Path arrow; arrow.startNewSubPath(right-7,centre-2); arrow.lineTo(right-3.5f,centre+2); arrow.lineTo(right,centre-2); g.strokePath(arrow,juce::PathStrokeType(1.3f));
}
void TezLook::drawButtonBackground(juce::Graphics& g,juce::Button& button,const juce::Colour&,bool over,bool down)
{
    if(button.getComponentID().startsWith("carousel") || button.getComponentID()=="textAction") return;
    if(button.getComponentID().startsWith("panel")) { if(button.getToggleState()) { g.setColour(themed(0xffd5a36e)); auto r=button.getLocalBounds().toFloat(); const juce::Font font(juce::FontOptions(14.0f)); g.fillRect(r.getX(),r.getBottom()-2.0f,juce::jmin(r.getWidth(),juce::GlyphArrangement::getStringWidth(font,button.getButtonText())+10.0f),2.0f); } return; }
    if(button.getComponentID()=="rowClear") { if(over || down) { g.setColour(themed(0xff363029)); g.fillRoundedRectangle(button.getLocalBounds().toFloat().reduced(2),2); } return; }
    if(button.getComponentID()=="presetSave" || button.getComponentID()=="settingsButton" || button.getComponentID().startsWith("presetDialog")) { const auto r=button.getLocalBounds().toFloat(); const bool primary=button.getComponentID()=="presetDialogSave"; g.setColour(down?themed(0xff463528):over?themed(0xff342b23):primary?themed(0xff49372b):themed(0xff1b1a17)); g.fillRect(r); g.setColour(over?themed(0xffd5a36e):themed(0xff8a7c69)); g.fillRect(r.getX(),r.getY(),1.0f,r.getHeight()); return; }
    auto r=button.getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(button.getToggleState()?themed(0xff594638):down?themed(0xff302b25):over?themed(0xff292621):themed(0xff191918)); g.fillRoundedRectangle(r,2.0f);
    g.setColour(themed(0xff817563)); g.drawRoundedRectangle(r,2.0f,1.0f);
}
void TezLook::drawButtonText(juce::Graphics& g,juce::TextButton& button,bool over,bool down)
{
    if(button.getComponentID()=="textAction") { g.setColour(themed(0xffe5d9c1)); g.setFont(uiFont(14.0f,true)); g.drawFittedText(button.getButtonText(),button.getLocalBounds(),juce::Justification::centredLeft,1); return; }
    if(button.getComponentID().startsWith("carousel")) { g.setColour(over || down?themed(0xffffc983):themed(0xffcdbda5)); g.setFont(juce::Font(juce::FontOptions(56.0f))); g.drawText(button.getButtonText(),button.getLocalBounds(),juce::Justification::centred); return; }
    if(button.getComponentID().startsWith("panel")) { g.setColour(button.getToggleState() || over?themed(0xffe5d9c1):themed(0xffa99d8b)); g.setFont(uiFont(14.0f,true)); g.drawText(button.getButtonText(),button.getLocalBounds().withTrimmedBottom(3),juce::Justification::centredLeft); return; }
    if(button.getComponentID()=="presetSave" || button.getComponentID()=="settingsButton" || button.getComponentID().startsWith("presetDialog")) { g.setColour(over?themed(0xffffdec0):themed(0xffe5d9c1)); g.setFont((theme==3 || theme==2 || largeText)?uiFont(12.0f,true):tezFont(12.0f,0.06f)); g.drawFittedText(button.getButtonText().toUpperCase(),button.getLocalBounds().reduced(6,2),juce::Justification::centred,1); return; }
    juce::LookAndFeel_V4::drawButtonText(g,button,over,down);
}
void TezLook::positionComboBoxText(juce::ComboBox& box,juce::Label& label)
{
    if(box.getComponentID()=="presetMenu") { label.setBounds(8,0,juce::jmax(0,box.getWidth()-25),box.getHeight()); label.setJustificationType(juce::Justification::centredLeft); label.setFont((theme==3 || theme==2 || largeText)?uiFont(12.0f,true):tezFont(12.0f,0.04f)); label.setColour(juce::Label::textColourId,themed(0xffe5d9c1)); return; }
    if((bool)box.getProperties().getWithDefault("topRow",false)) { label.setBounds(0,0,box.getWidth()-16,box.getHeight()); label.setJustificationType(juce::Justification::centredRight); label.setFont(uiFont(12.0f)); label.setColour(juce::Label::textColourId,themed(0xffe5d9c1)); return; }
    const float scale=(float)box.getProperties().getWithDefault("secondaryScale",1.0); const juce::Font font=uiFont(12.0f*scale); label.setFont(font); label.setBounds(0,0,juce::jmax(0,box.getWidth()-9),box.getHeight()); label.setJustificationType(juce::Justification::centredLeft); label.setColour(juce::Label::textColourId,themed(0xffe5d9c1));
}
void TezLook::drawComboBoxTextWhenNothingSelected(juce::Graphics& g,juce::ComboBox& box,juce::Label& label)
{
    if(box.getComponentID()!="presetMenu") { juce::LookAndFeel_V4::drawComboBoxTextWhenNothingSelected(g,box,label); return; }
    g.setColour(themed(0xffe5d9c1)); g.setFont((theme==3 || theme==2 || largeText)?uiFont(12.0f,true):tezFont(12.0f,0.04f)); g.drawFittedText(box.getTextWhenNothingSelected(),box.getLocalBounds().withTrimmedLeft(9).withTrimmedRight(22),juce::Justification::centredLeft,1);
}
void TezLook::drawAlertBox(juce::Graphics& g,juce::AlertWindow& alert,const juce::Rectangle<int>& textArea,juce::TextLayout& text)
{
    if(alert.getComponentID()!="presetSaveDialog") { juce::LookAndFeel_V4::drawAlertBox(g,alert,textArea,text); return; }
    const auto bounds=alert.getLocalBounds().toFloat(); g.setGradientFill(juce::ColourGradient(themed(0xff28231e),bounds.getCentreX(),0.0f,themed(0xff11110f),bounds.getCentreX(),bounds.getBottom(),false)); g.fillRect(bounds); g.setColour(themed(0xff85755f)); g.drawRect(bounds.reduced(0.5f),1.0f); g.setColour(themed(0xffd5a36e)); g.fillRect(1.0f,1.0f,3.0f,bounds.getHeight()-2.0f); g.setColour(themed(0xffe5d9c1)); text.draw(g,textArea.toFloat());
}
juce::Font TezLook::getAlertWindowTitleFont() { return tezFont(18.0f,0.04f); }
juce::Font TezLook::getAlertWindowMessageFont() { return tezFont(13.0f); }
juce::Font TezLook::getAlertWindowFont() { return tezFont(12.0f); }
void TezLook::drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider&)
{
    auto bounds=juce::Rectangle<float>((float)x,(float)y,(float)w,(float)h).reduced(5); auto d=juce::jmin(bounds.getWidth(),bounds.getHeight()); auto r=bounds.withSizeKeepingCentre(d,d);
    g.setGradientFill(juce::ColourGradient(themed(0xff353129),r.getX()+d*0.3f,r.getY()+d*0.2f,themed(0xff080909),r.getRight(),r.getBottom(),false)); g.fillEllipse(r); g.setColour(themed(0xffc7b79c)); g.drawEllipse(r,1.4f);
    auto a=start+pos*(end-start); auto c=r.getCentre(); g.setColour(theme==2?juce::Colour(0xfffff2d2):themed(0xffd5a36e)); g.drawLine(c.x+std::sin(a)*d*0.28f,c.y-std::cos(a)*d*0.28f,c.x+std::sin(a)*d*0.40f,c.y-std::cos(a)*d*0.40f,2.0f);
}
juce::Font TezLook::getPopupMenuFont() { return uiFont(largeText?14.0f/1.13f:14.0f); }
void TezLook::drawPopupMenuBackground(juce::Graphics& g,int w,int h) { g.fillAll(themed(0xff171715)); g.setColour(themed(0xff817563)); g.drawRect(0,0,w,h,1); }
void TezLook::getIdealPopupMenuItemSize(const juce::String&,bool separator,int,int& width,int& height) { width=240; height=separator?8:32; }
juce::PopupMenu::Options TezLook::getOptionsForComboBoxPopupMenu(juce::ComboBox& box,juce::Label& label) { return juce::LookAndFeel_V4::getOptionsForComboBoxPopupMenu(box,label).withMinimumWidth(240).withStandardItemHeight(32).withMaximumNumColumns(1); }
void TezLook::drawPopupMenuItem(juce::Graphics& g,const juce::Rectangle<int>& area,bool separator,bool active,bool highlighted,bool ticked,bool submenu,const juce::String& text,const juce::String&,const juce::Drawable*,const juce::Colour*)
{
    if(separator) { g.setColour(themed(0xff514a40)); g.drawHorizontalLine(area.getCentreY(),(float)area.getX()+12.0f,(float)area.getRight()-12.0f); return; }
    if(highlighted && active) { g.setColour(theme==2?juce::Colour(0xffc7ab7f):themed(0xff40362d)); g.fillRect(area.reduced(2,1)); }
    g.setColour(active?themed(0xffe5d9c1):themed(0xff70685d)); g.setFont(getPopupMenuFont());
    if(ticked) { g.setColour(themed(0xffd5a36e)); g.fillEllipse((float)area.getX()+9.0f,(float)area.getCentreY()-2.5f,5.0f,5.0f); g.setColour(themed(0xffe5d9c1)); }
    g.drawFittedText(text,area.withTrimmedLeft(22).withTrimmedRight(submenu?20:8),juce::Justification::centredLeft,1);
    if(submenu) { const float x=(float)area.getRight()-12.0f,y=(float)area.getCentreY(); juce::Path arrow; arrow.startNewSubPath(x-4,y-4); arrow.lineTo(x,y); arrow.lineTo(x-4,y+4); g.strokePath(arrow,juce::PathStrokeType(1.3f)); }
}
TezLook::TezLook()
{
    setColour(juce::PopupMenu::backgroundColourId,juce::Colour(0xff171715)); setColour(juce::PopupMenu::textColourId,juce::Colour(0xffe5d9c1)); setColour(juce::PopupMenu::highlightedBackgroundColourId,juce::Colour(0xff40362d)); setColour(juce::PopupMenu::highlightedTextColourId,juce::Colour(0xffffe4bd));
    const std::array<std::pair<const void*,int>,7> data {{{BinaryData::SYNC_svg,BinaryData::SYNC_svgSize},{BinaryData::freeze_svg,BinaryData::freeze_svgSize},{BinaryData::SCAN_svg,BinaryData::SCAN_svgSize},{BinaryData::TransportLock_svg,BinaryData::TransportLock_svgSize},{BinaryData::LIMIT_svg,BinaryData::LIMIT_svgSize},{BinaryData::FinishedFixedTakeROTATESOARROWPOINTSRIGHT_svg,BinaryData::FinishedFixedTakeROTATESOARROWPOINTSRIGHT_svgSize},{BinaryData::TAPE_svg,BinaryData::TAPE_svgSize}}};
    for(size_t i=0;i<data.size();++i) { toggleIcons[i]=juce::Drawable::createFromImageData(data[i].first,(size_t)data[i].second); if(!toggleIcons[i]) continue; for(auto colour:{0xff000000u,0xff020202u,0xff030104u,0xff051531u,0xff231f20u,0xff333333u,0xffe6e6e6u}) toggleIcons[i]->replaceColour(juce::Colour(colour),juce::Colour(0xffd5c3a8)); }
}
void TezLook::setTheme(int value)
{
    const auto oldColour=theme==2?juce::Colour(0xff514635):theme==3?juce::Colour(0xffffffff):theme==1?juce::Colour(0xffa8cfc4):juce::Colour(0xffd5c3a8);
    value=juce::jlimit(0,6,value); largeText=true; theme=value>=4?(value==4?0:value==5?2:3):(value==1?0:value);
    const auto popupText=theme==2?juce::Colour(0xff342d22):themed(0xffeee2cf);
    const auto popupBackground=theme==2?juce::Colour(0xffead8b6):themed(0xff171715);
    setColour(juce::TooltipWindow::textColourId,popupText);
    setColour(juce::TooltipWindow::backgroundColourId,popupBackground);
    setColour(juce::BubbleComponent::backgroundColourId,popupBackground);
    setColour(juce::BubbleComponent::outlineColourId,themed(0xff817563));
    setColour(juce::ComboBox::textColourId,themed(0xffe5d9c1));
    setColour(juce::PopupMenu::textColourId,popupText);
    setColour(juce::PopupMenu::highlightedTextColourId,popupText);
    const auto newColour=theme==2?juce::Colour(0xff514635):theme==3?juce::Colour(0xffffffff):theme==1?juce::Colour(0xffa8cfc4):juce::Colour(0xffd5c3a8);
    for(auto& icon:toggleIcons) if(icon) icon->replaceColour(oldColour,newColour);
}
void TezLook::drawToggleButton(juce::Graphics& g,juce::ToggleButton& b,bool over,bool)
{
    if(b.getComponentID()=="rowLatch" || b.getComponentID()=="rowRetrigger") { g.setColour(b.getToggleState()?themed(0xffd7a673):themed(0xffa79b87)); g.setFont(uiFont(12.0f)); g.drawText(b.getToggleState()?"ON":"OFF",b.getLocalBounds().reduced(4,0),juce::Justification::centredRight); return; }
    if(b.getName()=="lane") { auto r=b.getLocalBounds().toFloat().reduced(1); g.setColour(over?themed(0xff24221e):themed(0xff141514)); g.fillEllipse(r); auto active=b.getToggleState(); g.setColour(active?(b.getComponentID()=="record"?themed(0xffc55d53):b.getComponentID().startsWith("liveMute")?themed(0xff7f9fd1):themed(0xff68a39b)):themed(0xff887e6e)); g.drawEllipse(r,active?1.8f:1.0f); g.setColour(themed(0xffdbceb6)); g.setFont(uiFont(13.0f)); g.drawText(b.getButtonText(),b.getLocalBounds().removeFromTop(juce::roundToInt(b.getHeight()*0.57f)),juce::Justification::centred); return; }
    const auto id=b.getComponentID(); const int icon=(id=="tapeSync" || id=="grainSync" || id.startsWith("fxDelaySync"))?0:(id=="stretchFreeze" || id=="grainStretchFreeze")?1:id=="scanSwitch"?2:id=="stretchTransportLock"?3:id=="limiterToggle"?4:id=="forceFixedTake"?5:id=="tapeLag"?6:-1;
    if(icon>=0 && toggleIcons[(size_t)icon]) { auto bounds=b.getLocalBounds().toFloat(); const float size=juce::jmin(40.0f,juce::jmin(bounds.getWidth(),bounds.getHeight())-4.0f); const auto image=juce::Rectangle<float>(bounds.getCentreX()-size*0.5f,bounds.getCentreY()-size*0.5f,size,size); if(icon==5) { g.saveState(); g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi,image.getCentreX(),image.getCentreY())); } toggleIcons[(size_t)icon]->drawWithin(g,image,juce::RectanglePlacement::centred,b.getToggleState()?1.0f:0.45f); if(icon==5) g.restoreState(); return; }
    juce::LookAndFeel_V4::drawToggleButton(g,b,over,false);
}
TezEditor::TezEditor(TezProcessor& p): AudioProcessorEditor(&p)
{
    look.setTheme((int)p.state.getRawParameterValue("uiTheme")->load()); setLookAndFeel(&look);
    mask=juce::ImageCache::getFromMemory(BinaryData::mask_png,BinaryData::mask_pngSize);
    startTimerHz(30);
    typeface=juce::Typeface::createSystemTypefaceFor(BinaryData::MontserratMedium_ttf,BinaryData::MontserratMedium_ttfSize);
    setSize(1024,768); setResizable(true,true); getConstrainer()->setFixedAspectRatio(4.0/3.0);
    auto slider=[&](juce::Slider& s,const char* id) { addAndMakeVisible(s); s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); s.setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xffc89562)); sliders.push_back(std::make_unique<SA>(p.state,id,s)); };
    slider(record,"record"); slider(play,"play"); slider(mix,"mix"); slider(input,"input"); slider(output,"output");
    record.modulationPosition=&p.recordModPosition; play.modulationPosition=&p.playbackModPosition; record.setTooltip("Choose which lane records"); play.setTooltip("Select or crossfade playback lanes"); input.setTooltip("Adjust input gain"); output.setTooltip("Adjust output gain"); mix.setTooltip("Blend dry input and playback");
    for(auto item:std::array<std::pair<TezSlider*,const char*>,6>{{{&record,"record"},{&play,"play"},{&mix,"mix"},{&input,"input"},{&output,"output"},{&positionDepth,"grainPositionDepth"}}}) { item.first->modulationTarget=item.second; item.first->showModulationMenu=[this,control=item.first](const juce::String& id){ showModAssignment(id,control); }; }

    record.showValueOnHover=false; play.showValueOnHover=false; record.setComponentID("recordSelect"); play.setComponentID("playSelect");
    record.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
    play.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
    // Match the lane buttons to the two stops of a non-continuous 270-degree sweep.
    const auto start=juce::MathConstants<float>::pi*1.25f;
    const auto end=juce::MathConstants<float>::pi*2.75f;
    record.setRotaryParameters(start,end,true);
    play.setRotaryParameters(start,end,true);
    play.snapControl=[&p](double value){ return (int)p.state.getRawParameterValue("playCurve")->load()==3?std::round(value):value; };
    mode.addItemList({"Replace","Overdub","Live"},1); transition.addItemList({"Switch","Stack"},1); addAndMakeVisible(mode); addAndMakeVisible(transition); combos.push_back(std::make_unique<CA>(p.state,"mode",mode)); combos.push_back(std::make_unique<CA>(p.state,"transition",transition));
    engine.addItemList({"Tape","Granular","Stretch"},1); engine.setComponentID("playbackEngine"); addAndMakeVisible(engine); engine.onChange=[this]{ const int id=engine.getSelectedId(); if((int)static_cast<TezProcessor*>(getAudioProcessor())->state.getRawParameterValue("mode")->load()==2) { if(id>0) { auto* parameter=static_cast<TezProcessor*>(getAudioProcessor())->state.getParameter("liveEngine"); parameter->setValueNotifyingHost(parameter->convertTo0to1((float)(id-1))); if(id==2) grainPack.setSelectedId(2,juce::dontSendNotification); if(selectedPage==2) showPage(2); } } else { if(id==2) grainPack.setSelectedId(2,juce::dontSendNotification); if(id>0) selectEngineMode(id==1?0:id==2?1:2); } };
    tapeLag.setButtonText("LAG"); tapeLag.setComponentID("tapeLag"); tapeLag.setTooltip("Enable tape motor lag on pitch changes"); addChildComponent(tapeLag); buttons.push_back(std::make_unique<BA>(p.state,"tapeLag",tapeLag));
    tapeSync.setButtonText("SYNC"); tapeSync.setComponentID("tapeSync"); tapeSync.setTooltip("Fit each lane to its tempo division"); addChildComponent(tapeSync); buttons.push_back(std::make_unique<BA>(p.state,"tapeTempoSync",tapeSync)); tapeSync.onClick=[this]{ if(selectedPage==2) showPage(2); };
    stretchFreeze.setButtonText("FREEZE"); stretchFreeze.setComponentID("stretchFreeze"); stretchFreeze.setTooltip("Freeze traversal and show position control"); addChildComponent(stretchFreeze); stretchFreeze.onClick=[this]{ selectEngineMode(stretchFreeze.getToggleState()?4:2); };
    scrubSwitch.setButtonText("SCRUB"); scrubSwitch.setComponentID("scrubSwitch"); addChildComponent(scrubSwitch); scrubSwitch.onClick=[this]{ selectEngineMode(scrubSwitch.getToggleState()?4:2); };
    scanSwitch.setTooltip("Granular scan"); scanSwitch.setButtonText("SCAN"); scanSwitch.setComponentID("scanSwitch"); addChildComponent(scanSwitch); scanSwitch.onClick=[this]{ selectEngineMode(scanSwitch.getToggleState()?3:1); };
    grainPack.addItemList({"Speed","Grain Size"},1); grainPack.setSelectedId(1,juce::dontSendNotification); grainPack.setComponentID("grainPack"); addChildComponent(grainPack); grainPack.onChange=[this]{ if(selectedPage==2) showPage(2); };
    scrubQuality.addItemList({"Fine","Balanced","Economy"},1); scrubQuality.setComponentID("scrubQuality"); scrubQuality.setTooltip("How often changing position refreshes the spectral analysis"); addChildComponent(scrubQuality); combos.push_back(std::make_unique<CA>(p.state,"scrubQuality",scrubQuality));
    grainWindow.setComponentID("grainWindow"); grainWindow.addItemList({"Hann","Triangle","Sine","Blackman","Gate"},1); addChildComponent(grainWindow); combos.push_back(std::make_unique<CA>(p.state,"grainWindow",grainWindow));
    grainMax.setComponentID("grainMax"); grainMax.addItemList({"4","8","16","32"},1); grainMax.setTooltip("Maximum simultaneous grains per lane"); addChildComponent(grainMax); combos.push_back(std::make_unique<CA>(p.state,"grainMax",grainMax));
    addChildComponent(grainGlobalSize); grainGlobalSize.setComponentID("grainGlobalSize"); grainGlobalSize.setTooltip("Set all lane grain sizes together"); grainGlobalSize.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); grainGlobalSize.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
    grainGlobalSize.onDragStart=[this]{ globalSizeDragging=true; globalSizeSync=grainSync.getToggleState(); auto& state=static_cast<TezProcessor*>(getAudioProcessor())->state; const auto prefix=globalSizeSync?"grainSize":"grainMs"; for(int i=2;i<=8;++i) if(auto* p=state.getParameter(prefix+juce::String(i))) p->beginChangeGesture(); };
    grainGlobalSize.onValueChange=[this]{ if(!globalSizeDragging) return; auto& state=static_cast<TezProcessor*>(getAudioProcessor())->state; const auto prefix=globalSizeSync?"grainSize":"grainMs"; for(int i=2;i<=8;++i) if(auto* p=state.getParameter(prefix+juce::String(i))) p->setValueNotifyingHost(p->convertTo0to1((float)grainGlobalSize.getValue())); };
    grainGlobalSize.onDragEnd=[this]{ endGlobalSizeGesture(); };
    grainDensity.modulationTarget="grainDensityNorm"; grainDensity.showModulationMenu=[this](const juce::String& target){ showModAssignment(target,&grainDensity); };
    grainDensity.setComponentID("grainDensity"); grainDensity.setTooltip("Density from sparse to the selected Max Grains"); addChildComponent(grainDensity); grainDensity.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); grainDensity.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); sliders.push_back(std::make_unique<SA>(p.state,"grainDensityNorm",grainDensity));
    grainSync.setComponentID("grainSync"); grainSync.setButtonText("SYNC"); grainSync.setTooltip("Synchronise grain size to tempo"); addChildComponent(grainSync); buttons.push_back(std::make_unique<BA>(p.state,"grainSizeSync",grainSync)); grainSync.onClick=[this]{ if(selectedPage==2) showPage(2); };
    grainStretchFreeze.setComponentID("grainStretchFreeze"); grainStretchFreeze.setButtonText("FREEZE"); grainStretchFreeze.setTooltip("Hold the grain playback position"); addChildComponent(grainStretchFreeze); buttons.push_back(std::make_unique<BA>(p.state,"grainStretchFreeze",grainStretchFreeze));
    pitchScale.setComponentID("pitchScale"); pitchScale.addItemList({"Off","Semitones","Major","Natural Minor","Major Pentatonic","Minor Pentatonic"},1); pitchScale.setTooltip("Pitch quantisation relative to the original recording"); addChildComponent(pitchScale); combos.push_back(std::make_unique<CA>(p.state,"pitchScale",pitchScale));
    auto auxiliary=[&](TezSlider& control,const char* id,const char* tip) { if(TezProcessor::modulationTargetIds().contains(id)) { control.modulationTarget=id; control.showModulationMenu=[this,slider=&control](const juce::String& target){ showModAssignment(target,slider); }; } addChildComponent(control); control.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); control.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); control.setTooltip(tip); sliders.push_back(std::make_unique<SA>(p.state,id,control)); };
    auxiliary(liveFeedback,"liveFeedback","Feedback for live granular or pitch shift"); liveFeedback.setComponentID("liveFeedback");
    auxiliary(tapeDirt,"tapeDirt","Tape saturation and noise"); auxiliary(tapeQuality,"tapeQuality","Tape bandwidth and noise quality"); auxiliary(tapeFeedback,"tapeFeedback","1/16-note playback feedback"); auxiliary(tapeDivisionDepth,"tapeDivisionDepth","Scales lane tempo divisions"); auxiliary(tapeDriftDepth,"tapeDriftDepth","Scales lane drift");
    auxiliary(lanePanSpread,"lanePanSpread","Spread lanes across stereo"); auxiliary(laneDetuneSpread,"laneDetuneSpread","Spread lane pitch up to half a semitone"); auxiliary(panSpread,"grainPanSpread","Pan spread per grain"); auxiliary(detuneSpread,"grainDetuneSpread","Detune spread up to half a semitone per grain"); auxiliary(pitchMinimum,"pitchMinimum","Minimum pitch in semitones"); pitchMinimum.textFromValueFunction=[](double v){return juce::String(v,1)+" st";}; pitchMinimum.valueFromTextFunction=[](const juce::String& text){return text.getDoubleValue();}; auxiliary(tapeDivisionMinimum,"tapeDivisionMinimum","Minimum synced pitch division"); tapeDivisionMinimum.textFromValueFunction=[](double v){return juce::String(tapeDivisionLabels[(size_t)juce::jlimit(0,25,juce::roundToInt(v))]);}; auxiliary(pitchDepth,"pitchDepth","Scales pitch offsets around zero"); pitchDepth.snapControl=[this](double v){return juce::jmax(v,pitchMinimum.getValue()/24.0);}; pitchDepth.textFromValueFunction=[this](double v){ return juce::String(juce::jmax(v,pitchMinimum.getValue()/24.0)*24.0,1)+" st"; }; pitchDepth.valueFromTextFunction=[](const juce::String& text){ return juce::jlimit(-1.0,1.0,text.getDoubleValue()/24.0); }; auxiliary(stretchSpeedDepth,"stretchSpeedDepth","Scales the speed sliders toward their lowest setting"); auxiliary(sizeDepth,"grainSizeDepth","Scales grain size"); auxiliary(positionDepth,"grainPositionDepth","Sets the maximum position for the lane sliders"); auxiliary(inputDepth,"inputLevelDepth","Scales all input levels"); auxiliary(laneOutputDepth,"laneOutputDepth","Scales all playback levels"); auxiliary(recordLengthDepth,"recordLengthDepth","Scales record length divisions; Visit is unaffected"); auxiliary(playLengthDepth,"playLengthDepth","Scales playback length divisions; Full stays unchanged"); auxiliary(fxDepth[0],"fx1Depth","Scales FX 1 cutoffs"); auxiliary(fxDepth[1],"fx2Depth","Scales FX 2 cutoffs");
    panSpread.setComponentID("grainPanSpread"); detuneSpread.setComponentID("grainDetuneSpread"); tapeDirt.setComponentID("tapeDirt"); tapeQuality.setComponentID("tapeQuality"); tapeFeedback.setComponentID("tapeFeedback"); lanePanSpread.setComponentID("lanePanSpread"); laneDetuneSpread.setComponentID("laneDetuneSpread");
    for(auto* depth:{&inputDepth,&laneOutputDepth,&tapeDriftDepth}) { depth->textFromValueFunction=[](double v){return juce::String(v*100.0,1)+"%";}; depth->valueFromTextFunction=[](const juce::String& text){return juce::jlimit(0.0,1.0,text.getDoubleValue()/100.0);}; }
    // Display the endpoint reached by a lane at its maximum setting. These
    // controls still store a 0..1 multiplier; no audio or automation changes.
    positionDepth.textFromValueFunction=[](double v){ return juce::String(v,2); };
    sizeDepth.textFromValueFunction=[this](double v){ if(grainSync.getToggleState()) return juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)juce::jlimit(0,23,juce::roundToInt(v*23.0))]); return juce::String(1.0+799.0*v,1)+" ms"; };
    stretchSpeedDepth.textFromValueFunction=[](double v){ return juce::String(stretchDivisionLabels[(size_t)juce::jlimit(0,12,juce::roundToInt(v*12.0))]); }; tapeDivisionDepth.snapControl=[this](double v){return juce::jmax(v,tapeDivisionMinimum.getValue()/25.0);}; tapeDivisionDepth.textFromValueFunction=[this](double v){ return juce::String(tapeDivisionLabels[(size_t)juce::jlimit(0,25,juce::roundToInt(juce::jmax(v,tapeDivisionMinimum.getValue()/25.0)*25.0))]); };
    for(auto* depth:{&recordLengthDepth,&playLengthDepth}) depth->textFromValueFunction=[](double v){ return juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)juce::jlimit(0,23,juce::roundToInt(v*23.0))]); };
    for(int slot=0;slot<2;++slot) fxDepth[(size_t)slot].textFromValueFunction=[this,slot](double v) { const int type=(int)static_cast<TezProcessor*>(getAudioProcessor())->state.getRawParameterValue("fx"+juce::String(slot+1)+"Type")->load(); if(type==0) return juce::String(v*100.0,1)+"%"; if(type<=3) return juce::String(20.0*std::pow(1000.0,v),1)+" Hz"; if(type==5 || type==7) return juce::String(v,2); if(type==6) return juce::String(tez::fx::scaleBits(16.0f,(float)v),1)+" bits"; auto& state=static_cast<TezProcessor*>(getAudioProcessor())->state; const bool sync=state.getRawParameterValue(fxSyncName(slot+1,type))->load()>0.5f; if(sync) { const int index=3+tez::fx::scaleSyncedDivision(20,(float)v); return juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)index]); } const double minimum=type==4 || type>=11?1.0:5.0; return juce::String(minimum+(6000.0-minimum)*v,1)+" ms"; };
    for(auto* control:{&pitchDepth,&sizeDepth,&positionDepth,&stretchSpeedDepth,&tapeDivisionDepth,&tapeDriftDepth,&inputDepth,&laneOutputDepth,&recordLengthDepth,&playLengthDepth,&fxDepth[0],&fxDepth[1]}) { control->setComponentID("depth"); control->setSliderStyle(juce::Slider::LinearVertical); control->setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); control->showValueOnHover=false; control->setPopupDisplayEnabled(true,true,this); }
    for(auto* minimum:{&pitchMinimum,&tapeDivisionMinimum}) { minimum->setComponentID(minimum==&pitchMinimum?"pitchMinimum":"tapeDivisionMinimum"); minimum->setSliderStyle(juce::Slider::LinearVertical); minimum->setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); minimum->showValueOnHover=false; minimum->setPopupDisplayEnabled(true,true,this); }
    playCurve.addItemList({"RMS","Cosine","Linear","Switch","Stack"},1); addAndMakeVisible(playCurve); combos.push_back(std::make_unique<CA>(p.state,"playCurve",playCurve));
    maxRecord.addItemList({"5 s","10 s","30 s"},1); addAndMakeVisible(maxRecord); combos.push_back(std::make_unique<CA>(p.state,"maxRecord",maxRecord));
    for(auto* menu:{&mode,&transition,&maxRecord,&engine,&playCurve}) menu->getProperties().set("topRow",true);
    playbackRetrigger.setComponentID("rowRetrigger"); playbackRetrigger.setButtonText("Retrigger"); playbackRetrigger.setTooltip("Restart a lane when it becomes active"); addAndMakeVisible(playbackRetrigger); buttons.push_back(std::make_unique<BA>(p.state,"playbackRetrigger",playbackRetrigger));
    latch.setComponentID("rowLatch"); latch.setButtonText("Latch"); addAndMakeVisible(latch); buttons.push_back(std::make_unique<BA>(p.state,"latch",latch));
    for(int i=0;i<8;++i) { auto n=juce::String(i+1); arm[(size_t)i].samples=&p.recordScopes[(size_t)i]; reverse[(size_t)i].samples=&p.playbackScopes[(size_t)i]; reverse[(size_t)i].scopeActive=&p.playbackScopeActive[(size_t)i]; arm[(size_t)i].cursor=reverse[(size_t)i].cursor=&p.scopeWrite; arm[(size_t)i].setButtonText(n); reverse[(size_t)i].setButtonText(n); arm[(size_t)i].setName("lane"); reverse[(size_t)i].setName("lane"); arm[(size_t)i].setComponentID("record"); addAndMakeVisible(arm[(size_t)i]); addAndMakeVisible(reverse[(size_t)i]); buttons.push_back(std::make_unique<BA>(p.state,"arm"+n,arm[(size_t)i])); auto& mute=liveMute[(size_t)i]; mute.setName("lane"); mute.setComponentID("liveMute"+n); mute.setButtonText(n); mute.setTooltip("Mute this live input lane"); mute.samples=&p.recordScopes[(size_t)i]; mute.cursor=&p.scopeWrite; addChildComponent(mute); buttons.push_back(std::make_unique<BA>(p.state,"liveMute"+n,mute)); buttons.push_back(std::make_unique<BA>(p.state,"reverse"+n,reverse[(size_t)i])); }
    for(auto* pack:{&levels,&secondaryLevels,&thirdLevels}) for(auto& level:*pack) { addAndMakeVisible(level); level.setSliderStyle(juce::Slider::LinearVertical); level.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); }
    for(auto* pack:{&levels,&secondaryLevels}) for(auto& control:*pack) control.snapControl=[this,slider=&control](double v){ return slider->modulationTarget.startsWith("pitch") ? (double)quantisePitch((float)v,(int)static_cast<TezProcessor*>(getAudioProcessor())->state.getRawParameterValue("pitchScale")->load()) : v; };
    for(int pack=0;pack<3;++pack) { auto* controls=pack==0?&levels:pack==1?&secondaryLevels:&thirdLevels; for(auto& control:*controls) control.showModulationMenu=[this,slider=&control](const juce::String& id){ showModAssignment(id,slider); }; for(auto& control:*controls) control.packGesture=[this,pack](const juce::MouseEvent& e,int phase){handlePackGesture(pack,e,phase);}; }
    for (int i=0;i<8;++i) { auto& menu=inputMenus[(size_t)i]; menu.addItemList({"Main","In 2","In 3","In 4","In 5","In 6","In 7","In 8"},1); menu.setComponentID("inputSource"); menu.setTooltip("Lane input: main or an enabled auxiliary bus"); addChildComponent(menu); combos.push_back(std::make_unique<CA>(p.state,"source"+juce::String(i+1),menu)); }
    clear.setComponentID("rowClear"); clear.setSvg(BinaryData::Clear_svg,BinaryData::Clear_svgSize); addAndMakeVisible(clear); clear.onClick=[&p]{ p.requestClearAll(); }; clear.setTooltip("Clear all eight lanes");
    levelsPack.addItemList({"Playback","Rec Length"},1); levelsPack.setSelectedId(1,juce::dontSendNotification); levelsPack.setComponentID("levelsPack"); addChildComponent(levelsPack); levelsPack.onChange=[this]{ if(selectedPage==1) showPage(1); };
    fixedTake.setButtonText("FINISH FIXED TAKE"); fixedTake.setComponentID("forceFixedTake"); fixedTake.setTooltip("Continue fixed-length takes after the selector leaves"); addChildComponent(fixedTake); buttons.push_back(std::make_unique<BA>(p.state,"forceFixedTake",fixedTake));
    const juce::StringArray tabLabels { "PLAYBACK", "LEVELS", "EFFECTS", "MODULATORS" }; const int tabPages[]{2,1,4,3};
    for(int i=0;i<4;++i) { auto& tab=tabs[(size_t)i]; tab.setButtonText(tabLabels[i]); tab.setComponentID("panel"+juce::String(tabPages[i])); tab.setClickingTogglesState(false); tab.onClick=[this,page=tabPages[i]]{ showPage(page); }; addAndMakeVisible(tab); }
    for(int i=0;i<2;++i) { fxDelaySync[(size_t)i].setTooltip("Synchronise effect time to tempo"); fxDelaySync[(size_t)i].setButtonText("SYNC"); fxDelaySync[(size_t)i].setComponentID("fxDelaySync"+juce::String(i+1)); addChildComponent(fxDelaySync[(size_t)i]); }
    for(auto& type:fxType) { type.addItemList({"Off","Low Pass","High Pass","Band Pass","Delay","Overdrive","Bitcrusher","Reverb","Chorus","Flanger","Phaser","BBD Delay","Reverse Delay"},1); addChildComponent(type); }

    for(int i=0;i<2;++i) { fxType[(size_t)i].setComponentID("fxType"+juce::String(i+1)); fxQ[(size_t)i].setComponentID("fxControl"+juce::String(i+1)); fxExtra[(size_t)i].setComponentID("fxExtra"+juce::String(i+1)); }
    for(auto* bank:{&fxQ,&fxMix,&fxExtra}) for(auto& knob:*bank) { knob.showModulationMenu=[this,slider=&knob](const juce::String& target){ showModAssignment(target,slider); }; addChildComponent(knob); knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); knob.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); }
    modPositionDepth.setComponentID("modPositionDepth"); modPositionDepth.setTooltip("Modulation amount for granular position depth");
    modSelect.addItemList({"Modulator 1","Modulator 2","Modulator 3","Modulator 4"},1); modSelect.setSelectedId(1,juce::dontSendNotification); modSelect.onChange=[this]{ selectModulator(); }; modShape.addItemList({"Sine","Triangle","Saw","Square","Sample & Hold","Table","Steps","Envelope"},1); modShape.setComponentID("modShape"); modShape.onChange=[this]{ updateModView(); }; modSource.processor=&p; modSource.setComponentID("modSource"); modSource.addItemList({"Input 1","Follow Selector","Input 2","Input 3","Input 4","Input 5","Input 6","Input 7","Input 8","Playback 1","Playback 2","Playback 3","Playback 4","Playback 5","Playback 6","Playback 7","Playback 8","Legacy Playback Sum"},1); juce::StringArray divisions; for(auto label:quetz::modulation::masterFxTempoDivisionLabels) divisions.add(label); modDivision.addItemList(divisions,1); modSync.setButtonText("DAW Sync"); modPattern.setButtonText("Edit pattern"); modPattern.onClick=[this]{ updateModView(); };
    modMode.addItemList({"LFO","Table","Steps","Envelope"},1); modMode.setComponentID("modMode"); modMode.onChange=[this]{ const int mode=modMode.getSelectedId(); if(mode==1) { if(modShape.getSelectedId()<1 || modShape.getSelectedId()>5) modShape.setSelectedId(1,juce::sendNotificationSync); } else if(mode>=2 && mode<=4) modShape.setSelectedId(mode+4,juce::sendNotificationSync); }; 
    for(auto* c:{static_cast<juce::Component*>(&modSelect),static_cast<juce::Component*>(&modMode),static_cast<juce::Component*>(&modShape),static_cast<juce::Component*>(&modDivision),static_cast<juce::Component*>(&modSync)}) addChildComponent(c);
    modScope.processor=&p; addChildComponent(modScope); modGraph.processor=&p; addChildComponent(modGraph);
    routeViewport.setViewedComponent(&routeContent,false); routeViewport.setScrollBarsShown(true,false); addChildComponent(routeViewport); addChildComponent(addRouteButton); addRouteButton.setComponentID("textAction");
    for(int i=0;i<8;++i) { auto& row=routeRows[(size_t)i]; routeContent.addAndMakeVisible(row); row.remove.setSvg(BinaryData::DELETE_svg,BinaryData::DELETE_svgSize); row.target.setJustificationType(juce::Justification::centredLeft); row.target.setFont(juce::Font(juce::FontOptions(12.0f))); row.target.setColour(juce::Label::textColourId,juce::Colour(0xffded1b9)); row.target.setComponentID("routeTarget"+juce::String(i+1)); row.depth.setComponentID("routeDepth"+juce::String(i+1)); row.polarity.setComponentID("routePolarity"+juce::String(i+1)); row.remove.setComponentID("routeRemove"+juce::String(i+1)); row.remove.onClick=[this,i]{ auto& state=static_cast<TezProcessor*>(getAudioProcessor())->state; auto* target=state.getParameter("mod"+juce::String(modSelect.getSelectedId())+"Route"+juce::String(i+1)+"Target"); if(target) { target->beginChangeGesture(); target->setValueNotifyingHost(target->convertTo0to1(0)); target->endChangeGesture(); } updateRouteLayout(); }; }
    addRouteButton.onClick=[this]{ juce::PopupMenu menu; menu.setLookAndFeel(&look); const auto names=TezProcessor::modulationTargetNames(); juce::PopupMenu global, pitch, position, inputLevel, outputLevel, playback, fx1, fx2, modulators; const auto ids=TezProcessor::modulationTargetIds(); for(int i=1;i<names.size();++i) { const auto targetId=ids[i]; if((targetId.startsWith("fx1") || targetId.startsWith("fx2")) && juce::CharacterFunctions::isDigit(targetId.getLastCharacter()) && !targetId.contains("Lane")) continue; auto* section=i<=6?&global:i<=14?&pitch:i<=22?&position:i<=30?&inputLevel:i<=38?&outputLevel:i<=58?&global:ids[i].startsWith("fx1")?&fx1:ids[i].startsWith("fx2")?&fx2:ids[i].startsWith("mod")?&modulators:&playback; section->addItem(i,names[i]); } menu.addSubMenu("Global",global); menu.addSubMenu("Pitch",pitch); menu.addSubMenu("Grain Position",position); menu.addSubMenu("Input Level",inputLevel); menu.addSubMenu("Playback Level",outputLevel); menu.addSubMenu("Playback",playback); menu.addSubMenu("FX 1",fx1); menu.addSubMenu("FX 2",fx2); menu.addSubMenu("Modulators",modulators); juce::Component::SafePointer<TezEditor> safe(this); menu.showMenuAsync(juce::PopupMenu::Options().withMinimumWidth(240).withStandardItemHeight(32).withMaximumNumColumns(1).withTargetComponent(&addRouteButton),[safe](int id){ if(!safe || id<=0) return; const auto ids=TezProcessor::modulationTargetIds(); if(id<ids.size()) static_cast<TezProcessor*>(safe->getAudioProcessor())->addModulationRoute(safe->modSelect.getSelectedId()-1,ids[id]); if(safe) safe->updateRouteLayout(); }); };

    previousPlayback.setComponentID("carouselPlaybackPrevious"); nextPlayback.setComponentID("carouselPlaybackNext"); previousPlayback.setTooltip("Previous playback controls"); nextPlayback.setTooltip("Next playback controls"); addChildComponent(previousPlayback); addChildComponent(nextPlayback); previousPlayback.onClick=[this]{ auto& offset=selectedPage==1?levelsPackOffset:playbackPackOffset; if(!currentPacks.isEmpty()) offset=(offset+currentPacks.size()-1)%currentPacks.size(); showPage(selectedPage); }; nextPlayback.onClick=[this]{ auto& offset=selectedPage==1?levelsPackOffset:playbackPackOffset; if(!currentPacks.isEmpty()) offset=(offset+1)%currentPacks.size(); showPage(selectedPage); };
    previousMod.setComponentID("carouselPrevious"); nextMod.setComponentID("carouselNext"); previousMod.setTooltip("Previous modulator"); nextMod.setTooltip("Next modulator");
    addChildComponent(previousMod); addChildComponent(nextMod);
    previousMod.onClick=[this]{ modSelect.setSelectedId(1+(modSelect.getSelectedId()+2)%4,juce::sendNotificationSync); };
    nextMod.onClick=[this]{ modSelect.setSelectedId(1+modSelect.getSelectedId()%4,juce::sendNotificationSync); };
    for(auto* s:{&modRate,&modShapeAmount,&modRecord,&modPlay,&modPositionDepth}) { addChildComponent(*s); s->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s->setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); }
    for(auto* control:{&modRate,&envAttack,&envRelease,&envGain}) control->showModulationMenu=[this,control](const juce::String& target){ showModAssignment(target,control); };
    modRate.setComponentID("modRate"); envAttack.setComponentID("envAttack"); envRelease.setComponentID("envRelease"); envGain.setComponentID("envGain");
    modRate.textFromValueFunction=[](double value) { const int index=juce::jlimit(0,(int)quetz::modulation::masterFxTempoDivisionLabels.size()-1,juce::roundToInt(value)); return juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)index]); };
    modStepCount.setComponentID("modStepCount"); modStepCount.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); modStepCount.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); modStepCount.textFromValueFunction=[](double value){ return juce::String(1+juce::roundToInt(value)); }; modStepCount.onValueChange=[this]{ updateModView(); }; addChildComponent(modStepCount);
    addChildComponent(modPattern); addChildComponent(modSource); modTrigger.addItemList({"Free","Transport","MIDI Note"},1); modTrigger.setComponentID("modTrigger"); modTrigger.onChange=[this]{ updateModView(); }; addChildComponent(modTrigger); modOneShot.setButtonText("One shot"); addChildComponent(modOneShot);; for(auto* s:{&envAttack,&envRelease,&envGain}) { addChildComponent(*s); s->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s->setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); } for(auto& s:modPoints) { addChildComponent(s); s.setSliderStyle(juce::Slider::LinearVertical); s.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); }
    addAndMakeVisible(presetMenu); presetMenu.setComponentID("presetMenu"); presetMenu.setJustificationType(juce::Justification::centred); presetMenu.setColour(juce::ComboBox::textColourId,juce::Colour(0xffe5d9c1)); presetMenu.setTextWhenNothingSelected("PRESETS"); presetMenu.onChange=[this] { const int id=presetMenu.getSelectedId(); if(id==100001) { presetMenu.setSelectedId(presetFiles.indexOf(currentPreset)+1,juce::dontSendNotification); importPreset(); } else if(id==100002) { presetMenu.setSelectedId(presetFiles.indexOf(currentPreset)+1,juce::dontSendNotification); deleteCurrentPreset(); } else if(juce::isPositiveAndBelow(id-1,presetFiles.size())) { const auto file=presetFiles[id-1]; juce::MemoryBlock bytes; if(file.loadFileAsData(bytes)) { getAudioProcessor()->setStateInformation(bytes.getData(),(int)bytes.getSize()); currentPreset=file; presetMenu.setItemEnabled(100002,true); } } };
    presetSave.setComponentID("presetSave"); presetSave.setTooltip("Save the current preset"); addAndMakeVisible(presetSave); presetSave.onClick=[this]{ showSavePresetDialog(); };
    settingsButton.setComponentID("settingsButton"); settingsButton.setTooltip("Open settings"); addAndMakeVisible(settingsButton); settingsButton.onClick=[this]{ showSettingsMenu(); };
    mode.setTooltip("Choose Replace, Overdub or Live Input"); transition.setTooltip("Choose which record lanes receive input as the selector moves"); latch.setTooltip("Disarm a lane after its recording finishes"); maxRecord.setTooltip("Set the maximum duration of a recorded take"); engine.setTooltip("Choose the playback engine"); playCurve.setTooltip("Choose how playback blends or switches between lanes"); grainWindow.setTooltip("Choose the envelope shape of each grain");
    modShape.setTooltip("Choose the modulator shape or type"); modTrigger.setTooltip("Choose what starts the modulator"); modSource.setTooltip("Choose the envelope follower input"); modRate.setTooltip("Set the tempo-synchronised modulator rate"); modStepCount.setTooltip("Set the number of modulation steps"); envAttack.setTooltip("Set how quickly the envelope follower rises"); envRelease.setTooltip("Set how quickly the envelope follower falls"); envGain.setTooltip("Adjust the envelope follower input gain"); modGraph.setTooltip("Edit table points or step values"); addRouteButton.setTooltip("Add a destination for this modulator");
    presetMenu.setTooltip("Choose, import or delete a preset"); for(int i=0;i<4;++i) tabs[(size_t)i].setTooltip("Open "+tabLabels[i].toLowerCase()+" controls");
    for(int i=0;i<8;++i) { arm[(size_t)i].setTooltip("Arm lane "+juce::String(i+1)+" for recording"); reverse[(size_t)i].setTooltip("Reverse playback of lane "+juce::String(i+1)); } for(int i=0;i<2;++i) { fxType[(size_t)i].setTooltip("Choose the effect for slot "+juce::String(i+1)); fxMix[(size_t)i].setTooltip("Blend effect "+juce::String(i+1)+" with its input"); }
    refreshPresets(); if(engineMode()==1) grainPack.setSelectedId(2,juce::dontSendNotification); syncEngineControls(); showPage(2);
}
juce::File TezEditor::presetDirectory() const { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Modularsamples").getChildFile("Tezcatlipoca").getChildFile("Presets"); }
void TezEditor::refreshPresets(const juce::File& selected) {
    presetFiles=presetDirectory().findChildFiles(juce::File::findFiles,false,"*.tezpreset"); presetFiles.sort(); presetMenu.clear(juce::dontSendNotification);
    for(int i=0;i<presetFiles.size();++i) presetMenu.addItem(presetFiles[i].getFileNameWithoutExtension(),i+1);
    if(!presetFiles.isEmpty()) presetMenu.addSeparator(); presetMenu.addItem("Load file...",100001); presetMenu.addItem("Delete current preset...",100002); presetMenu.setItemEnabled(100002,presetFiles.contains(selected));
    currentPreset=selected; const int index=presetFiles.indexOf(selected); presetMenu.setSelectedId(index>=0?index+1:0,juce::dontSendNotification);
}
juce::PopupMenu TezSettingsMenu::create(TezProcessor& processor) {
    auto& state=processor.state; juce::PopupMenu menu;
    menu.addItem(1,"Output limiter",true,state.getRawParameterValue("outputLimiter")->load()>0.5f);
    menu.addItem(2,"Transport lock",true,state.getRawParameterValue("stretchTransportLock")->load()>0.5f);
    menu.addItem(3,"Tooltips",true,state.getRawParameterValue("showTooltips")->load()>0.5f);
    juce::PopupMenu themes; const int current=(int)state.getRawParameterValue("uiTheme")->load(); const int active=current>=4?current:current==3?6:current==2?5:4; const std::array<std::pair<int,const char*>,3> schemes{{{6,"Graphic Red"},{5,"Codex"},{4,"Obsidian"}}}; for(const auto& option:schemes) themes.addItem(10+option.first,option.second,true,active==option.first); menu.addSubMenu("Colour scheme",themes);
    return menu;
}
void TezSettingsMenu::toggle(TezProcessor& processor,int id) {
    if(id>=10 && id<=16 && id!=11) { if(auto* p=processor.state.getParameter("uiTheme")) { p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1((float)(id-10))); p->endChangeGesture(); } return; }
    if(id<1 || id>3) return; const char* parameterId=id==1?"outputLimiter":id==2?"stretchTransportLock":"showTooltips"; if(auto* parameter=processor.state.getParameter(parameterId)) { parameter->beginChangeGesture(); parameter->setValueNotifyingHost(parameter->getValue()>0.5f?0.0f:1.0f); parameter->endChangeGesture(); }
}
void TezEditor::showSettingsMenu() {
    auto menu=TezSettingsMenu::create(*static_cast<TezProcessor*>(getAudioProcessor())); menu.setLookAndFeel(&look); juce::Component::SafePointer<TezEditor> safe(this); menu.showMenuAsync(juce::PopupMenu::Options().withMinimumWidth(240).withStandardItemHeight(32).withTargetComponent(&settingsButton),[safe](int id) { if(safe) TezSettingsMenu::toggle(*static_cast<TezProcessor*>(safe->getAudioProcessor()),id); });
}

bool TezPresetFile::save(TezProcessor& processor,const juce::File& file) { juce::MemoryBlock bytes; processor.getStateInformation(bytes); return file.replaceWithData(bytes.getData(),bytes.getSize()); }
void TezEditor::showSavePresetDialog() {
    auto* dialog=new juce::AlertWindow("SAVE PRESET","Enter a preset name.",juce::MessageBoxIconType::NoIcon,this); saveDialog=dialog; dialog->setComponentID("presetSaveDialog"); dialog->setLookAndFeel(&look); dialog->setColour(juce::AlertWindow::textColourId,juce::Colour(0xffe5d9c1)); dialog->addTextEditor("name",currentPreset==juce::File()?juce::String():currentPreset.getFileNameWithoutExtension(),"NAME"); dialog->addButton("Save",1,juce::KeyPress(juce::KeyPress::returnKey)); dialog->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
    if(auto* input=dialog->getTextEditor("name")) { input->setFont(tezFont(15.0f)); input->setColour(juce::TextEditor::backgroundColourId,juce::Colour(0xff11110f)); input->setColour(juce::TextEditor::textColourId,juce::Colour(0xffe5d9c1)); input->setColour(juce::TextEditor::outlineColourId,juce::Colour(0xff675c4f)); input->setColour(juce::TextEditor::focusedOutlineColourId,juce::Colour(0xffd5a36e)); input->setColour(juce::CaretComponent::caretColourId,juce::Colour(0xffd5a36e)); }
    if(auto* button=dialog->getButton(0)) button->setComponentID("presetDialogSave"); if(auto* button=dialog->getButton(1)) button->setComponentID("presetDialogCancel");
    juce::Component::SafePointer<TezEditor> safe(this); juce::Component::SafePointer<juce::AlertWindow> window(dialog); dialog->enterModalState(true,juce::ModalCallbackFunction::create([safe,window](int result) { if(safe && window && result==1) safe->saveNamedPreset(window->getTextEditorContents("name")); }),true);
}
void TezEditor::saveNamedPreset(const juce::String& input) {
    const auto name=juce::File::createLegalFileName(input.trim()); if(name.isEmpty() || name=="." || name=="..") { juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Save preset","Please enter a preset name.","OK",this); return; }
    const auto dir=presetDirectory(); if(!dir.isDirectory() && !dir.createDirectory()) { juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Save preset","Could not create the preset folder.","OK",this); return; }
    const auto file=dir.getChildFile(name).withFileExtension("tezpreset"); juce::Component::SafePointer<TezEditor> safe(this); auto write=[safe,file] { if(!safe) return; if(TezPresetFile::save(*static_cast<TezProcessor*>(safe->getAudioProcessor()),file)) safe->refreshPresets(file); else juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Save preset","Could not save the preset.","OK",safe.getComponent()); };
    if(file.existsAsFile()) juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::WarningIcon,"Replace preset?","A preset named "+name+" already exists.","Replace","Cancel",this,juce::ModalCallbackFunction::create([write](int result){ if(result==1) write(); })); else write();
}
void TezEditor::importPreset() { presetChooser=std::make_unique<juce::FileChooser>("Load preset",presetDirectory(),"*.tezpreset"); juce::Component::SafePointer<TezEditor> safe(this); presetChooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[safe](const juce::FileChooser& chooser){ if(!safe) return; const auto file=chooser.getResult(); juce::MemoryBlock bytes; if(file!=juce::File() && file.loadFileAsData(bytes)) { safe->getAudioProcessor()->setStateInformation(bytes.getData(),(int)bytes.getSize()); safe->refreshPresets(file); } }); }
void TezEditor::deleteCurrentPreset() { const auto file=currentPreset; if(file==juce::File() || !file.existsAsFile()) return; juce::Component::SafePointer<TezEditor> safe(this); juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::WarningIcon,"Delete preset?","Delete "+file.getFileNameWithoutExtension()+"?","Delete","Cancel",this,juce::ModalCallbackFunction::create([safe,file](int result){ if(safe && result==1 && file.deleteFile()) safe->refreshPresets(); })); }

int TezEditor::engineMode() const { auto& state=static_cast<TezProcessor*>(getAudioProcessor())->state; if((int)state.getRawParameterValue("mode")->load()==2) return (int)state.getRawParameterValue("liveEngine")->load()==1?1:0; const int mode=(int)state.getRawParameterValue("engine")->load(); return mode==5?3:mode; }
void TezEditor::selectEngineMode(int mode) { auto& state=static_cast<TezProcessor*>(getAudioProcessor())->state; if(auto* parameter=state.getParameter("engine")) parameter->setValueNotifyingHost(parameter->convertTo0to1((float)mode)); syncEngineControls(); if(selectedPage==2) showPage(2); }
void TezEditor::syncEngineControls() { auto& state=static_cast<TezProcessor*>(getAudioProcessor())->state; const bool live=(int)state.getRawParameterValue("mode")->load()==2; for(size_t i=0;i<arm.size();++i) { arm[i].setVisible(!live); liveMute[i].setVisible(live); } if(live!=engineMenuLive) { engineMenuLive=live; engine.clear(juce::dontSendNotification); engine.addItemList(live?juce::StringArray{"Mix","Granular","Pitch Shift"}:juce::StringArray{"Tape","Granular","Stretch"},1); } const int mode=engineMode(); engine.setSelectedId(live?(int)state.getRawParameterValue("liveEngine")->load()+1:mode==0?1:(mode==1 || mode==3)?2:(mode==2 || mode==4)?3:4,juce::dontSendNotification); scrubSwitch.setToggleState(!live && mode==4,juce::dontSendNotification); stretchFreeze.setToggleState(!live && mode==4,juce::dontSendNotification); scanSwitch.setToggleState(!live && mode==3,juce::dontSendNotification); }

void TezEditor::timerCallback()
{
    const int selectedTheme=(int)static_cast<TezProcessor*>(getAudioProcessor())->state.getRawParameterValue("uiTheme")->load(); if(appliedTheme!=selectedTheme) { look.setTheme(selectedTheme); appliedTheme=selectedTheme; for(auto* component:getChildren()) if(auto* menu=dynamic_cast<juce::ComboBox*>(component)) menu->setColour(juce::ComboBox::textColourId,look.themed(0xffe5d9c1)); const auto icon=look.themed(0xffded1b9); clear.setIconColour(icon); for(auto& row:routeRows) { row.remove.setIconColour(icon); row.target.setColour(juce::Label::textColourId,look.themed(0xffded1b9)); row.target.setFont(look.uiFont(12.0f)); row.depth.setColour(juce::Slider::thumbColourId,look.themed(0xffd5a36e)); row.depth.setColour(juce::Slider::trackColourId,look.themed(0xff8d6d51)); row.depth.setColour(juce::Slider::textBoxTextColourId,look.themed(0xffe5d9c1)); row.polarity.getProperties().set("themeAccent",(int)look.themed(0xffd5a36e).getARGB()); } const int scope=look.theme==2?(int)0xff81562f:(int)look.themed(0xffffc983).getARGB(); for(auto& lane:arm) lane.getProperties().set("scopeColour",scope); for(auto& lane:reverse) lane.getProperties().set("scopeColour",scope); for(auto& lane:liveMute) lane.getProperties().set("scopeColour",scope); sendLookAndFeelChange(); resized(); repaint(); }
    const bool tooltipsEnabled=static_cast<TezProcessor*>(getAudioProcessor())->state.getRawParameterValue("showTooltips")->load()>0.5f; if(tooltipsEnabled && !tooltipWindow) tooltipWindow=std::make_unique<juce::TooltipWindow>(this,1000); else if(!tooltipsEnabled && tooltipWindow) tooltipWindow.reset();
    syncEngineControls(); auto* processor=static_cast<TezProcessor*>(getAudioProcessor()); static const auto targetIds=TezProcessor::modulationTargetIds(); for(auto* child:getChildren()) if(auto* slider=dynamic_cast<TezSlider*>(child)) { if(slider==&record || slider==&play) continue; const int index=targetIds.indexOf(slider->modulationTarget); slider->modulationPosition=index>0 && index<(int)processor->modulationPositions.size()?&processor->modulationPositions[(size_t)index]:nullptr; if(slider->isVisible() && slider->modulationPosition) slider->repaint(); } record.repaint(); play.repaint(); for(auto& b:arm) b.repaint(); for(auto& b:liveMute) b.repaint(); for(auto& b:reverse) b.repaint();
    if(selectedPage==2) { if(lastShownRecordMode!=(int)static_cast<TezProcessor*>(getAudioProcessor())->state.getRawParameterValue("mode")->load() || lastShownEngine!=engineMode() || (lastShownRecordMode==2 && lastShownLiveKind!=(int)static_cast<TezProcessor*>(getAudioProcessor())->state.getRawParameterValue("liveEngine")->load()) || ((engineMode()==0 || engineMode()==6) && lastShownTapeSync!=tapeSync.getToggleState())) showPage(2); repaint(); return; }
    if(selectedPage==4) { auto& state=static_cast<TezProcessor*>(getAudioProcessor())->state; if(lastShownFxType[0]!=(int)state.getRawParameterValue("fx1Type")->load() || lastShownFxType[1]!=(int)state.getRawParameterValue("fx2Type")->load() || ((lastShownFxType[0]==4 || (lastShownFxType[0]>=8 && lastShownFxType[0]<=12)) && lastShownFxSync[0]!=(int)state.getRawParameterValue(fxSyncName(1,lastShownFxType[0]))->load()) || ((lastShownFxType[1]==4 || (lastShownFxType[1]>=8 && lastShownFxType[1]<=12)) && lastShownFxSync[1]!=(int)state.getRawParameterValue(fxSyncName(2,lastShownFxType[1]))->load())) showPage(4); return; }
    if(selectedPage==3) { updateRouteLayout(); if(modShape.getSelectedId()==6 && modSelect.getSelectedId()>0) { auto* count=static_cast<TezProcessor*>(getAudioProcessor())->state.getRawParameterValue("mod"+juce::String(modSelect.getSelectedId())+"TableCount"); if(count) modGraph.configure(modSelect.getSelectedId()-1,false,juce::jlimit(2,16,(int)count->load())); } modScope.repaint(); modGraph.repaint(); return; }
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
    endPackGestures(); endGlobalSizeGesture(); selectedPage=juce::jlimit(1,4,which); lastShownEngine=engineMode(); lastShownRecordMode=(int)static_cast<TezProcessor*>(getAudioProcessor())->state.getRawParameterValue("mode")->load(); lastShownLiveKind=(int)static_cast<TezProcessor*>(getAudioProcessor())->state.getRawParameterValue("liveEngine")->load(); lastShownTapeSync=tapeSync.getToggleState(); packAttachments.clear(); grainGlobalSizeAttachment.reset(); fxTypeAttachments.clear(); fxControlAttachments.clear(); fxButtonAttachments.clear();
    const int mode=engineMode(); const bool mod=selectedPage==3, fx=selectedPage==4, granular=selectedPage==2 && mode==1, stretch=selectedPage==2 && mode==2, hybrid=selectedPage==2 && mode==3, scrub=selectedPage==2 && mode==4, tape=selectedPage==2 && mode==0 && lastShownRecordMode!=2, normalSync=tape && tapeSync.getToggleState(); const bool syncedPitch=(tape || normalSync) && tapeSync.getToggleState(); const bool grainMode=granular || hybrid, sizePack=(granular || hybrid) && (lastShownRecordMode==2 || grainPack.getSelectedId()==2); const bool sync=grainSync.getToggleState(); auto& state=static_cast<TezProcessor*>(getAudioProcessor())->state;
    const int tabPages[]{2,1,4,3}; for(int i=0;i<4;++i) { tabs[(size_t)i].setToggleState(tabPages[i]==selectedPage,juce::dontSendNotification); tabs[(size_t)i].setColour(juce::TextButton::buttonColourId,tabPages[i]==selectedPage?juce::Colour(0xff594638):juce::Colour(0xff191918)); tabs[(size_t)i].setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff594638)); }
    const bool hasThreePlayback=selectedPage==2 && (granular || stretch || hybrid || scrub || tape); if(!hasThreePlayback) playbackPackOffset=0; previousPlayback.setVisible(hasThreePlayback && playbackPackOffset>0); nextPlayback.setVisible(hasThreePlayback && playbackPackOffset==0);
    const bool recordLengthPack=selectedPage==1 && levelsPack.getSelectedId()==2; const bool live=lastShownRecordMode==2; const int liveKind=(int)state.getRawParameterValue("liveEngine")->load(); const int type1=(int)state.getRawParameterValue("fx1Type")->load(), type2=(int)state.getRawParameterValue("fx2Type")->load(); const bool fx1Delay=fx && (type1==4 || type1==11 || type1==12), fx2Delay=fx && (type2==4 || type2==11 || type2==12); if(fx) { lastShownFxType[0]=(int)state.getRawParameterValue("fx1Type")->load(); lastShownFxType[1]=(int)state.getRawParameterValue("fx2Type")->load(); lastShownFxSync[0]=(int)state.getRawParameterValue(fxSyncName(1,lastShownFxType[0]))->load(); lastShownFxSync[1]=(int)state.getRawParameterValue(fxSyncName(2,lastShownFxType[1]))->load(); }
    for(int i=0;i<8;++i) {
        auto& first=levels[(size_t)i]; auto& second=secondaryLevels[(size_t)i]; auto& third=thirdLevels[(size_t)i]; first.effectiveValue={}; second.effectiveValue={}; third.effectiveValue={}; third.setComponentID("packC"+juce::String(i+1)); third.setVisible(hasThreePlayback && playbackPackOffset==1); first.setComponentID("packA"+juce::String(i+1)); second.setComponentID("packB"+juce::String(i+1)); first.setVisible(!mod && !(live && selectedPage==2 && liveKind==0) && !(hasThreePlayback && playbackPackOffset==1)); second.setVisible(!mod && !(live && selectedPage==2 && liveKind==0)); second.setEnabled(true);
        if(!mod) {
            const auto n=juce::String(i+1);
            const auto firstID=selectedPage==1?"level"+n:syncedPitch?"tapeDivision"+n:selectedPage==2?"pitch"+n:fx1Delay?("fx1"+juce::String(type1==11?"Bbd":type1==12?"Reverse":"Delay")+(lastShownFxSync[0]?"Time":"Ms")+n):lastShownFxType[0]==5?"fx1Drive"+n:lastShownFxType[0]==6?"fx1Bits"+n:lastShownFxType[0]==7?"fx1ReverbSize"+n:(lastShownFxType[0]>=8 && lastShownFxType[0]<=10)?("fx1"+juce::String(lastShownFxType[0]==8?"Chorus":lastShownFxType[0]==9?"Flanger":"Phaser")+(lastShownFxSync[0]?"Rate":"Ms")+n):"fx1Cut"+n;
            const auto secondID=selectedPage==1?(recordLengthPack?"recordLength"+n:"laneOutput"+n):(selectedPage==2 && live && liveKind==2)?"liveWindow"+n:tape?"tapeDrift"+n:scrub?"grainPosition"+n:sizePack?(sync?"grainSize"+n:"grainMs"+n):(stretch || hybrid || scrub || granular)?"stretchRateDivision"+n:selectedPage==2?"playLength"+n:fx2Delay?("fx2"+juce::String(type2==11?"Bbd":type2==12?"Reverse":"Delay")+(lastShownFxSync[1]?"Time":"Ms")+n):lastShownFxType[1]==5?"fx2Drive"+n:lastShownFxType[1]==6?"fx2Bits"+n:lastShownFxType[1]==7?"fx2ReverbSize"+n:(lastShownFxType[1]>=8 && lastShownFxType[1]<=10)?("fx2"+juce::String(lastShownFxType[1]==8?"Chorus":lastShownFxType[1]==9?"Flanger":"Phaser")+(lastShownFxSync[1]?"Rate":"Ms")+n):"fx2Cut"+n;
            first.textFromValueFunction=syncedPitch?std::function<juce::String(double)>([](double value){return juce::String(tapeDivisionLabels[(size_t)juce::jlimit(0,25,(int)std::round(value))]);}):nullptr;
            if(fx1Delay || (fx && lastShownFxType[0]>=8 && lastShownFxType[0]<=10)) first.textFromValueFunction=lastShownFxSync[0]?std::function<juce::String(double)>([](double value){return juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)(3+juce::jlimit(0,20,(int)std::round(value)))]);}):std::function<juce::String(double)>([](double value){return juce::String(value,1)+" ms";});
            if(fx2Delay || (fx && lastShownFxType[1]>=8 && lastShownFxType[1]<=10)) second.textFromValueFunction=lastShownFxSync[1]?std::function<juce::String(double)>([](double value){return juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)(3+juce::jlimit(0,20,(int)std::round(value)))]);}):std::function<juce::String(double)>([](double value){return juce::String(value,1)+" ms";}); else if(selectedPage==2 && live && liveKind==2) second.textFromValueFunction=[](double value){ return juce::String(quetz::modulation::tempoDivisionLabels[(size_t)(12+juce::jlimit(0,6,(int)std::round(value)))]); }; else if(tape) second.textFromValueFunction=nullptr; else if(scrub) second.textFromValueFunction=nullptr; else if(sizePack && sync) second.textFromValueFunction=[](double value){return juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)juce::jlimit(0,23,(int)std::round(value))]);}; else if(sizePack) second.textFromValueFunction=[](double value){return juce::String(value,1)+" ms";}; else if(stretch || hybrid || scrub || granular) second.textFromValueFunction=[](double value){return juce::String(stretchDivisionLabels[(size_t)juce::jlimit(0,12,(int)std::round(value))]);}; else if(recordLengthPack) second.textFromValueFunction=[](double value){const int choice=juce::jlimit(0,24,(int)std::round(value)); return choice==0?juce::String("Visit"):juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)(choice-1)]);}; else if(selectedPage==1) second.textFromValueFunction=nullptr; else if(!fx) second.textFromValueFunction=[which](double value){const int choice=juce::jlimit(0,24,(int)std::round(value)); return choice==0?juce::String(which==1?"Visit":"Full"):juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)(choice-1)]);}; else second.textFromValueFunction=nullptr;
            const auto allowed=TezProcessor::modulationTargetIds(); first.modulationTarget=fx?"fx1Lane"+n:allowed.contains(firstID)?firstID:juce::String(); second.modulationTarget=fx?"fx2Lane"+n:allowed.contains(secondID)?secondID:juce::String();
            packGestures[0].parameters[(size_t)i]=state.getParameter(firstID); packGestures[1].parameters[(size_t)i]=state.getParameter(secondID); if(fx) { if(auto* parameter=state.getParameter(firstID)) first.setTooltip("Adjust "+parameter->getName(80)); if(auto* parameter=state.getParameter(secondID)) second.setTooltip("Adjust "+parameter->getName(80)); } const auto thirdID=(granular || hybrid)?"grainPosition"+n:"playLength"+n; third.modulationTarget=allowed.contains(thirdID)?thirdID:juce::String(); third.textFromValueFunction=(stretch || scrub || tape)?std::function<juce::String(double)>([](double value){const int choice=juce::jlimit(0,24,(int)std::round(value)); return choice==0?juce::String("Full"):juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)(choice-1)]);}):nullptr; packGestures[2].parameters[(size_t)i]=(granular || stretch || hybrid || scrub || tape)?state.getParameter(thirdID):nullptr; packAttachments.push_back(std::make_unique<SA>(state,firstID,first)); packAttachments.push_back(std::make_unique<SA>(state,secondID,second));
            if(fx) for(int slot=0;slot<2;++slot) { auto& control=slot==0?first:second; const int type=lastShownFxType[(size_t)slot]; const bool fxSync=lastShownFxSync[(size_t)slot]!=0; auto* depthControl=&fxDepth[(size_t)slot]; control.effectiveValue=[type,fxSync,depthControl](double v) { const double d=depthControl->getValue(); if(type>=1 && type<=3) return 20.0*std::pow(v/20.0,d); if(type==5 || type==7) return v*d; if(type==6) return (double)tez::fx::scaleBits((float)v,(float)d); if(type==4 || (type>=8 && type<=12)) { if(fxSync) return (double)tez::fx::scaleSyncedDivision(juce::roundToInt(v),(float)d); const double floor=type==4 || type>=11?1.0:5.0; return floor+(v-floor)*d; } return v; }; }
            if(granular || stretch || hybrid || scrub || tape) packAttachments.push_back(std::make_unique<SA>(state,thirdID,third));
        }
    }
    for(auto& menu:inputMenus) menu.setVisible(selectedPage==1); levelsPack.setVisible(false); fixedTake.setVisible(selectedPage==1);
    liveFeedback.setVisible(selectedPage==2 && live && liveKind!=0);
    tapeSync.setVisible(tape); tapeLag.setVisible(tape); tapeDirt.setVisible(selectedPage==1); tapeQuality.setVisible(selectedPage==1); tapeFeedback.setVisible(selectedPage==1); tapeDivisionDepth.setVisible(syncedPitch && (!hasThreePlayback || playbackPackOffset==0)); tapeDriftDepth.setVisible(tape);
    scrubSwitch.setVisible(false); stretchFreeze.setVisible(stretch || scrub); scanSwitch.setVisible(!live && (granular || hybrid)); grainPack.setVisible(false); scrubQuality.setVisible(scrub); grainStretchFreeze.setVisible(hybrid); grainGlobalSize.setVisible(false);
    if(grainMode && !sizePack) { grainGlobalSizeAttachment=std::make_unique<SA>(state,sync?"grainSize1":"grainMs1",grainGlobalSize); if(sync) grainGlobalSize.textFromValueFunction=[](double value){return juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)juce::jlimit(0,23,(int)std::round(value))]);}; else grainGlobalSize.textFromValueFunction=[](double value){return juce::String(value,1)+" ms";}; }
    lanePanSpread.setVisible(selectedPage==2 && !grainMode); laneDetuneSpread.setVisible(selectedPage==2 && !grainMode); grainDensity.setVisible(grainMode); grainWindow.setVisible(grainMode); grainMax.setVisible(grainMode); grainSync.setVisible(grainMode); panSpread.setVisible(grainMode); detuneSpread.setVisible(grainMode); sizeDepth.setVisible(sizePack); positionDepth.setVisible((grainMode && playbackPackOffset==1) || scrub); stretchSpeedDepth.setVisible((grainMode && !sizePack) || stretch); pitchDepth.setVisible(selectedPage==2 && !syncedPitch && !(live && liveKind==0) && (!hasThreePlayback || playbackPackOffset==0)); pitchScale.setVisible(selectedPage==2 && !syncedPitch && !(live && liveKind==0)); inputDepth.setVisible(selectedPage==1); laneOutputDepth.setVisible(selectedPage==1 && !recordLengthPack); recordLengthDepth.setVisible(recordLengthPack); playLengthDepth.setVisible((stretch || scrub || tape) && playbackPackOffset==1); for(auto& d:fxDepth) d.setVisible(fx);
    pitchMinimum.setVisible(false); tapeDivisionMinimum.setVisible(false);
    currentPacks.clear();
    if(selectedPage==1) currentPacks.addArray({"INPUT LEVEL","PLAYBACK LEVEL","RECORD LENGTH"});
    else if(selectedPage==2 && !(live && liveKind==0)) {
        currentPacks.add("PITCH");
        if(live && liveKind==2) currentPacks.add("WINDOW SIZE");
        else if(grainMode) { currentPacks.add("GRAIN SIZE"); if(!live) currentPacks.add("SPEED"); currentPacks.add("POSITION"); }
        else if(stretch || scrub) currentPacks.addArray({"SPEED","POSITION","PLAYBACK LENGTH"});
        else if(tape) currentPacks.addArray({"DRIFT","PLAYBACK LENGTH"});
        else currentPacks.add("PLAYBACK LENGTH");
    }
    const bool carousel=currentPacks.size()>2; auto& offset=selectedPage==1?levelsPackOffset:playbackPackOffset;
    if(!currentPacks.isEmpty()) offset%=currentPacks.size(); else offset=0;
    previousPlayback.setVisible(carousel); nextPlayback.setVisible(carousel);
    const bool inputPackShown=selectedPage==1 && !currentPacks.isEmpty() && (currentPacks[offset%currentPacks.size()]=="INPUT LEVEL" || currentPacks[(offset+1)%currentPacks.size()]=="INPUT LEVEL"); for(auto& menu:inputMenus) menu.setVisible(inputPackShown);
    auto packShown=[&](const char* name) { return selectedPage==2 && !currentPacks.isEmpty() && (currentPacks[offset%currentPacks.size()]==name || currentPacks[(offset+1)%currentPacks.size()]==name); };
    pitchScale.setVisible(packShown("PITCH") && !syncedPitch); grainWindow.setVisible(grainMode && packShown("GRAIN SIZE")); grainMax.setVisible(grainMode && packShown("GRAIN SIZE")); scrubQuality.setVisible(scrub && packShown("POSITION"));
    if(selectedPage==1 || selectedPage==2) {
        packAttachments.clear();
        for(auto* depth:{&pitchDepth,&sizeDepth,&positionDepth,&stretchSpeedDepth,&tapeDivisionDepth,&tapeDriftDepth,&inputDepth,&laneOutputDepth,&recordLengthDepth,&playLengthDepth}) depth->setVisible(false);
        for(int side=0;side<2;++side) {
            auto& controls=side==0?levels:secondaryLevels;
            const auto name=currentPacks.isEmpty()?juce::String():currentPacks[(offset+side)%currentPacks.size()];
            TezSlider* depth=name=="INPUT LEVEL"?&inputDepth:name=="PLAYBACK LEVEL"?&laneOutputDepth:name=="RECORD LENGTH"?&recordLengthDepth:name=="PITCH"?(syncedPitch?&tapeDivisionDepth:&pitchDepth):name=="GRAIN SIZE"?&sizeDepth:name=="SPEED"?&stretchSpeedDepth:name=="POSITION"?&positionDepth:name=="DRIFT"?&tapeDriftDepth:name=="PLAYBACK LENGTH"?&playLengthDepth:nullptr;
            if(depth) depth->setVisible(true); if(name=="PITCH") (syncedPitch?tapeDivisionMinimum:pitchMinimum).setVisible(true);
            for(int i=0;i<8;++i) {
                const auto n=juce::String(i+1); auto& slider=controls[(size_t)i];
                const auto id=name=="INPUT LEVEL"?"level"+n:name=="PLAYBACK LEVEL"?"laneOutput"+n:name=="RECORD LENGTH"?"recordLength"+n:name=="PITCH"?(syncedPitch?"tapeDivision"+n:"pitch"+n):name=="GRAIN SIZE"?(sync?"grainSize"+n:"grainMs"+n):name=="SPEED"?"stretchRateDivision"+n:name=="POSITION"?"grainPosition"+n:name=="DRIFT"?"tapeDrift"+n:name=="PLAYBACK LENGTH"?"playLength"+n:name=="WINDOW SIZE"?"liveWindow"+n:juce::String();
                slider.setVisible(id.isNotEmpty()); slider.setEnabled(name!="SPEED" || (grainMode?hybrid:!scrub)); slider.setTooltip(name=="SPEED" && grainMode && !hybrid?"Speed is active when Scan is enabled":name=="SPEED" && scrub?"Speed is paused while Freeze is enabled":name.toLowerCase()+" for lane "+n); slider.modulationTarget=TezProcessor::modulationTargetIds().contains(id)?id:juce::String();
                slider.textFromValueFunction=nullptr;
                if(name=="RECORD LENGTH" || name=="PLAYBACK LENGTH") slider.textFromValueFunction=[name](double v){ const int choice=juce::jlimit(0,24,(int)std::round(v)); return choice==0?juce::String(name=="RECORD LENGTH"?"Visit":"Full"):juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)(choice-1)]); };
                else if(name=="PITCH" && syncedPitch) slider.textFromValueFunction=[](double v){return juce::String(tapeDivisionLabels[(size_t)juce::jlimit(0,25,(int)std::round(v))]);}; else if(name=="SPEED") slider.textFromValueFunction=[](double v){return juce::String(stretchDivisionLabels[(size_t)juce::jlimit(0,12,(int)std::round(v))]);};
                else if(name=="GRAIN SIZE" && sync) slider.textFromValueFunction=[](double v){return juce::String(quetz::modulation::masterFxTempoDivisionLabels[(size_t)juce::jlimit(0,23,(int)std::round(v))]);};
                else if(name=="GRAIN SIZE") slider.textFromValueFunction=[](double v){return juce::String(v,1)+" ms";};
                else if(name=="WINDOW SIZE") slider.textFromValueFunction=[](double v){return juce::String(quetz::modulation::tempoDivisionLabels[(size_t)(12+juce::jlimit(0,6,(int)std::round(v)))]);};
                packGestures[(size_t)side].parameters[(size_t)i]=state.getParameter(id);
                if(id.isNotEmpty()) packAttachments.push_back(std::make_unique<SA>(state,id,slider));
                if(name=="PITCH" && !syncedPitch) slider.textFromValueFunction=[](double value){return juce::String(value,1)+" st";};
                if(depth) slider.effectiveValue=[this,name,depth,syncedPitch,sync](double v) { const double d=name=="PITCH"?juce::jmax(depth->getValue(),syncedPitch?tapeDivisionMinimum.getValue()/25.0:pitchMinimum.getValue()/24.0):depth->getValue(); if(name=="PITCH" && !syncedPitch) return juce::jmax(pitchMinimum.getValue(),(double)quantisePitch((float)(v*d),(int)static_cast<TezProcessor*>(getAudioProcessor())->state.getRawParameterValue("pitchScale")->load())); if(name=="INPUT LEVEL" || name=="PLAYBACK LEVEL" || name=="DRIFT") return v*d; if(name=="POSITION") return v*d; if(name=="GRAIN SIZE") return sync?(double)juce::roundToInt(v*d):1.0+(v-1.0)*d; if(name=="PITCH" && syncedPitch) return juce::jmax(tapeDivisionMinimum.getValue(),(double)juce::roundToInt(v*d)); if(name=="SPEED") return (double)juce::roundToInt(v*d); if(name=="RECORD LENGTH" || name=="PLAYBACK LENGTH") { if(v<0.5) return 0.0; const int scaled=juce::roundToInt((v-1.0)*d)+1; if(name=="RECORD LENGTH") { auto* processor=static_cast<TezProcessor*>(getAudioProcessor()); const float max=processor->state.getRawParameterValue("maxRecord")->load(); const double tempo=processor->recordingTempo.load(std::memory_order_relaxed); return (double)quetz::modulation::fittingRecordChoice(scaled,tempo>0.0?tempo:120.0,max<0.5f?5.0:max<1.5f?10.0:30.0); } return (double)scaled; } return v; };
                thirdLevels[(size_t)i].setVisible(false);
            }
        }
    }
    fxPosition.setVisible(false); for(int i=0;i<2;++i) { fxDelaySync[(size_t)i].setVisible(fx && (lastShownFxType[(size_t)i]==4 || (lastShownFxType[(size_t)i]>=8 && lastShownFxType[(size_t)i]<=12))); fxType[(size_t)i].setVisible(fx); fxExtra[(size_t)i].setVisible(fx && (lastShownFxType[(size_t)i]==7 || (lastShownFxType[(size_t)i]>=9 && lastShownFxType[(size_t)i]<=10))); fxQ[(size_t)i].setVisible(fx); fxMix[(size_t)i].setVisible(fx); if(fx) { const auto id="fx"+juce::String(i+1); fxQ[(size_t)i].modulationTarget=id+(lastShownFxType[(size_t)i]==4?"DelayFeedback":lastShownFxType[(size_t)i]==11?"BbdFeedback":lastShownFxType[(size_t)i]==12?"ReverseFeedback":lastShownFxType[(size_t)i]==5?"DriveTone":lastShownFxType[(size_t)i]==6?"CrushRate":lastShownFxType[(size_t)i]==7?"ReverbDecay":lastShownFxType[(size_t)i]==8?"ChorusRange":lastShownFxType[(size_t)i]==9?"FlangerDepth":lastShownFxType[(size_t)i]==10?"PhaserDepth":"Q"); fxMix[(size_t)i].modulationTarget=id+"Mix"; fxExtra[(size_t)i].modulationTarget=id+(lastShownFxType[(size_t)i]==7?"ReverbDamping":lastShownFxType[(size_t)i]==9?"FlangerFeedback":"PhaserFeedback"); for(auto* knob:{&fxQ[(size_t)i],&fxExtra[(size_t)i]}) if(auto* parameter=state.getParameter(knob->modulationTarget)) knob->setTooltip("Adjust "+parameter->getName(80)); fxButtonAttachments.push_back(std::make_unique<BA>(state,fxSyncName(i+1,lastShownFxType[(size_t)i]),fxDelaySync[(size_t)i])); fxTypeAttachments.push_back(std::make_unique<CA>(state,id+"Type",fxType[(size_t)i])); fxControlAttachments.push_back(std::make_unique<SA>(state,id+(lastShownFxType[(size_t)i]==4?"DelayFeedback":lastShownFxType[(size_t)i]==11?"BbdFeedback":lastShownFxType[(size_t)i]==12?"ReverseFeedback":lastShownFxType[(size_t)i]==5?"DriveTone":lastShownFxType[(size_t)i]==6?"CrushRate":lastShownFxType[(size_t)i]==7?"ReverbDecay":lastShownFxType[(size_t)i]==8?"ChorusRange":lastShownFxType[(size_t)i]==9?"FlangerDepth":lastShownFxType[(size_t)i]==10?"PhaserDepth":"Q"),fxQ[(size_t)i])); fxControlAttachments.push_back(std::make_unique<SA>(state,id+"Mix",fxMix[(size_t)i])); if(lastShownFxType[(size_t)i]==7 || (lastShownFxType[(size_t)i]>=9 && lastShownFxType[(size_t)i]<=10)) fxControlAttachments.push_back(std::make_unique<SA>(state,id+(lastShownFxType[(size_t)i]==7?"ReverbDamping":lastShownFxType[(size_t)i]==9?"FlangerFeedback":"PhaserFeedback"),fxExtra[(size_t)i])); } }
    for(auto* c:{static_cast<juce::Component*>(&modSelect),static_cast<juce::Component*>(&modShape),static_cast<juce::Component*>(&modDivision),static_cast<juce::Component*>(&modSync),static_cast<juce::Component*>(&modRate),static_cast<juce::Component*>(&modShapeAmount),static_cast<juce::Component*>(&modRecord),static_cast<juce::Component*>(&modPlay),static_cast<juce::Component*>(&modPositionDepth)}) c->setVisible(mod);
    previousMod.setVisible(mod); nextMod.setVisible(mod); modPattern.setVisible(mod); if(mod) selectModulator(); updateModView(); resized(); repaint();
}
void TezEditor::endGlobalSizeGesture() { if(!globalSizeDragging) return; globalSizeDragging=false; auto& state=static_cast<TezProcessor*>(getAudioProcessor())->state; const auto prefix=globalSizeSync?"grainSize":"grainMs"; for(int i=2;i<=8;++i) if(auto* p=state.getParameter(prefix+juce::String(i))) p->endChangeGesture(); }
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
    for(size_t i=0;i<8;++i) { auto& slider=controls[i]; auto* parameter=gesture.parameters[i]; if(!parameter || !slider.isVisible()) continue; const auto bounds=slider.getBounds().toFloat(); const bool under=point.x>=bounds.getX() && point.x<bounds.getRight(); const float middle=bounds.getCentreX(); const bool crossed=std::abs(dx)>0.001f && middle>=low && middle<=high; if(!under && !crossed) continue; const float t=crossed?juce::jlimit(0.0f,1.0f,(middle-previous.x)/dx):1.0f; const float y=previous.y+(point.y-previous.y)*t; const double proportion=juce::jlimit(0.0,1.0,1.0-(double)(y-bounds.getY()-5.0f)/juce::jmax(1.0,(double)bounds.getHeight()-10.0)); const auto value=(float)slider.proportionOfLengthToValue(proportion); auto snapped=parameter->getNormalisableRange().snapToLegalValue(value); if(slider.modulationTarget.startsWith("recordLength") && !slider.modulationTarget.endsWith("Depth")) { auto* processor=static_cast<TezProcessor*>(getAudioProcessor()); const float max=processor->state.getRawParameterValue("maxRecord")->load(); snapped=(float)quetz::modulation::fittingRecordChoice(juce::roundToInt(snapped),(processor->recordingTempo.load(std::memory_order_relaxed)>0.0?processor->recordingTempo.load(std::memory_order_relaxed):120.0),max<0.5f?5.0:max<1.5f?10.0:30.0); } if(selectedPage==2 && slider.modulationTarget.startsWith("pitch")) snapped=quantisePitch(snapped,(int)static_cast<TezProcessor*>(getAudioProcessor())->state.getRawParameterValue("pitchScale")->load()); if(!gesture.touched[i]) { parameter->beginChangeGesture(); gesture.touched[i]=true; } parameter->setValueNotifyingHost(parameter->convertTo0to1(snapped)); }
}
void TezEditor::showModAssignment(const juce::String& target,juce::Component* origin)
{
    juce::PopupMenu menu; menu.setLookAndFeel(&look); auto& state=static_cast<TezProcessor*>(getAudioProcessor())->state;
    const int targetIndex=TezProcessor::modulationTargetIds().indexOf(target);
    for(int m=1;m<=4;++m) { bool available=false; for(int slot=1;slot<=8;++slot) { const int existing=(int)state.getRawParameterValue("mod"+juce::String(m)+"Route"+juce::String(slot)+"Target")->load(); if(existing==0) available=true; if(existing==targetIndex && targetIndex>0) menu.addItem(100+m*10+slot,"Remove Modulator "+juce::String(m)+" (route "+juce::String(slot)+")"); } menu.addItem(m,"Assign to Modulator "+juce::String(m)+(available?"":" (full)"),available,false); }
    juce::Component::SafePointer<TezEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withMinimumWidth(240).withStandardItemHeight(32).withMaximumNumColumns(1).withTargetComponent(origin),[safe,target](int m){ if(!safe || m<=0) return; auto* processor=static_cast<TezProcessor*>(safe->getAudioProcessor()); if(m<=4) processor->addModulationRoute(m-1,target); else if(m>=111 && m<=148) { const int mod=(m-100)/10, slot=(m-100)%10; auto* p=processor->state.getParameter("mod"+juce::String(mod)+"Route"+juce::String(slot)+"Target"); if(p) { p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(0)); p->endChangeGesture(); } } safe->updateRouteLayout(); });
}
void TezEditor::updateRouteLayout()
{
    auto& state=static_cast<TezProcessor*>(getAudioProcessor())->state;
    const int mod=juce::jlimit(1,4,modSelect.getSelectedId());
    const int rowHeight=juce::jmax(22,juce::roundToInt(30.0f*getHeight()/768.0f*348.0f/265.0f));
    const int width=juce::jmax(1,routeViewport.getWidth()-16); static const auto names=TezProcessor::modulationTargetNames(); int visible=0;
    for(int i=0;i<8;++i) {
        auto* value=state.getRawParameterValue("mod"+juce::String(mod)+"Route"+juce::String(i+1)+"Target"); const bool active=value && value->load()>0.5f; auto& row=routeRows[(size_t)i]; row.setVisible(active);
        if(active) {
            const int index=juce::jlimit(0,names.size()-1,(int)value->load()); const auto ids=TezProcessor::modulationTargetIds(); const auto id=ids[index]; const auto resolved=fxLaneParameter(state,id); const auto key=id+"|"+resolved;
            if(row.target.getText()!=names[index]) { row.target.setText(names[index],juce::dontSendNotification); row.target.setTooltip(names[index]); }
            if(row.depth.getProperties()["targetUnits"].toString()!=key) {
                row.depth.getProperties().set("targetUnits",key);
                row.depth.textFromValueFunction=[this,id,resolved,i](double depth) {
                    auto& state=static_cast<TezProcessor*>(getAudioProcessor())->state;
                    auto* parameter=state.getParameter(resolved);
                    auto* raw=state.getRawParameterValue(resolved);
                    if(!parameter || !raw) return juce::String("—");
                    const auto range=parameter->getNormalisableRange();
                    const double low=range.start, high=range.end, span=high-low, base=raw->load();
                    const bool bipolar=routeRows[(size_t)i].polarity.getToggleState();
                    const double delta=depth*span;
                    const double a=juce::jlimit(low,high,base+(bipolar?-delta:0.0));
                    const double b=juce::jlimit(low,high,base+delta);
                    auto format=[&](double value) {
                        const float snapped=range.snapToLegalValue((float)value);
                        if(id=="record" || id=="play") return juce::String(juce::jlimit(1,8,1+(int)std::floor((double)snapped*8.0/7.0)));
                        if(dynamic_cast<juce::AudioParameterChoice*>(parameter)) return parameter->getText(parameter->convertTo0to1(snapped),32);
                        if(id.startsWith("pitch") && juce::CharacterFunctions::isDigit(id.getLastCharacter())) return juce::String(snapped,1);
                        return juce::String(snapped,span>1.0?1:2);
                    };
                    juce::String suffix;
                    if(id=="record" || id=="play") suffix=" ln";
                    else if(id.startsWith("pitch") && juce::CharacterFunctions::isDigit(id.getLastCharacter())) suffix=" st";
                    else if(id=="input" || id=="output") suffix=" dB";
                    else if(resolved.contains("Cut")) suffix=" Hz";
                    else if(resolved.endsWith("Attack") || resolved.endsWith("Release") || resolved.startsWith("grainMs") || resolved.contains("Ms")) suffix=" ms";
                    else if(parameter->getLabel().isNotEmpty()) suffix=" "+parameter->getLabel();
                    return (depth<0.0?juce::String("- "):depth>0.0?juce::String("+ "):juce::String("0 "))+format(juce::jmin(a,b))+" – "+format(juce::jmax(a,b))+suffix;
                };
                row.depth.valueFromTextFunction=[this,resolved,i](const juce::String& text) {
                    if(text.contains("–")) return routeRows[(size_t)i].depth.getValue();
                    auto& state=static_cast<TezProcessor*>(getAudioProcessor())->state;
                    if(auto* parameter=state.getParameter(resolved)) { const auto range=parameter->getNormalisableRange(); const auto span=range.end-range.start; if(span>0) return juce::jlimit(-1.0,1.0,text.getDoubleValue()/span); }
                    return 0.0;
                };
                row.depth.setTooltip("Sign shows modulation direction; the range shows reachable values. Enter an offset to set depth.");
            }
            if(!row.depth.hasKeyboardFocus(true)) row.depth.updateText();
        }
        row.polarity.setButtonText(row.polarity.getToggleState()?"BI":"UNI"); if(active) row.setBounds(0,visible++*rowHeight,width,rowHeight);
    }
    routeContent.setSize(width,juce::jmax(routeViewport.getHeight(),visible*rowHeight));
    addRouteButton.setEnabled(visible<8);
}
void TezEditor::selectModulator()
{
    routeDepthAttachments.clear(); routePolarityAttachments.clear(); modSliders.clear(); modCombos.clear(); modSyncAttachment.reset(); modOneShotAttachment.reset(); auto& s=static_cast<TezProcessor*>(getAudioProcessor())->state; const auto id="mod"+juce::String(modSelect.getSelectedId());
    modCombos.push_back(std::make_unique<CA>(s,id+"Shape",modShape)); modCombos.push_back(std::make_unique<CA>(s,id+"Division",modDivision)); modSyncAttachment=std::make_unique<BA>(s,id+"Sync",modSync); modSliders.push_back(std::make_unique<SA>(s,id+"Division",modRate)); modSliders.push_back(std::make_unique<SA>(s,id+"ShapeAmount",modShapeAmount)); modSliders.push_back(std::make_unique<SA>(s,id+"Record",modRecord)); modSliders.push_back(std::make_unique<SA>(s,id+"Play",modPlay)); modSliders.push_back(std::make_unique<SA>(s,id+"PositionDepth",modPositionDepth));
    modRate.modulationTarget=id+"Division"; envAttack.modulationTarget=id+"Attack"; envRelease.modulationTarget=id+"Release"; envGain.modulationTarget=id+"InputGain";
    boundPointMod=0; bindModPoints(); modSliders.push_back(std::make_unique<SA>(s,id+"StepCount",modStepCount));
    for(int i=0;i<8;++i) { const auto route=id+"Route"+juce::String(i+1); auto& row=routeRows[(size_t)i]; row.depth.getProperties().remove("targetUnits"); routeDepthAttachments.push_back(std::make_unique<SA>(s,route+"Depth",row.depth)); routePolarityAttachments.push_back(std::make_unique<BA>(s,route+"Bipolar",row.polarity)); } updateRouteLayout();
    modCombos.push_back(std::make_unique<CA>(s,id+"Source",modSource)); modCombos.push_back(std::make_unique<CA>(s,id+"Trigger",modTrigger)); modOneShotAttachment=std::make_unique<BA>(s,id+"OneShot",modOneShot); modSliders.push_back(std::make_unique<SA>(s,id+"Attack",envAttack)); modSliders.push_back(std::make_unique<SA>(s,id+"Release",envRelease)); modSliders.push_back(std::make_unique<SA>(s,id+"InputGain",envGain)); updateModView();
}
void TezEditor::bindModPoints() { const int mod=modSelect.getSelectedId(), shape=modShape.getSelectedId(); if(boundPointMod==mod && boundPointShape==shape) return; modPointAttachments.clear(); boundPointMod=mod; boundPointShape=shape; if(mod<1 || mod>4) return; auto& s=static_cast<TezProcessor*>(getAudioProcessor())->state; const auto prefix="mod"+juce::String(mod)+(shape==7?"Sequence":"Step"); const int count=shape==7?16:8; for(int i=0;i<count;++i) modPointAttachments.push_back(std::make_unique<SA>(s,prefix+juce::String(i+1),modPoints[(size_t)i])); }
void TezEditor::updateModView() { const bool mod=selectedPage==3, env=mod && modShape.getSelectedId()==8, pattern=mod && (modShape.getSelectedId()==6 || modShape.getSelectedId()==7); if(mod) bindModPoints(); const int shapeId=modShape.getSelectedId(); modMode.setSelectedId(shapeId<=5?1:shapeId-4,juce::dontSendNotification); modSelect.setVisible(false); modMode.setVisible(false); modShape.setVisible(mod); modScope.modulator=juce::jlimit(0,3,modSelect.getSelectedId()-1); modScope.setVisible(mod && !pattern); modPattern.setVisible(false); modStepCount.setVisible(mod && modShape.getSelectedId()==7); modSync.setVisible(false); modDivision.setVisible(false); modTrigger.setVisible(mod && !env); modOneShot.setVisible(false); modSource.setVisible(env); modRate.setVisible(mod && !env); modShapeAmount.setVisible(false); modRecord.setVisible(false); modPlay.setVisible(false); modPositionDepth.setVisible(false); routeViewport.setVisible(mod); addRouteButton.setVisible(mod); for(auto* s:{&envAttack,&envRelease,&envGain}) s->setVisible(env); for(auto& point:modPoints) point.setVisible(false); modGraph.setVisible(pattern); if(pattern) modGraph.configure(juce::jlimit(0,3,modSelect.getSelectedId()-1),modShape.getSelectedId()==7,modShape.getSelectedId()==7?juce::jlimit(1,16,1+juce::roundToInt(modStepCount.getValue())):juce::jlimit(2,16,(int)static_cast<TezProcessor*>(getAudioProcessor())->state.getRawParameterValue("mod"+juce::String(modSelect.getSelectedId())+"TableCount")->load())); resized(); repaint(); }
std::vector<TezEditor::SecondaryItem> TezEditor::playbackSecondary()
{
    if(selectedPage!=2) return {};
    const int mode=engineMode(); const bool live=lastShownRecordMode==2;
    if(mode==1 || mode==3) {
        std::vector<SecondaryItem> result {{&grainSync,"SYNC"},{&grainDensity,"DENSITY"},{&panSpread,"PAN"},{&detuneSpread,"DETUNE"}};
        if(!live) { result.emplace_back(&scanSwitch,"SCAN"); result.emplace_back(&grainStretchFreeze,"FREEZE"); }
        else if(liveFeedback.isVisible()) result.emplace_back(&liveFeedback,"FEEDBACK");
        return result;
    }
    if(!live && (mode==2 || mode==4))
        return {{&stretchFreeze,"FREEZE"},{&lanePanSpread,"PAN"},{&laneDetuneSpread,"DETUNE"}};
    if(!live && mode==0)
        return {{&tapeSync,"TEMPO SYNC"},{&tapeLag,"LAG"},{&lanePanSpread,"PAN"},{&laneDetuneSpread,"DETUNE"}};
    std::vector<SecondaryItem> result;
    if(liveFeedback.isVisible()) result.emplace_back(&liveFeedback,"FEEDBACK");
    result.emplace_back(&lanePanSpread,"PAN"); result.emplace_back(&laneDetuneSpread,"DETUNE");
    return result;
}
std::vector<TezEditor::SecondaryItem> TezEditor::levelsSecondary()
{
    return {{&fixedTake,"FINISH TAKE"},{&tapeDirt,"DIRT"},{&tapeQuality,"QUALITY"},{&tapeFeedback,"FEEDBACK"}};
}
std::vector<TezEditor::SecondaryItem> TezEditor::effectSecondary(int slot)
{
    std::vector<SecondaryItem> items; auto add=[&](juce::Component& c,const char* label="") { if(c.isVisible()) items.emplace_back(&c,label); };
    const int type=lastShownFxType[(size_t)slot]; add(fxDelaySync[(size_t)slot],"TEMPO SYNC"); if(type==7) add(fxExtra[(size_t)slot],"DAMP"); else if(type==9 || type==10) add(fxExtra[(size_t)slot],"FEEDBACK");
    add(fxQ[(size_t)slot],type==4 || type==11 || type==12?"FEEDBACK":type==5?"TONE":type==6?"RATE":type==7?"DECAY":type==8?"RANGE":type==9 || type==10?"SWEEP":"Q"); add(fxMix[(size_t)slot],"MIX"); return items;
}
std::vector<TezEditor::SecondaryItem> TezEditor::modulationSecondary()
{
    std::vector<SecondaryItem> items; auto add=[&](juce::Component& c,const char* label) { if(c.isVisible()) items.emplace_back(&c,label); };
    add(modShape,"SHAPE"); add(modTrigger,"TRIGGER"); add(modSource,"SOURCE"); add(modRate,"RATE"); add(modStepCount,"STEPS"); add(envAttack,"ATTACK"); add(envRelease,"RELEASE"); add(envGain,"INPUT"); return items;
}
std::vector<int> TezEditor::secondaryWidths(const std::vector<SecondaryItem>& items,int)
{
    std::vector<int> widths; const auto font=look.uiFont(12.0f); for(const auto& item:items) { float labelWidth=0.0f; for(const auto& word:juce::StringArray::fromTokens(item.second," ","")) labelWidth=juce::jmax(labelWidth,juce::GlyphArrangement::getStringWidth(font,word)); widths.push_back(juce::jmax(secondaryControlWidth(item.first),(int)std::ceil(labelWidth)+8)+25); } return widths;
}
void TezEditor::paint(juce::Graphics& g)
{
    g.fillAll(look.themed(0xff090a09)); g.addTransform(juce::AffineTransform::scale(getWidth()/1024.0f,getHeight()/768.0f));
    g.setGradientFill(juce::ColourGradient(look.themed(0xff24211c),512.0f,-200.0f,look.themed(0xff090a09),512.0f,600.0f,false)); g.fillAll();
    if(look.theme==2) { for(int i=0;i<900;++i) { const int x=(i*197+13)%1024, y=(i*83+i*i*7)%768; g.setColour(juce::Colour(0xff796b4f).withAlpha(0.045f)); g.fillRect((float)x,(float)y,(float)(1+i%2),1.0f); } }
    g.setColour(look.themed(0xffe5d9c1)); g.setFont(look.uiFont(look.largeText?22.0f/1.13f:22.0f,true)); g.drawText("T E Z C A T L I P O C A",25,15,420,40,juce::Justification::centredLeft);
    
    if(look.theme==3 || look.theme==2 || look.largeText) g.setFont(look.uiFont(13.0f,true)); else if(typeface) g.setFont(juce::Font(juce::FontOptions(typeface).withHeight(13.0f))); else g.setFont(look.uiFont(13.0f,true)); g.drawText("RECORD SELECT",230,85,250,28,juce::Justification::centred); g.drawText("PLAYBACK SELECT",545,85,250,28,juce::Justification::centred);
    g.setColour(look.theme==2?juce::Colour(0xff211b15):look.themed(0xffa79b87)); g.setFont(look.uiFont(12,look.theme==2)); g.drawText("R E C O R D E R",24,85,155,22,juce::Justification::centredLeft); g.drawText("P L A Y B A C K",845,85,155,22,juce::Justification::centredLeft);
    const char* leftLabels[]{"MODE","TRANSITION","LATCH","MAX RECORD","INPUT"}; const char* rightLabels[]{"ENGINE","XFADE","RETRIGGER","CLEAR","OUTPUT","MIX"};
    for(int i=0;i<6;++i) { const int y=118+i*44; if(i<5) { g.setColour(look.themed(0xff191918)); g.fillRect(24,y,165,36); g.setColour(look.themed(0xff817563)); g.fillRect(24,y,1,36); g.setColour(look.themed(0xffded1b9)); g.setFont(look.uiFont(12.0f)); g.drawFittedText(leftLabels[i],34,y,60,36,juce::Justification::centredLeft,1); } g.setColour(look.themed(0xff191918)); g.fillRect(845,y,155,36); g.setColour(look.themed(0xff817563)); g.fillRect(845,y,1,36); g.setColour(look.themed(0xffded1b9)); g.setFont(look.uiFont(12.0f)); g.drawFittedText(rightLabels[i],855,y,58,36,juce::Justification::centredLeft,1); }
    g.saveState(); g.addTransform(juce::AffineTransform::translation(0,-503).scaled(1.0f,348.0f/265.0f).translated(0,420)); if(selectedPage==1 || selectedPage==2) {
        g.setColour(look.themed(0xffcdbda5)); g.setFont(look.uiFont(13.0f,true));
        if(!currentPacks.isEmpty()) { const int offset=selectedPage==1?levelsPackOffset:playbackPackOffset; g.drawText(currentPacks[offset%currentPacks.size()],55,548,400,20,juce::Justification::centredLeft); g.drawText(currentPacks[(offset+1)%currentPacks.size()],535,548,400,20,juce::Justification::centredLeft);
            if(selectedPage==2) for(int side=0;side<2;++side) { const auto name=currentPacks[(offset+side)%currentPacks.size()]; const int x=55+side*480; g.setFont(look.uiFont(12.0f)); if(name=="PITCH" && pitchScale.isVisible()) g.drawText("SCALE",x+95,548,48,20,juce::Justification::centredLeft); if(name=="GRAIN SIZE" && grainWindow.isVisible()) { g.drawText("WINDOW",x+100,548,58,20,juce::Justification::centredLeft); g.drawText("GRAINS",x+260,548,52,20,juce::Justification::centredLeft); } if(name=="POSITION" && scrubQuality.isVisible()) g.drawText("QUALITY",x+100,548,62,20,juce::Justification::centredLeft); }
        }
        g.setFont(look.uiFont(12.0f)); const int labelsY=682; const int offset=selectedPage==1?levelsPackOffset:playbackPackOffset; const bool firstPitch=selectedPage==2 && !currentPacks.isEmpty() && currentPacks[offset%currentPacks.size()]=="PITCH"; const bool secondPitch=selectedPage==2 && !currentPacks.isEmpty() && currentPacks[(offset+1)%currentPacks.size()]=="PITCH"; for(int i=0;i<8;++i) { g.drawText(juce::String(i+1),55+i*(firstPitch?45:50),labelsY,firstPitch?38:45,18,juce::Justification::centred); g.drawText(juce::String(i+1),535+i*(secondPitch?45:50),labelsY,secondPitch?38:45,18,juce::Justification::centred); } g.drawFittedText("DEPTH",firstPitch?416:453,labelsY,firstPitch?50:49,18,juce::Justification::centred,1); if(firstPitch) g.drawText("MIN",468,labelsY,29,18,juce::Justification::centred); if(!(selectedPage==2 && lastShownRecordMode==2 && lastShownLiveKind==2)) { g.drawFittedText("DEPTH",secondPitch?896:933,labelsY,secondPitch?50:49,18,juce::Justification::centred,1); if(secondPitch) g.drawText("MIN",948,labelsY,29,18,juce::Justification::centred); }
    } else if(selectedPage==4) {
        g.setColour(look.themed(0xffcdbda5)); g.setFont(look.uiFont(13.0f,true)); for(int slot=0;slot<2;++slot) { const int type=lastShownFxType[(size_t)slot], x=30+slot*500; const char* pack=type==5?"DRIVE":type==6?"BITS":type==7?"SIZE":type>=11?"TIME":type>=8?"RATE":type>=1?"CUTOFF":""; g.drawText("FX "+juce::String(slot+1)+(juce::String(pack).isNotEmpty()?"  /  "+juce::String(pack):juce::String()),x,548,300,20,juce::Justification::centredLeft); g.setFont(look.uiFont(12.0f)); g.drawText("TYPE",x+155,548,38,20,juce::Justification::centredLeft); g.setFont(look.uiFont(13.0f,true)); }
        g.setFont(look.uiFont(12.0f)); for(int i=0;i<8;++i) { g.drawText(juce::String(i+1),30+i*55,682,45,18,juce::Justification::centred); g.drawText(juce::String(i+1),530+i*55,682,45,18,juce::Justification::centred); } g.drawText("DEPTH",463,682,49,18,juce::Justification::centred); g.drawText("DEPTH",963,682,49,18,juce::Justification::centred);

    } else if(selectedPage==3) {
        g.setColour(look.themed(0xffcdbda5)); g.setFont(look.uiFont(12.0f)); g.drawText("MODULATOR "+juce::String(modSelect.getSelectedId()),55,548,535,18,juce::Justification::centredLeft); g.drawText("MOD MATRIX",625,548,335,18,juce::Justification::centredLeft);
        g.setColour(look.themed(0xff61594e)); g.drawVerticalLine(609,568,752); g.setColour(look.themed(0xffcdbda5)); g.setFont(look.uiFont(12.0f));
    }
    auto paintSecondary=[&](const std::vector<SecondaryItem>& items,int left,int width,int labelY) { const auto widths=secondaryWidths(items,width); g.setColour(look.themed(0xffcdbda5)); g.setFont(look.uiFont(12.0f)); int x=left; for(size_t i=0;i<items.size();++i) { if(items[i].first->isVisible()) { const int cell=widths[i]-25; const auto words=juce::StringArray::fromTokens(items[i].second," ",""); if(words.size()<=1) g.drawText(items[i].second,x,labelY+2,cell,20,juce::Justification::centred,false); else { g.drawText(words[0],x,labelY,cell,14,juce::Justification::centred,false); g.drawText(words.joinIntoString(" ",1),x,labelY+14,cell,14,juce::Justification::centred,false); } } x+=widths[i]; } };
    if(selectedPage==1) paintSecondary(levelsSecondary(),!currentPacks.isEmpty() && currentPacks[(levelsPackOffset+1)%currentPacks.size()]=="INPUT LEVEL"?25:535,460,738); if(selectedPage==2) paintSecondary(playbackSecondary(),25,950,738); if(selectedPage==3) paintSecondary(modulationSecondary(),55,535,738); if(selectedPage==4) { paintSecondary(effectSecondary(0),25,450,738); paintSecondary(effectSecondary(1),525,450,738); }
    if(selectedPage==1 && static_cast<TezProcessor*>(getAudioProcessor())->fixedLengthTooLong.load(std::memory_order_relaxed)!=0) { g.setColour(look.themed(0xffe07b6d)); g.setFont(look.uiFont(12.0f)); g.drawText("ARMED LENGTH EXCEEDS MAX RECORD",530,752,440,14,juce::Justification::centredLeft); }
    g.restoreState(); g.setColour(look.themed(0xff696155)); g.drawHorizontalLine(69,25,999); g.drawHorizontalLine(420,25,999); g.drawEllipse(240,150,230,230,1.0f); g.drawEllipse(555,150,230,230,1.0f);
}
void TezEditor::resized()
{
    auto sx=getWidth()/1024.0f, sy=getHeight()/768.0f; auto rect=[&](int x,int y,int w,int h){ if(y>=503) { const float f=348.0f/265.0f; return juce::Rectangle<int>(juce::roundToInt(x*sx),juce::roundToInt((420+(y-503)*f)*sy),juce::roundToInt(w*sx),juce::roundToInt(h*f*sy)); } return juce::Rectangle<int>(juce::roundToInt(x*sx),juce::roundToInt(y*sy),juce::roundToInt(w*sx),juce::roundToInt(h*sy));};
    presetMenu.setBounds(rect(680,19,125,32)); presetSave.setBounds(rect(815,19,75,32)); settingsButton.setBounds(rect(900,19,95,32));
    record.setBounds(rect(290,200,130,130)); play.setBounds(rect(605,200,130,130));
    mode.setBounds(rect(98,118,77,36)); transition.setBounds(rect(98,162,77,36)); latch.setBounds(rect(110,206,65,36)); maxRecord.setBounds(rect(110,250,77,36)); input.setBounds(rect(137,294,36,36));
    engine.setBounds(rect(915,118,81,36)); playCurve.setBounds(rect(915,162,81,36)); playbackRetrigger.setBounds(rect(931,206,65,36)); clear.setBounds(rect(954,250,40,36)); output.setBounds(rect(956,294,36,36)); mix.setBounds(rect(956,338,36,36));
    const int mode=engineMode(); const bool tapePage=selectedPage==2 && mode==0 && lastShownRecordMode!=2, normalSyncPage=tapePage && tapeSync.getToggleState(); const bool grainPage=selectedPage==2 && (mode==1 || mode==3);
    liveFeedback.setBounds(rect(710,702,44,44)); lanePanSpread.setBounds(rect(830,702,44,44)); laneDetuneSpread.setBounds(rect(915,702,44,44)); grainGlobalSize.setBounds(rect(230,702,44,44)); grainDensity.setBounds(rect(450,702,44,44)); grainMax.setBounds(rect(505,712,50,26)); panSpread.setBounds(rect(570,702,44,44)); detuneSpread.setBounds(rect(630,702,44,44));
    tapeSync.setBounds(rect(180,711,75,27)); tapeDirt.setBounds(rect(270,702,44,44)); tapeQuality.setBounds(rect(350,702,44,44)); tapeFeedback.setBounds(rect(430,702,44,44));
    scanSwitch.setBounds(rect(685,711,70,27)); stretchFreeze.setBounds(rect(270,711,95,27)); grainStretchFreeze.setBounds(rect(760,711,70,27)); grainPack.setBounds(rect(135,712,90,26)); 
    scrubQuality.setBounds(rect(700,712,120,26)); grainWindow.setBounds(rect(350,712,85,26)); grainSync.setBounds(rect(280,711,62,27)); pitchScale.setBounds(grainPage?rect(25,712,100,26):rect(25,712,150,26));
    const bool granularPage=selectedPage==2 && mode!=0; const bool stretchPage=selectedPage==2 && (mode==2 || mode==4 || tapePage); const bool frozenStretch=selectedPage==2 && mode==4;
    pitchDepth.setBounds(granularPage?rect(307,580,22,95):rect(475,578,22,100)); sizeDepth.setBounds(rect(642,580,22,95)); stretchSpeedDepth.setBounds(rect(642,580,22,95)); tapeDivisionDepth.setBounds(granularPage?rect(307,580,22,95):rect(475,578,22,100)); tapeDriftDepth.setBounds(rect(642,580,22,95)); positionDepth.setBounds(frozenStretch?rect(642,580,22,95):rect(972,580,22,95)); inputDepth.setBounds(rect(475,578,22,100)); laneOutputDepth.setBounds(rect(975,578,22,100)); recordLengthDepth.setBounds(rect(975,578,22,100)); playLengthDepth.setBounds(stretchPage?rect(972,580,22,95):rect(975,578,22,100)); fxDepth[0].setBounds(rect(475,580,22,95)); fxDepth[1].setBounds(rect(975,580,22,95));
    for(int i=0;i<4;++i) tabs[(size_t)i].setBounds(rect(25+i*160,510,150,32));
    levelsPack.setBounds(rect(570,702,65,40));
    fxPosition.setBounds(rect(815,512,175,28));
    for(int i=0;i<2;++i) { const int x=i*500; fxDelaySync[(size_t)i].setBounds(rect(100+x,700,80,30)); fxType[(size_t)i].setBounds(rect(80+x,550,160,28)); fxExtra[(size_t)i].setBounds(rect(200+x,693,55,44)); fxQ[(size_t)i].setBounds(rect(270+x,693,55,44)); fxMix[(size_t)i].setBounds(rect(340+x,693,55,44)); }
    auto layoutSecondary=[&](const std::vector<SecondaryItem>& items,int left,int width,int controlY) { const auto widths=secondaryWidths(items,width); int x=left; for(size_t i=0;i<items.size();++i) { auto* c=items[i].first; c->getProperties().set("secondaryScale",1.0); const int w=secondaryControlWidth(c), controlX=x+(widths[i]-25-w)/2; c->setBounds(rect(controlX,controlY,w,32)); x+=widths[i]; } };
    if(selectedPage==2 && !currentPacks.isEmpty()) for(int side=0;side<2;++side) { const auto name=currentPacks[(playbackPackOffset+side)%currentPacks.size()]; const int x=55+side*480; if(name=="PITCH") pitchScale.setBounds(rect(x+145,546,125,24)); if(name=="GRAIN SIZE") { grainWindow.setBounds(rect(x+160,546,90,24)); grainMax.setBounds(rect(x+315,546,45,24)); } if(name=="POSITION") scrubQuality.setBounds(rect(x+165,546,105,24)); }
    if(selectedPage==4) for(int slot=0;slot<2;++slot) fxType[(size_t)slot].setBounds(rect(30+slot*500+195,546,140,24));
    if(selectedPage==1) layoutSecondary(levelsSecondary(),!currentPacks.isEmpty() && currentPacks[(levelsPackOffset+1)%currentPacks.size()]=="INPUT LEVEL"?25:535,460,705); if(selectedPage==2) layoutSecondary(playbackSecondary(),25,950,705); if(selectedPage==4) { layoutSecondary(effectSecondary(0),25,450,705); layoutSecondary(effectSecondary(1),525,450,705); }
    previousMod.setBounds(rect(4,600,44,65)); nextMod.setBounds(rect(976,600,44,65)); modSelect.setBounds({}); modMode.setBounds({}); const bool modEnv=modShape.getSelectedId()==8, modSteps=modShape.getSelectedId()==7; const int modUnits=modEnv?5:modSteps?4:3, modUnit=535/modUnits; modShape.setBounds(rect(98,700,modUnit-48,40)); modTrigger.setBounds(rect(55+modUnit+57,700,modUnit-67,40)); modDivision.setBounds({}); modOneShot.setBounds({}); modPattern.setBounds({});
    modRate.setBounds(rect(55+2*modUnit,698,44,44)); modShapeAmount.setBounds({}); modRecord.setBounds({}); modPlay.setBounds({}); modPositionDepth.setBounds({}); for(auto& point:modPoints) point.setBounds({}); modStepCount.setBounds(rect(55+3*modUnit,698,44,44));
    modSource.setBounds(rect(55+modUnit+52,700,modUnit-57,40)); if(selectedPage==3) layoutSecondary(modulationSecondary(),55,535,705); modGraph.setBounds(rect(55,570,535,120)); routeViewport.setBounds(rect(625,570,345,130)); addRouteButton.setBounds(rect(625,715,150,30)); updateRouteLayout(); modScope.setBounds(rect(55,570,535,120));
    for(int i=0;i<8;++i) { float a=juce::MathConstants<float>::pi*(1.25f+1.5f*(static_cast<float>(i)+0.5f)/8.0f); int x=juce::roundToInt(std::sin(a)*115),y=juce::roundToInt(-std::cos(a)*115); arm[(size_t)i].setBounds(rect(331+x,241+y,48,48)); liveMute[(size_t)i].setBounds(rect(331+x,241+y,48,48)); reverse[(size_t)i].setBounds(rect(646+x,241+y,48,48));
        const int firstX=selectedPage==4?30:55, secondX=selectedPage==4?530:535, step=selectedPage==4?55:50; const int offset=selectedPage==1?levelsPackOffset:playbackPackOffset; const bool firstPitch=selectedPage==2 && !currentPacks.isEmpty() && currentPacks[offset%currentPacks.size()]=="PITCH"; const bool secondPitch=selectedPage==2 && !currentPacks.isEmpty() && currentPacks[(offset+1)%currentPacks.size()]=="PITCH"; const int packY=570, packHeight=110; levels[(size_t)i].setBounds(rect(firstX+i*(firstPitch?45:step),packY,firstPitch?38:42,packHeight)); secondaryLevels[(size_t)i].setBounds(rect(secondX+i*(secondPitch?45:step),packY,secondPitch?38:42,packHeight)); thirdLevels[(size_t)i].setBounds(rect(535+i*50,570,42,110)); const bool inputRight=selectedPage==1 && !currentPacks.isEmpty() && currentPacks[(levelsPackOffset+1)%currentPacks.size()]=="INPUT LEVEL"; inputMenus[(size_t)i].setBounds(rect((inputRight?535:55)+i*50,702,42,40)); }
    previousPlayback.setBounds(rect(4,600,44,65)); nextPlayback.setBounds(rect(976,600,44,65));
    if(selectedPage==1 || selectedPage==2) { const int offset=selectedPage==1?levelsPackOffset:playbackPackOffset; for(int side=0;side<2 && !currentPacks.isEmpty();++side) { const auto name=currentPacks[(offset+side)%currentPacks.size()]; TezSlider* depth=name=="INPUT LEVEL"?&inputDepth:name=="PLAYBACK LEVEL"?&laneOutputDepth:name=="RECORD LENGTH"?&recordLengthDepth:name=="PITCH"?((normalSyncPage || (tapePage && tapeSync.getToggleState()))?&tapeDivisionDepth:&pitchDepth):name=="GRAIN SIZE"?&sizeDepth:name=="SPEED"?&stretchSpeedDepth:name=="POSITION"?&positionDepth:name=="DRIFT"?&tapeDriftDepth:name=="PLAYBACK LENGTH"?&playLengthDepth:nullptr; if(depth) { const int x=side==0?465:945; if(name=="PITCH") { depth->setBounds(rect(x-30,570,18,110)); (normalSyncPage || (tapePage && tapeSync.getToggleState())?tapeDivisionMinimum:pitchMinimum).setBounds(rect(x+5,570,18,110)); } else depth->setBounds(rect(x,570,22,110)); } } }
    else for(int i=0;i<2;++i) fxDepth[(size_t)i].setBounds(rect(475+i*500,570,22,110));
    modGraph.setBounds(rect(55,570,535,130)); modScope.setBounds(rect(55,570,535,130));

}
