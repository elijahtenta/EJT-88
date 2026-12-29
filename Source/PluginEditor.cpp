#include "PluginEditor.h"
#include "BinaryData.h"

namespace {
constexpr float pi=juce::MathConstants<float>::pi;
juce::Typeface::Ptr face(const char* data,int size) { return juce::Typeface::createSystemTypefaceFor(data,(size_t)size); }
struct Place { const char* name; const char* id; };
const Place big[]={{"THRESHOLD","threshold"},{"RATIO","ratio"},{"ATTACK","attack"},{"RELEASE","release"},{"GAIN","gain"}};
const Place small[]={{"LOW CUT","lowcut"},{"SMOOTH","smooth"},{"TUBE","tube"},{"MIX","mix"}};
constexpr int bigX=137, bigY=447, smallX=606, smallY=618;                // the middles of the knobs, as in the picture
constexpr float bigStep=226.5f, smallStep=157.f;
constexpr float paneUp=10.f*Photo::lean,keyUp=14.f*Photo::lean,edge=3.f; // how much further up words on the glass and on the keys stand, and the room around a key for its glow
const juce::Rectangle<int> digitsAt{66,120,306,108},infoAt{66,254,336,34},historyAt{420,124,560,128},markAt{405,119,13,138},barAt{420,264,560,26},levelsAt{1010,122,104,168},signsAt{420,98,560,20};
}

//==============================================================================
VioletLook::VioletLook() : label(face(BinaryData::ChakraPetch600_ttf,BinaryData::ChakraPetch600_ttfSize)), title(face(BinaryData::Michroma_ttf,BinaryData::Michroma_ttfSize)) {
    photo.onNew=[this](const juce::Image& still,float scale) { const int shrink=juce::jmax(2,juce::roundToInt(4.f*scale)); frost=makeFrost(still,shrink,4); frostScale=scale/(float)shrink; };
    photo.use({{BinaryData::windowoff_jpg,BinaryData::windowoff_jpgSize},{BinaryData::windowlit_jpg,BinaryData::windowlit_jpgSize}},CompressorEditor::baseWidth);
    setColour(juce::PopupMenu::textColourId,ink()); setColour(juce::PopupMenu::backgroundColourId,deep()); setColour(juce::PopupMenu::highlightedBackgroundColourId,yellow()); setColour(juce::PopupMenu::highlightedTextColourId,deep()); setColour(juce::Label::textColourId,ink());
    setColour(juce::TextEditor::backgroundColourId,deep(.75f)); setColour(juce::TextEditor::textColourId,ink()); setColour(juce::TextEditor::outlineColourId,yellow(.8f)); setColour(juce::TextEditor::focusedOutlineColourId,yellow()); setColour(juce::CaretComponent::caretColourId,yellow()); setColour(juce::TextEditor::highlightColourId,yellow(.4f));
    setColour(juce::TooltipWindow::backgroundColourId,deep()); setColour(juce::TooltipWindow::textColourId,ink()); setColour(juce::TooltipWindow::outlineColourId,yellow(.6f));
}
void VioletLook::pane(juce::Graphics& g,juce::Rectangle<float> r,float corner,juce::Point<float> origin) const { drawGlass(g,r,corner,frost,frostScale,origin,{juce::Colour(0xff2b1150),juce::Colour(0xfff0dcff),.86f,.12f,.04f},false); }
void VioletLook::drawPopupMenuBackground(juce::Graphics& g,int w,int h) { g.fillAll(deep()); g.setColour(yellow(.7f)); g.drawRect(0,0,w,h,1); }
// The keys are part of the picture. One that is on, or held down, shows its lit picture.
void VioletLook::drawButtonBackground(juce::Graphics& g,juce::Button& b,const juce::Colour&,bool over,bool down) {
    const bool on=b.getToggleState()||down,tall=b.getProperties().contains("tall"); const auto r=b.getLocalBounds().toFloat().reduced(edge); const float corner=tall?12.f:juce::jmin(9.f,r.getHeight()*.36f);
    if(b.getProperties().contains("well")) { if(over) { g.setColour(ink(.06f)); g.fillRoundedRectangle(r.translated(0,-2.f).reduced(1.f),7.f); } return; }
    if(b.getProperties().contains("loose")) {   // not in the picture, because it only shows now and then
        const auto q=r.translated(0,-2.f); g.setColour(on?yellow():ink(over?.34f:.22f)); g.fillRoundedRectangle(q,corner); g.setColour(ink(.6f)); g.drawRoundedRectangle(q.reduced(.6f),corner,1.2f); return;
    }
    if(on) photo.key(g,b.getPosition(),r+b.getPosition().toFloat(),corner,tall?15.f:14.f);
    if(over||down) { g.setColour(on?juce::Colours::white.withAlpha(down?0.f:.10f):ink(.09f)); g.fillRoundedRectangle(r.withTrimmedTop(-3.f).withTrimmedBottom(2.4f).reduced(1.f),corner-1.f); }
}
void VioletLook::drawButtonText(juce::Graphics& g,juce::TextButton& b,bool,bool down) {
    const bool on=b.getToggleState()||down,well=b.getProperties().contains("well"); const auto all=b.getLocalBounds().reduced((int)edge);
    juce::Graphics::ScopedSaveState keep(g); g.addTransform(juce::AffineTransform::translation(0,well?-2.f:-keyUp)); g.setColour(on&&!well?deep():ink());
    if(b.getButtonText()=="<"||b.getButtonText()==">") { const float x=(float)b.getWidth()*.5f,y=(float)b.getHeight()*.5f,d=b.getButtonText()=="<"?-1.f:1.f; juce::Path p; p.addTriangle(x+4.f*d,y,x-3.5f*d,y-5.f,x-3.5f*d,y+5.f); g.fillPath(p); return; }
    g.setFont(text(b.getProperties().getWithDefault("size",14.f)).withExtraKerningFactor(well?0.f:.04f)); g.drawFittedText(b.getButtonText(),all.reduced(5,0),juce::Justification::centred,1,.8f);
}

