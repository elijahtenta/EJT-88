#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
// Controls that belong to the song or the moment, not to a preset
bool ownedByPreset(const juce::String& id) { return id!="bypass"&&id!="side"; }
juce::String plain(const juce::String& s) { return s.toLowerCase().removeCharacters(" -_/"); }
}

juce::AudioProcessorValueTreeState::ParameterLayout CompressorProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto number=[&](const char* id,const char* name,float low,float high,float start,const char* unit,float middle=0.f,float step=.1f) {
        juce::NormalisableRange<float> range(low,high,step); if(middle>0.f) range.setSkewForCentre(middle);
        l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(id,1),name,range,start,juce::AudioParameterFloatAttributes().withLabel(unit)));
    };
    auto toggle=[&](const char* id,const char* name,bool start) { l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(id,1),name,start)); };
    number("threshold","Threshold",-60.f,0.f,-22.f,"dB"); number("ratio","Ratio",1.5f,20.f,4.f,":1",4.5f); number("attack","Attack",.1f,300.f,10.f,"ms",12.f); number("release","Release",30.f,5000.f,220.f,"ms",300.f,1.f); number("gain","Gain",-12.f,24.f,0.f,"dB");
    number("lowcut","Low cut",20.f,500.f,90.f,"Hz",110.f,1.f); number("smooth","Smooth",0.f,100.f,30.f,"%"); number("tube","Tube",0.f,100.f,25.f,"%"); number("mix","Mix",0.f,100.f,100.f,"%");
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID("speed",1),"Speed",juce::StringArray{"Quick","Manual","Two stage"},2));
    toggle("autogain","Auto gain",true); toggle("side","Side chain",false); toggle("bypass","Bypass",false);
    return l;
}

CompressorProcessor::CompressorProcessor()
    : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withInput("Side Chain",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)), parameters(*this,nullptr,"COMP",layout()) {
    auto p=[this](const char* id) { auto* v=parameters.getRawParameterValue(id); jassert(v!=nullptr); return v; };
    raw={p("threshold"),p("ratio"),p("attack"),p("release"),p("gain"),p("lowcut"),p("smooth"),p("tube"),p("mix"),p("speed"),p("autogain"),p("side"),p("bypass")};
    UserPresets::carryOver(); loadPreset(0);
}

// The loudness that the compressor takes from a voice at the level MATCH heard. It hangs on the controls alone, so every bounce comes out the same.
float CompressorProcessor::autoGain() const { return .74f*Compressor::curve(voice.load(std::memory_order_relaxed)-raw.threshold->load(std::memory_order_relaxed),1.f-1.f/juce::jmax(1.f,raw.ratio->load(std::memory_order_relaxed))); }

CompSettings CompressorProcessor::read() const {
    auto f=[](std::atomic<float>* p,float by=1.f) { return p->load(std::memory_order_relaxed)*by; };
    CompSettings s; s.threshold=f(raw.threshold); s.ratio=f(raw.ratio); s.attack=f(raw.attack); s.release=f(raw.release); s.gain=f(raw.gain)+(f(raw.autogain)>.5f?autoGain():0.f);
    s.lowCut=f(raw.lowcut); s.smooth=f(raw.smooth,.01f); s.tube=f(raw.tube,.01f); s.mix=f(raw.mix,.01f); s.speed=(Speed)juce::roundToInt(f(raw.speed)); s.bypass=f(raw.bypass)>.5f;
    return s;
}

bool CompressorProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    const auto in=l.getMainInputChannelSet(),out=l.getMainOutputChannelSet(),one=juce::AudioChannelSet::mono(),two=juce::AudioChannelSet::stereo();
    if(l.inputBuses.size()>1) { const auto& key=l.inputBuses.getReference(1); if(!key.isDisabled()&&key!=one&&key!=two) return false; }
    return (in==one&&(out==one||out==two))||(in==two&&out==two);
}
void CompressorProcessor::prepareToPlay(double rate,int) { resetWanted=false; engine.prepare(rate); }

