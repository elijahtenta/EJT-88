#include "PluginEditor.h"
#include <cstdio>
#include <ctime>
static double cpu(){timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return (double)t.tv_sec*1e3+(double)t.tv_nsec*1e-6;}
// WindowTests <output folder> [preset] [control=value,...]: draws the window after some seconds of a made-up voice, and measures what its parts cost
int main(int c,char** v) {
    juce::ScopedJuceInitialiser_GUI gui; const juce::File out(c>1?v[1]:"/tmp"); auto wait=[](int ms){juce::MessageManager::getInstance()->runDispatchLoopUntil(ms);};
    CompressorProcessor p; if(c>2) p.loadPreset(std::atoi(v[2])); bool about=false; if(c>3) for(auto& w : juce::StringArray::fromTokens(v[3],",","")) { if(w=="about") about=true; else p.set(w.upToFirstOccurrenceOf("=",false,false),w.fromFirstOccurrenceOf("=",false,false).getFloatValue()); }
    p.setRateAndBufferSizeDetails(48000,480); p.prepareToPlay(48000,480); std::unique_ptr<juce::AudioProcessorEditor> e(p.createEditor()); auto* o=dynamic_cast<CompressorEditor*>(e.get()); e->setSize(o->baseWidth,o->baseHeight); wait(30);
    juce::AudioBuffer<float> b(4,480); juce::MidiBuffer m; double phase=0; long long at=0; int bad=0;
    for(int block=0;block<690;++block) { for(int i=0;i<480;++i,++at) { const double t=(double)at/48000,word=std::fmod(t,.62),line=std::fmod(t,3.4); const double loud=line>2.9?.012:(.10+.22*std::pow(std::sin(t*1.9),2.0))*std::exp(-word*2.6)*juce::jmin(1.0,word*60); phase+=2*juce::MathConstants<double>::pi*220/48000; const auto s=(float)(loud*(std::sin(phase)+.6*std::sin(2*phase)+.4*std::sin(3*phase))); for(int k=0;k<4;++k) b.setSample(k,i,s); } p.processBlock(b,m); if(block==500&&!p.matchVoice()) { printf("FAIL match heard nothing\n"); ++bad; } if(block%5!=4||block<100) for(int k=0;k<(block%5<1?2:1);++k) o->tick(); }
    if(about) for(auto* k : e->getChildComponent(0)->getChildComponent(0)->getChildren()) if(k->getTitle().startsWith("About")) dynamic_cast<juce::Button*>(k)->onClick();
    auto image=e->createComponentSnapshot(e->getLocalBounds(),true,2.f); juce::File f=out.getChildFile("window.png"); f.deleteFile(); { juce::FileOutputStream s(f); juce::PNGImageFormat().writeImageToStream(image,s); }
    juce::Image im(juce::Image::RGB,2*o->baseWidth,2*o->baseHeight,true); auto draw=[&](juce::Rectangle<int> r){ juce::Graphics g(im); g.reduceClipRegion(r*2); g.addTransform(juce::AffineTransform::scale(2)); const double t=cpu(); e->paintEntireComponent(g,true); return cpu()-t; };
    draw(e->getLocalBounds()); auto many=[&](juce::Rectangle<int> r,int n){ double t=0; for(int i=0;i<n;++i) t+=draw(r); return t/n; };
    printf("reduction bar %.3f ms, digits %.3f ms, one step of the picture %.3f ms, levels %.3f ms, big knob %.2f ms, small knob %.2f ms, whole window %.1f ms\n",many({420,264,560,26},40),many({66,120,306,108},40),many({600,124,34,128},40),many({1010,122,104,168},40),many({62,372,150,158},20),many({551,564,110,122},20),many(e->getLocalBounds(),3));
    e.reset(); return bad;
}