//==============================================================================
juce::String MetalKnob::worded(const juce::String& id,double v) {
    const auto whole=juce::String(juce::roundToInt(v));
    if(id=="threshold"||id=="gain") return (v>.05&&id=="gain"?"+":"")+juce::String(std::abs(v)<.05?0.0:v,1)+" dB";
    if(id=="ratio") return juce::String(v,1)+" : 1";
    if(id=="attack") return (v<10?juce::String(v,1):whole)+" ms";
    if(id=="release") return v<999.5?whole+" ms":juce::String(v*.001,2)+" s";
    if(id=="lowcut") return v<20.5?juce::String("Off"):whole+" Hz";
    return whole+"%";
}
double MetalKnob::getValueFromText(const juce::String& t) { const double v=t.upToFirstOccurrenceOf(":",false,false).retainCharacters("-0123456789.").getDoubleValue(); if(id=="lowcut"&&t.containsIgnoreCase("off")) return 20; return id=="release"&&!t.containsIgnoreCase("m")&&t.containsIgnoreCase("s")?v*1000.0:v; }
MetalKnob::MetalKnob(const VioletLook& l,const juce::String& n,const juce::String& i,bool b) : look(l), id(i), big(b) { setSliderStyle(RotaryHorizontalVerticalDrag); setTextBoxStyle(NoTextBox,true,0,0); setTitle(n); setName(n); setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setMouseDragSensitivity(b?260:220); }
void MetalKnob::paint(juce::Graphics& g) {
    const float R=big?46.f:28.f,k=R/40.f,cx=(float)getWidth()*.5f,cy=big?76.f:54.f,from=pi*1.25f,span=pi*1.5f,at=(float)valueToProportionOfLength(getValue()); const bool over=isMouseOverOrDragging();
    const float zero=id=="gain"?(float)valueToProportionOfLength(0.0):0.f,t0=juce::jmin(zero,at),t1=juce::jmax(zero,at); const auto place=getPosition(); const float px=(float)place.x+cx,py=(float)place.y+cy-paneUp,rr=R+11.f*k,strength=resting?.30f:1.f;
    auto band=[&](float in,float out,float a,float b) { juce::Path p; p.addCentredArc(px,py,out,out,0,from+span*a,from+span*b,true); p.addCentredArc(px,py,in,in,0,from+span*b,from+span*a,false); p.closeSubPath(); return p; };
    if(t1-t0>.002f) look.photo.light(g,place,band(rr-3.1f*k,rr+3.1f*k,t0,t1),strength);
    { const float half=.035f; const float first=std::ceil(t0*10.f-.02f)*.1f,last=std::floor(t1*10.f+.02f)*.1f; if(last>=first-.001f) look.photo.light(g,place,band(rr+4.6f*k,rr+15.f*k,first-half*.4f,last+half*.4f),strength); }
    {   // a slot milled into the top, with light in it
        const float a=from+span*at,up=(10.f+20.4f*k)*Photo::lean; auto on=[&](float r) { return juce::Point<float>(cx+r*std::sin(a),cy-up-r*std::cos(a)); };
        juce::Path h; h.startNewSubPath(on(R*.40f)); h.lineTo(on(R*.80f)); const auto pen=[&](float w) { return juce::PathStrokeType(w,juce::PathStrokeType::curved,juce::PathStrokeType::rounded); }; const float w=4.2f*k+.6f;
        if(!resting) { g.setColour(VioletLook::yellow(over?.16f:.10f)); g.strokePath(h,pen(w+9.f*k)); g.setColour(VioletLook::yellow(over?.24f:.16f)); g.strokePath(h,pen(w+5.f*k)); }
        g.setColour(juce::Colour(0xff16052c).withAlpha(.85f)); g.strokePath(h,pen(w+1.8f*k)); g.setColour(juce::Colours::white.withAlpha(.35f)); g.strokePath(h,pen(.8f),juce::AffineTransform::translation(.4f,w*.5f+1.2f*k)); g.setColour(juce::Colour(0xff16052c).withAlpha(.9f)); g.strokePath(h,pen(w+.6f*k));
        g.setColour(resting?juce::Colour(0xff8a6a3a):over?juce::Colour(0xffffe574):juce::Colour(0xffffcf33)); g.strokePath(h,pen(w)); if(!resting) { g.setColour(juce::Colour(0xfffff6c8)); g.strokePath(h,pen(w*.45f)); }
    }
    g.setColour(resting?VioletLook::ink(.45f):over?VioletLook::yellow():VioletLook::ink()); g.setFont(look.text(big?17.f:14.f)); const int h=big?20:17; g.drawText(worded(id,getValue()),0,getHeight()-h-2,getWidth(),h,juce::Justification::centred,false);
}