void CompressorProcessor::processBlock(juce::AudioBuffer<float>& audio,juce::MidiBuffer&) {
    juce::ScopedNoDenormals fast;
    const int n=audio.getNumSamples(),ins=getMainBusNumInputChannels(),outs=getMainBusNumOutputChannels();
    if(n==0||outs==0||audio.getNumChannels()<outs) return;
    if(resetWanted.exchange(false)) engine.reset();
    const float *key=nullptr,*keyRight=nullptr;
    if(getBusCount(true)>1&&getBus(true,1)->isEnabled()) { const int first=getChannelIndexInProcessBlockBuffer(true,1,0),count=getChannelCountOfBus(true,1); if(count>0&&first<audio.getNumChannels()) { key=audio.getReadPointer(first); if(count>1&&first+1<audio.getNumChannels()) keyRight=audio.getReadPointer(first+1); } }
    keyThere.store(key!=nullptr,std::memory_order_relaxed); if(raw.side->load(std::memory_order_relaxed)<.5f) key=keyRight=nullptr;
    const auto settings=read(); auto raise=[](std::atomic<float>& a,float v) { if(v>a.load(std::memory_order_relaxed)) a.store(v,std::memory_order_relaxed); };
    auto loudest=[&](int channels) { float v=0; for(int c=0;c<channels;++c) v=juce::jmax(v,audio.getMagnitude(c,0,n)); return v; };
    raise(peaks[0],loudest(juce::jmin(ins,outs)));
    auto* left=audio.getWritePointer(0);
    if(outs>=2&&ins>=2) engine.process(left,audio.getWritePointer(1),key,keyRight,n,settings);
    // From mono to stereo the side chain sits where the right side goes, so all of it is read before the right side is written
    else { engine.process(left,nullptr,key,keyRight,n,settings); if(outs>=2) audio.copyFrom(1,0,audio,0,0,n); }
    raise(peaks[1],loudest(outs)); raise(deepest,engine.takeReduction());
}
void CompressorProcessor::processBlockBypassed(juce::AudioBuffer<float>& audio,juce::MidiBuffer&) { if(getMainBusNumInputChannels()<2&&getMainBusNumOutputChannels()>1) audio.copyFrom(1,0,audio,0,0,audio.getNumSamples()); }