//==============================================================================
void CompressorEditor::Panel::paint(juce::Graphics& g) {
    auto& e=editor; auto& look=e.look; look.photo.fit(g.getInternalContext().getPhysicalPixelScaleFactor(),*this); look.photo.drawStill(g);
    {   // the screen: segments that are off show faintly, printed words are always on
        Digits::drawGhosts(e.crystal,g,digitsAt); CrystalLook::ghost(g,InfoLine::line(e.crystal,infoAt,juce::String::repeatedString("~",InfoLine::letters)),.05f); e.signs.drawGhosts(g);
        juce::Path q; for(int i=0;i<ReductionBar::segments;++i) q.addRectangle(ReductionBar::segment(barAt,i)); for(int c=0;c<2;++c) for(int i=0;i<LevelBars::segments;++i) q.addRectangle(LevelBars::segment(levelsAt,c,i)); CrystalLook::ghost(g,q,.075f);
        juce::Path d; for(int c=0;c<History::columns;++c) for(int r=0;r<History::rows;++r) d.addRectangle(History::dot(historyAt,c,r)); CrystalLook::ghost(g,d,.05f);
        juce::Path w; using J=juce::Justification; auto put=[&](const char* t,float size,juce::Rectangle<float> r,J j) { w.addPath(CrystalLook::words(e.crystal.small(size),t,r,j)); };
        put("GAIN REDUCTION, PEAK",13.f,{68,99,200,16},J::left); put("dB",26.f,{366,200,40,24},J::left); put("IN",13.f,{1010,99,52,16},J::horizontallyCentred); put("OUT",13.f,{1062,99,52,16},J::horizontallyCentred);
        for(int v : {0,2,4,6,8,10,12,14,16,18,20}) { const float x=(float)barAt.getX()+(float)v/ReductionBar::full*(float)barAt.getWidth(); put(juce::String(v).toRawUTF8(),11.5f,{juce::jlimit(420.f,952.f,x-14.f),294,28,12},v==0?J::left:v==20?J::right:J::horizontallyCentred); }
        e.crystal.dark(g,{},w,1.f,.7f);
    }
    juce::Graphics::ScopedSaveState keep(g); g.addTransform(juce::AffineTransform::translation(0,-paneUp));
    auto label=[&](const juce::String& t,juce::Rectangle<float> r,float size,juce::Justification j) { g.setFont(look.text(size).withExtraKerningFactor(.06f)); g.setColour(VioletLook::deep(.7f)); g.drawText(t,r.translated(0,1.2f),j,false); g.setColour(VioletLook::ink()); g.drawText(t,r,j,false); };
    for(int i=0;i<5;++i) label(big[i].name,{(float)bigX+bigStep*(float)i-90.f,350,180,20},16.f,juce::Justification::centred);
    for(int i=0;i<4;++i) label(small[i].name,{(float)smallX+smallStep*(float)i-70.f,551,140,17},13.5f,juce::Justification::centred);
    label("SPEED",{43,555,200,17},13.5f,juce::Justification::centredLeft);
    {   // the name, cut out of light
        const juce::Rectangle<float> r(36,14,232,42); auto f=look.sign(20.f); const float w=juce::GlyphArrangement::getStringWidth(f,PLUGIN_TITLE); if(w>216.f) f=f.withPointHeight(20.f*216.f/w); else if(w<150.f) f=look.sign(26.f); g.setFont(f);
        g.setColour(VioletLook::yellow(.10f)); for(auto o : {juce::Point<float>{-1.6f,0},{1.6f,0},{0,-1.6f},{0,1.6f}}) g.drawText(PLUGIN_TITLE,r+o,juce::Justification::centred,false);
        g.setColour(VioletLook::deep(.8f)); g.drawText(PLUGIN_TITLE,r.translated(0,1.5f),juce::Justification::centred,false); g.setGradientFill({juce::Colour(0xfffff0a0),0,24.f,juce::Colour(0xffffc62c),0,46.f,false}); g.drawText(PLUGIN_TITLE,r,juce::Justification::centred,false);
    }
}

CompressorEditor::CompressorEditor(CompressorProcessor& p)
    : AudioProcessorEditor(&p), processor(p), digits(crystal,digitsAt), info(crystal,infoAt), history(crystal,historyAt), bar(crystal,barAt), levels(crystal,levelsAt), mark(crystal,markAt), signs(crystal,signsAt,{"QUICK","MANUAL","TWO STAGE","AUTO GAIN","SIDE CHAIN","BYPASS"}),
      hint([this](juce::Graphics& g,Readout& r){ g.setColour(VioletLook::ink(.88f)); g.setFont(look.text(12.5f)); g.drawFittedText(r.words,r.getLocalBounds(),juce::Justification::centredLeft,1,.8f); }),
      about([this](juce::Graphics& g,Readout& r){ look.pane(g,r.getLocalBounds().toFloat(),18.f,r.getPosition().toFloat()); g.setColour(VioletLook::ink()); g.setFont(look.text(15.f)); g.drawFittedText(r.words,r.getLocalBounds().reduced(26,14),juce::Justification::centredLeft,14,1.f); }) {
    setLookAndFeel(&look); tips.setLookAndFeel(&look); addAndMakeVisible(window); window.addAndMakeVisible(panel); history.setCachedComponentImage(new PixelCache(history));
    auto add=[this](juce::Component& c,juce::Rectangle<int> r) { c.setBounds(dynamic_cast<juce::TextButton*>(&c)!=nullptr?r.expanded((int)edge):r); panel.addAndMakeVisible(c); };
    for(auto* c : std::initializer_list<juce::Component*>{&digits,&info,&history,&bar,&levels,&mark,&signs}) window.addAndMakeVisible(c);
    add(logo,{24,12,256,46}); logo.setTitle("About " PLUGIN_TITLE); logo.onClick=[this]{ about.setVisible(!about.isVisible()); about.toFront(false); };
    add(before,{302,20,32,30}); add(preset,{340,20,500,30}); add(after,{846,20,32,30}); preset.setTitle("Preset"); before.setTitle("Previous preset"); after.setTitle("Next preset"); preset.getProperties().set("size",17.f); preset.getProperties().set("well",true); saveName.getProperties().set("loose",true);
    before.onClick=[this]{stepPreset(-1);}; after.onClick=[this]{stepPreset(1);}; preset.onClick=[this]{choosePreset();};
    add(name,{342,20,406,28}); add(saveName,{758,21,82,28}); name.setFont(look.text(17.f)); name.setTextToShowWhenEmpty("Name your preset",VioletLook::ink(.5f)); name.setInputRestrictions(40); name.setTitle("Preset name"); name.setJustification(juce::Justification::centredLeft);
    auto keep=[this]{ const auto n=name.getText(); const auto v=processor.presetSettings(); if(UserPresets::save(n,v)) { processor.loadPreset(UserPresets::cleanName(n),v); askName(false); } }; saveName.onClick=keep; name.onReturnKey=keep; name.onEscapeKey=[this]{askName(false);}; askName(false);
    auto toggle=[this](juce::TextButton& b,const char* id) { b.setClickingTogglesState(true); buttonLinks.push_back(std::make_unique<Attach::ButtonAttachment>(processor.parameters,id,b)); };
    add(side,{912,20,112,30}); add(bypass,{1032,20,112,30}); toggle(side,"side"); toggle(bypass,"bypass"); side.setTooltip("Listen to the track chosen in the Side Chain menu instead of this one");
    const char* names[]={"QUICK","MANUAL","TWO STAGE"}; for(int i=0;i<3;++i) { auto& b=speeds[(size_t)i]; b.setButtonText(names[i]); add(b,{40+i*156,580,150,34}); b.getProperties().set("size",15.f); b.onClick=[this,i]{processor.set("speed",(float)i);}; }
    add(match,{40,640,306,40}); add(automatic,{352,640,150,40}); for(auto* b : {&match,&automatic}) { b->getProperties().set("tall",true); b->getProperties().set("size",b==&match?16.f:15.f); } toggle(automatic,"autogain");
    match.setTooltip("Press it while the voice plays. It sets the threshold for this voice, and every preset fits it from then on"); automatic.setTooltip("Gives back the loudness that the compressor takes. GAIN adds to it");
    match.onClick=[this]{ if(processor.matchVoice()) say("VOICE "+juce::String(juce::roundToInt(processor.voiceLevel()))+" dB SET",3000); else say("PLAY THE VOICE",2500); };
    hint.setBounds(43,615,460,19); window.addAndMakeVisible(hint);
    auto knob=[this,add](const Place& w,bool large,juce::Rectangle<int> r) { auto k=std::make_unique<MetalKnob>(look,w.name,w.id,large); add(*k,r); knobLinks.push_back(std::make_unique<Attach::SliderAttachment>(processor.parameters,w.id,*k)); auto* q=processor.parameters.getParameter(w.id); k->setDoubleClickReturnValue(true,q->convertFrom0to1(q->getDefaultValue())); knobs.push_back(std::move(k)); };
    for(int i=0;i<5;++i) knob(big[i],true,juce::Rectangle<float>((float)bigX+bigStep*(float)i-75.f,(float)bigY-76.f,150.f,158.f).toNearestInt());
    for(int i=0;i<4;++i) knob(small[i],false,juce::Rectangle<float>((float)smallX+smallStep*(float)i-55.f,(float)smallY-54.f,110.f,122.f).toNearestInt());
    about.words=PLUGIN_TITLE " " PLUGIN_VERSION " by Elijah Tenta, " PLUGIN_MAKER "\n\nA vocal compressor that lets go in two stages, the way an optical one does. Press MATCH MY VOICE while you sing or play the track, then pick a preset.\n\nBehind the glass: a liquid crystal seen through polarised light.\n\nMade with JUCE. Typefaces Chakra Petch, Michroma and DSEG, SIL Open Font License."; window.addChildComponent(about); about.setBounds(292,66,596,250);
    const float size=juce::jlimit(.6f,2.f,(float)processor.parameters.state.getProperty("windowScale",.9));
    setResizable(true,true); getConstrainer()->setFixedAspectRatio((double)baseWidth/baseHeight); setResizeLimits(baseWidth*6/10,baseHeight*6/10,baseWidth*2,baseHeight*2);
    setSize(juce::roundToInt((float)baseWidth*size),juce::roundToInt((float)baseHeight*size));
    controls(); lastValues.clear(); messageUntil=0; startTimerHz(60);
}
CompressorEditor::~CompressorEditor() { stopTimer(); tips.setLookAndFeel(nullptr); setLookAndFeel(nullptr); }
void CompressorEditor::resized() { const float s=(float)getWidth()/baseWidth; window.setBounds(0,0,baseWidth,baseHeight); panel.setBounds(0,0,baseWidth,baseHeight); window.setTransform(juce::AffineTransform::scale(s)); processor.parameters.state.setProperty("windowScale",s,nullptr); }
void CompressorEditor::askName(bool ask) { for(auto* c : std::initializer_list<juce::Component*>{&name,&saveName}) c->setVisible(ask); preset.setVisible(!ask); if(ask) { name.setText({},false); if(isShowing()) name.grabKeyboardFocus(); } }