//==============================================================================
void CompressorProcessor::set(const juce::String& id,float value) {
    if(auto* p=parameters.getParameter(id)) { const float v=p->convertTo0to1(value); if(std::abs(v-p->getValue())>1.0e-6f) { p->beginChangeGesture(); p->setValueNotifyingHost(v); p->endChangeGesture(); } }
}
PresetValues CompressorProcessor::presetSettings() const {
    PresetValues v; for(auto* p : getParameters()) if(auto* q=dynamic_cast<juce::RangedAudioParameter*>(p)) if(ownedByPreset(q->getParameterID())) v[q->getParameterID()]=q->convertFrom0to1(q->getValue());
    v["threshold"]+=usualVoice-voice.load(); return v;
}
void CompressorProcessor::apply(const PresetValues& given) {
    PresetValues all; for(auto* p : getParameters()) if(auto* q=dynamic_cast<juce::RangedAudioParameter*>(p)) if(ownedByPreset(q->getParameterID())) { const auto id=q->getParameterID(); const auto at=given.find(id); all[id]=at==given.end()||!std::isfinite(at->second)?q->convertFrom0to1(q->getDefaultValue()):id=="threshold"?at->second:q->convertFrom0to1(juce::jlimit(0.f,1.f,q->convertTo0to1(at->second))); }
    presetValues=all; for(auto& [id,value] : all) set(id,id=="threshold"?juce::jlimit(-60.f,0.f,value+voice.load()-usualVoice):value);
}
void CompressorProcessor::loadPreset(int index) {
    const auto& all=factoryPresets(); index=juce::jlimit(0,(int)all.size()-1,index); PresetValues v;
    for(auto& word : juce::StringArray::fromTokens(all[(size_t)index].settings," ","")) {
        const auto id=word.upToFirstOccurrenceOf("=",false,false),value=word.fromFirstOccurrenceOf("=",false,false); auto* p=parameters.getParameter(id); jassert(p!=nullptr); if(p==nullptr) continue;
        if(auto* c=dynamic_cast<juce::AudioParameterChoice*>(p)) { int which=-1; for(int i=0;i<c->choices.size();++i) if(plain(c->choices[i])==plain(value)) which=i; jassert(which>=0); v[id]=(float)juce::jmax(0,which); }
        else v[id]=value.getFloatValue();
    }
    apply(v); currentPreset=index; currentName=all[(size_t)index].name;
}
void CompressorProcessor::loadPreset(const juce::String& name,const PresetValues& v) { apply(v); currentPreset=-1; currentName=name; }
bool CompressorProcessor::presetChanged() const {
    for(auto& [id,value] : presetValues) if(auto* p=parameters.getParameter(id)) if(std::abs(p->getValue()-p->convertTo0to1(id=="threshold"?juce::jlimit(-60.f,0.f,value+voice.load()-usualVoice):value))>.003f) return true;
    return false;
}
bool CompressorProcessor::matchVoice() {
    float db=0; if(!engine.heardLevel(db)) return false;
    voice=juce::jlimit(-48.f,6.f,db); const auto at=presetValues.find("threshold"); set("threshold",juce::jlimit(-60.f,0.f,(at!=presetValues.end()?at->second:-22.f)+voice.load()-usualVoice)); set("autogain",1.f); updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true)); return true;
}

//==============================================================================
void CompressorProcessor::getStateInformation(juce::MemoryBlock& out) {
    auto state=parameters.copyState(); state.setProperty("preset",currentName,nullptr); state.setProperty("own",currentPreset<0,nullptr); state.setProperty("voice",voice.load(),nullptr);
    juce::ValueTree kept("KEPT"); for(auto& [id,v] : presetValues) kept.setProperty(id,v,nullptr);   // so the window can still tell whether a preset was changed
    state.removeChild(state.getChildWithName("KEPT"),nullptr); state.appendChild(kept,nullptr);
    if(auto xml=state.createXml()) copyXmlToBinary(*xml,out);
}
void CompressorProcessor::setStateInformation(const void* data,int size) {
    const auto xml=getXmlFromBinary(data,size); if(xml==nullptr||!xml->hasTagName(parameters.state.getType())) return;
    auto state=juce::ValueTree::fromXml(*xml); const auto kept=state.getChildWithName("KEPT"); state.removeChild(kept,nullptr);
    for(int i=state.getNumChildren();--i>=0;) if(!std::isfinite((double)state.getChild(i).getProperty("value"))) state.removeChild(i,nullptr);   // a damaged value falls back
    const auto level=(float)state.getProperty("voice",usualVoice); voice=std::isfinite(level)?juce::jlimit(-48.f,6.f,level):usualVoice;
    const auto name=state.getProperty("preset").toString(); const bool own=state.getProperty("own");
    currentPreset=own?-1:0; currentName=name; if(!own) for(int i=0;i<(int)factoryPresets().size();++i) if(name==factoryPresets()[(size_t)i].name) currentPreset=i;
    presetValues.clear(); for(int i=0;i<kept.getNumProperties();++i) { const auto id=kept.getPropertyName(i); if(const float v=kept.getProperty(id); std::isfinite(v)) presetValues[id.toString()]=v; }
    parameters.replaceState(state);
}

juce::AudioProcessorEditor* CompressorProcessor::createEditor() { return new CompressorEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CompressorProcessor(); }