void CompressorEditor::choosePreset() {
    own.refresh(); const auto& all=factoryPresets(); juce::PopupMenu menu,sub; juce::String folder; bool holds=false;
    auto close=[&]{ if(folder.isNotEmpty()) menu.addSubMenu(folder,sub,true,nullptr,holds); sub=juce::PopupMenu(); holds=false; };
    for(int i=0;i<(int)all.size();++i) { if(folder!=all[(size_t)i].folder) { close(); folder=all[(size_t)i].folder; } const bool now=i==processor.presetIndex(); sub.addItem(i+1,all[(size_t)i].name,true,now); holds=holds||now; } close();
    menu.addSeparator(); juce::PopupMenu mine; for(int i=0;i<(int)own.items().size();++i) mine.addItem(1000+i,own.items()[(size_t)i].name,true,processor.presetIndex()<0&&processor.presetName()==own.items()[(size_t)i].name); if(!own.items().empty()) mine.addSeparator(); mine.addItem(9001,"Save as new preset"); mine.addItem(9002,"Show presets folder"); menu.addSubMenu("My presets",mine,true,nullptr,processor.presetIndex()<0); menu.setLookAndFeel(&look);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(preset).withMinimumWidth(260),[safe=juce::Component::SafePointer<CompressorEditor>(this)](int r){ if(safe==nullptr||r<=0) return; auto& e=*safe;
        if(r==9001) e.askName(true); else if(r==9002) { UserPresets::folder().createDirectory(); UserPresets::folder().revealToUser(); } else if(r>=1000) { if(r-1000<(int)e.own.items().size()) { const auto& i=e.own.items()[(size_t)(r-1000)]; e.processor.loadPreset(i.name,i.values); } } else e.processor.loadPreset(r-1); });
}
void CompressorEditor::stepPreset(int by) { const int n=(int)factoryPresets().size(),at=processor.presetIndex(); processor.loadPreset(at<0?(by>0?0:n-1):(at+by+n)%n); }

// Words and lamps, looked at ten times a second and touched only when a control has moved
void CompressorEditor::controls() {
    const auto& all=processor.getParameters(); const bool first=(int)lastValues.size()!=all.size(); lastValues.resize((size_t)all.size()); int moved=-1,count=0;
    for(int i=0;i<all.size();++i) if(const float v=all[i]->getValue(); v!=lastValues[(size_t)i]||first) { lastValues[(size_t)i]=v; moved=i; ++count; }
    if(count==1&&!first) if(auto* q=dynamic_cast<juce::RangedAudioParameter*>(all[moved])) for(auto& k : knobs) if(k->getTitle().removeCharacters(" ").equalsIgnoreCase(q->getParameterID())) say(k->getTitle()+" "+k->getTextFromValue(q->convertFrom0to1(q->getValue())).toUpperCase().replace(" : 1",":1").replace(" DB","").replace("%",""),1600);
    const int speed=juce::roundToInt(processor.get("speed")); const bool automaticOn=processor.get("autogain")>.5f;
    if(count>0||lastName!=processor.presetName()) {
        lastName=processor.presetName();
        for(int i=0;i<3;++i) { signs.show(i,i==speed); if(speeds[(size_t)i].getToggleState()!=(i==speed)) speeds[(size_t)i].setToggleState(i==speed,juce::dontSendNotification); }
        signs.show(3,automaticOn); signs.show(5,processor.get("bypass")>.5f); mark.show(processor.get("threshold")); knobs[2]->rest(speed==0); knobs[3]->rest(speed==0);
        hint.show(speed==0?"Fixed at 1 ms and 50 ms, for fast words and peaks":speed==1?"ATTACK and RELEASE set the time, by hand":"Short peaks let go fast, long notes at your RELEASE");
        const int at=processor.presetIndex(); const auto words=(at<0?juce::String("My presets"):juce::String(factoryPresets()[(size_t)at].folder))+"  /  "+processor.presetName()+(processor.presetChanged()?"  (changed)":""); if(preset.getButtonText()!=words) preset.setButtonText(words);
    }
    const bool key=processor.get("side")>.5f; signs.show(4,key&&processor.hasKey());
    const float g=processor.get("gain")+(automaticOn?processor.autoGain():0.f);
    info.show(juce::Time::getMillisecondCounter()<messageUntil?message.toUpperCase():key&&!processor.hasKey()?juce::String("NO SIDE CHAIN"):"GAIN "+juce::String(g>=0?"+":"-")+juce::String(std::abs(g),1)+" dB");
}
void CompressorEditor::timerCallback() {
    if(getPeer()!=nullptr&&!isShowing()) return;
    // The parts of the screen take turns. In one and the same frame a Mac would redraw all that lies between them.
    const int turn=ticks++%6; const float now=processor.takeReduction(); historyReduction=juce::jmax(historyReduction,now); shownReduction=now>shownReduction?now:shownReduction+(now-shownReduction)*.28f; peaks[0]=juce::jmax(peaks[0],processor.takePeak(0)); peaks[1]=juce::jmax(peaks[1],processor.takePeak(1)); historyIn=juce::jmax(historyIn,peaks[0]);
    if(now>=deepest) { deepest=now; heldFor=0; } else if(++heldFor>48) deepest+=(shownReduction-deepest)*.12f;   // the deepest stays for most of a second, so that it can be read
    if(turn%2==0) bar.show(shownReduction,digits.value());
    else if(turn==1) { history.add(juce::Decibels::gainToDecibels(historyIn,-90.f),historyReduction); historyIn=historyReduction=0; }
    else if(turn==3) { levels.show(juce::Decibels::gainToDecibels(peaks[0],-90.f),juce::Decibels::gainToDecibels(peaks[1],-90.f)); peaks={}; }
    else { digits.show(deepest); controls(); }
}
