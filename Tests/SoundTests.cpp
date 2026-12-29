// Offline checks of the sound. SoundTests [part ...] runs the named parts: basics times tone match rates moves state presets cost. None: all.
#include "PluginProcessor.h"
#include <cstdio>
#include <ctime>
using Buffer=juce::AudioBuffer<float>; static int bad=0, done=0;
static void check(bool ok,const juce::String& what) { ++done; if(!ok) ++bad; printf("%s %s\n",ok?"  ok ":"FAIL ",what.toRawUTF8()); }
static double cpu(){timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return (double)t.tv_sec+(double)t.tv_nsec*1e-9;}
static juce::String s1(double v,int d=1) { return juce::String(v,d); }
struct Rig {
    CompressorProcessor p; double rate; int block,ins,outs,key;
    Rig(double r=48000,int b=512,int i=2,int o=2,int k=0) : rate(r), block(b), ins(i), outs(o), key(k) {
        auto set=[](int n){ return n==0?juce::AudioChannelSet::disabled():n==1?juce::AudioChannelSet::mono():juce::AudioChannelSet::stereo(); };
        juce::AudioProcessor::BusesLayout l; l.inputBuses.add(set(i)); l.inputBuses.add(set(k)); l.outputBuses.add(set(o)); if(!p.setBusesLayout(l)) { printf("FAIL layout refused\n"); ++bad; } p.setRateAndBufferSizeDetails(r,b); p.prepareToPlay(r,b);
    }
    Rig& plain() { for(auto* id : {"smooth","tube","gain","autogain"}) p.set(id,0); p.set("mix",100); p.set("lowcut",20); p.set("speed",1); p.prepareToPlay(rate,block); return *this; }
    Rig& with(std::initializer_list<std::pair<const char*,float>> v) { for(auto& q : v) p.set(q.first,q.second); p.prepareToPlay(rate,block); return *this; }
    void run(Buffer& a,std::function<void(int)> before=nullptr) { juce::MidiBuffer m; const int ch=juce::jmax(ins+key,outs); jassert(a.getNumChannels()>=ch); for(int at=0;at<a.getNumSamples();at+=block) { if(before) before(at); const int n=juce::jmin(block,a.getNumSamples()-at); Buffer part(a.getArrayOfWritePointers(),ch,at,n); p.processBlock(part,m); } }
};
// A made-up singer: buzz through moving formants, with S sounds, in lines with gaps between
static Buffer singer(double rate,double seconds,float level=.35f,int channels=2,float sharp=1.f) {
    const int n=(int)(rate*seconds); Buffer b(channels,n); juce::Random r(7); double ph=0; float z[3][2]{},last=0; const float forms[4][3]={{730,1090,2440},{270,2290,3010},{530,1840,2480},{570,840,2410}}; float peak=0;
    for(int i=0;i<n;++i) { const double t=i/rate,inLine=std::fmod(t,3.2),note=std::floor(inLine/.4); const bool on=inLine<2.2; const double f0=180*std::pow(2.0,std::fmod(note*5,7)/12.0)*(1+.012*std::sin(2*3.14159*5.5*t)); ph+=f0/rate; if(ph>=1) ph-=1; const double in=std::fmod(inLine,.4); const float e=on?(float)(juce::jmin(1.0,in/.02)*juce::jmin(1.0,(.4-in)/.05)*(.55+.45*std::sin(note*1.7+t*.4))):0.f; const bool ess=on&&in>.33; float src=(float)(1-2*ph)*e*(ess?0.f:1.f),v=0; const auto* q=forms[(int)note%4];
        for(int k=0;k<3;++k) { const double w=2*3.14159*q[k]/rate,rr=std::exp(-3.14159*90/rate); const float y=src+(float)(2*rr*std::cos(w))*z[k][0]-(float)(rr*rr)*z[k][1]; z[k][1]=z[k][0]; z[k][0]=y; v+=y*(float)(1-rr)*(k==0?1.f:.5f); }
        const float w=r.nextFloat()*2-1,hp=w-last; last=w; if(ess) v+=hp*.22f*sharp; peak=juce::jmax(peak,std::abs(v)); b.setSample(0,i,v); }
    b.applyGain(0,0,n,level/peak); for(int c=1;c<channels;++c) b.copyFrom(c,0,b,0,0,n); return b;
}
static float db(double v) { return (float)(20*std::log10(juce::jmax(v,1e-12))); }
static double rms(const Buffer& b,int c,int from,int n) { return b.getRMSLevel(c,from,juce::jmin(n,b.getNumSamples()-from)); }
static float peakOf(const Buffer& b,int from=0,int n=-1) { return b.getMagnitude(from,n<0?b.getNumSamples()-from:n); }
static bool finite(const Buffer& b) { for(int c=0;c<b.getNumChannels();++c) for(int i=0;i<b.getNumSamples();++i) if(!std::isfinite(b.getSample(c,i))) return false; return true; }
static float apart(const Buffer& a,const Buffer& b,int channels=2) { float d=0; for(int c=0;c<channels;++c) for(int i=0;i<a.getNumSamples();++i) d=juce::jmax(d,std::abs(a.getSample(c,i)-b.getSample(c,i))); return d; }
static float corner(const Buffer& b,int c,int from,int to) { float m=0; for(int i=from+3;i<to;++i) m=juce::jmax(m,std::abs(b.getSample(c,i)-3*b.getSample(c,i-1)+3*b.getSample(c,i-2)-b.getSample(c,i-3))); return m; }
static Buffer sine(double rate,double seconds,double hz,std::function<double(double)> level) { Buffer b(2,(int)(rate*seconds)); for(int i=0;i<b.getNumSamples();++i) { const double t=i/rate; const auto s=(float)(level(t)*std::sin(2*3.14159265358979*hz*t)); b.setSample(0,i,s); b.setSample(1,i,s); } return b; }
static double tone(const Buffer& b,double rate,double hz,int from,int n) { double x=0,y=0,w=0; for(int i=0;i<n;++i) { const double q=.5-.5*std::cos(2*3.14159265358979*i/n),a=2*3.14159265358979*hz*(from+i)/rate; x+=q*b.getSample(0,from+i)*std::cos(a); y+=q*b.getSample(0,from+i)*std::sin(a); w+=q; } return 2*std::sqrt(x*x+y*y)/w; }
static double lin(double d) { return std::pow(10.0,d/20); }

static void basics() {
    { Rig r; check(r.p.getLatencySamples()==0,"no latency"); }
    { Rig r; auto b=singer(48000,3); const Buffer in(b); r.with({{"mix",0},{"gain",9}}); r.run(b); check(apart(b,in)<1e-30f,"mix at 0 is the voice itself, difference "+juce::String(apart(b,in))); }
    { Rig r; auto b=singer(48000,3); const Buffer in(b); r.with({{"bypass",1}}); r.run(b); check(apart(b,in)<1e-30f,"bypass is exact, difference "+juce::String(apart(b,in))); }
    { Rig r; Buffer b(2,96000); b.clear(); r.run(b); check(peakOf(b)==0.f,"silence in, silence out"); }
    { Rig r; auto b=singer(48000,3); r.run(b); Buffer q(2,48000*6); q.clear(); r.run(q); check(peakOf(q,48000)<1e-30f,"and silence after singing, "+juce::String(peakOf(q,48000))); }
    { Rig r; auto b=singer(48000,3,.05f); const Buffer in(b); r.plain().with({{"threshold",0}}); r.run(b); check(apart(b,in)<1e-6f,"below the threshold, with tube and smooth at 0, nothing changes, difference "+juce::String(apart(b,in))); }
    // how much it holds back once it has settled
    for(float ratio : {2.f,4.f,10.f}) for(float over : {0.f,10.f,20.f}) { Rig r; r.plain().with({{"ratio",ratio},{"threshold",-30},{"attack",5},{"release",400}}); auto b=sine(48000,3,1000,[&](double){ return lin(-30+over); }); r.run(b); const float got=-30+over-(db(tone(b,48000,1000,96000,24000))),want=Compressor::curve(over,1-1/ratio); check(std::abs(got-want)<.5f,s1(ratio,0)+":1, "+s1(over,0)+" dB over: "+s1(got,2)+" dB held back, the curve says "+s1(want,2)); }
    { Rig r; r.plain().with({{"threshold",-30}}); auto b=sine(48000,2,1000,[](double){ return .3; }); b.applyGain(1,0,b.getNumSamples(),.1f); r.run(b); const float side=db(rms(b,0,60000,30000))-db(rms(b,1,60000,30000)); check(std::abs(side-20)<.01f,"both sides get the same gain, the picture stays: "+s1(side,3)+" dB apart as before"); }
    { auto held=[](double hz,float cut) { Rig r; r.plain().with({{"threshold",-30},{"lowcut",cut}}); auto b=sine(48000,2,hz,[](double){ return .3; }); r.run(b); return db(.3)-db(tone(b,48000,hz,48000,40000)); }; const float a=held(60,20),c=held(60,200),d=held(1000,200); check(a>9&&c<a-7&&d>11,"low cut: a 60 Hz rumble holds back "+s1(a)+" dB, with the cut at 200 Hz "+s1(c)+" dB, a voice still "+s1(d)+" dB"); }
    { Rig r(48000,512,2,2,2); r.plain().with({{"threshold",-30},{"side",1}}); Buffer b(4,96000); auto v=sine(48000,2,500,[](double){ return .05; }),k=sine(48000,2,1000,[](double t){ return t<1?0.0:.5; }); for(int c=0;c<2;++c) { b.copyFrom(c,0,v,c,0,96000); b.copyFrom(c+2,0,k,c,0,96000); } r.run(b); const float before=db(tone(b,48000,500,20000,20000)),after=db(tone(b,48000,500,70000,20000)); check(std::abs(before-db(.05))<.3f&&after<before-12,"side chain: "+s1(before-after)+" dB down when the other track plays, untouched when not"); }
    { Rig r(48000,512,1,2,2); r.plain().with({{"threshold",-30},{"side",1}}); Buffer b(3,96000); auto v=sine(48000,2,500,[](double){ return .05; }),k=sine(48000,2,1000,[](double){ return .5; }); b.copyFrom(0,0,v,0,0,96000); b.copyFrom(1,0,k,0,0,96000); b.copyFrom(2,0,k,0,0,96000); r.run(b); check(apart(b,b)==0&&db(rms(b,0,48000,40000))<db(.05)-12&&std::abs(db(rms(b,0,48000,40000))-db(rms(b,1,48000,40000)))<.001f,"side chain from mono to stereo"); }
    { Rig r; Buffer b(2,48000); b.clear(); b.setSample(0,100,std::numeric_limits<float>::quiet_NaN()); b.setSample(1,300,std::numeric_limits<float>::infinity()); r.run(b); auto v=singer(48000,2); r.run(v); check(finite(v)&&peakOf(v,24000)>.05f,"a broken sample does no lasting harm"); }
}
// milliseconds until the reduction has gone <share> of the way
static double reach(Rig& r,const Buffer& in,Buffer& out,double from,double to,double share,double hz) { juce::ignoreUnused(r,hz); const int a=(int)(from*48000),b=(int)(to*48000); auto gain=[&](int i) { double x=0,y=0; for(int k=-24;k<24;++k) { x+=std::abs(in.getSample(0,i+k)); y+=std::abs(out.getSample(0,i+k)); } return db(y/x); }; const float g0=gain(a+24-48),g1=gain(b-30); for(int i=a+24;i<b-30;++i) if(std::abs(gain(i)-g0)>=share*std::abs(g1-g0)) return (i-a)/48.0; return -1; }
static void times() {
    for(float ms : {.1f,1.f,10.f,50.f,200.f}) { Rig r; r.plain().with({{"threshold",-40},{"ratio",4},{"attack",ms},{"release",300}}); auto b=sine(48000,3,4000,[](double t){ return t<1?.02:.5; }); const Buffer in(b); r.run(b); const double got=reach(r,in,b,1,3,.632,4000); check(std::abs(got-ms)<ms*.35+.6,"attack "+s1(ms)+" ms: "+s1(got,2)+" ms to 63 percent"); }
    for(float ms : {50.f,200.f,1000.f}) { Rig r; r.plain().with({{"threshold",-40},{"ratio",4},{"attack",5},{"release",ms}}); auto b=sine(48000,12,4000,[](double t){ return t<1.5?.5:.02; }); const Buffer in(b); r.run(b); const double got=reach(r,in,b,1.5,12,.632,4000); check(std::abs(got-ms)<ms*.2+8,"release "+s1(ms,0)+" ms: "+s1(got,0)+" ms to 63 percent"); }
    { auto back=[](float speed,double length) { Rig r; r.plain().with({{"threshold",-40},{"attack",40},{"release",800},{"speed",speed}}); auto b=sine(48000,1+length+6,4000,[=](double t){ return t>1&&t<1+length?.5:.02; }); const Buffer in(b); r.run(b); return reach(r,in,b,1+length,1+length+5,.5,4000); };
      const double a=back(2,.008),b=back(2,1.0),q=back(0,1.0); check(a<90&&b>250&&q<90,"two stage: half back in "+s1(a,0)+" ms after a short peak and "+s1(b,0)+" ms after a long note, quick in "+s1(q,0)+" ms"); }
}
static void toneChecks() {
    // overtones that the tube makes, and what folds back
    for(float t : {0.f,25.f,50.f,100.f}) { Rig r; r.plain().with({{"threshold",0},{"tube",t}}); auto b=sine(48000,2,200,[](double){ return .25; }); r.run(b); const double f=tone(b,48000,200,40000,48000); double all=0; juce::String each; for(int h=2;h<=6;++h) { const double q=tone(b,48000,200*h,40000,48000); all+=q*q; if(h<4) each<<" "<<s1(100*q/f,3); } const double thd=100*std::sqrt(all)/f; check(t==0?thd<.002:thd<8&&thd>.01,"tube "+s1(t,0)+" at -12 dB: "+s1(thd,3)+" percent (2nd, 3rd:"+each+"), level "+s1(db(f/.25),2)+" dB"); }
    { Rig r(44100); r.plain().with({{"threshold",0},{"tube",100}}); auto b=sine(44100,2,9000,[](double){ return .5; }); r.run(b); const float fold=db(tone(b,44100,44100-36000,40000,40000)/tone(b,44100,9000,40000,40000)); check(fold<-60,"a loud 9 kHz tone, tube at 100: the loudest fold back is "+s1(fold)+" dB"); }
    { Rig r; r.plain().with({{"threshold",0},{"tube",50}}); for(double hz : {40.0,1000.0,10000.0,18000.0}) { auto b=sine(48000,1,hz,[](double){ return .1; }); r.run(b); const float d=db(tone(b,48000,hz,20000,24000)/.1); check(std::abs(d)<.3f,"flat at "+s1(hz,0)+" Hz: "+s1(d,2)+" dB"); } }
    // holding a low note without buzzing
    for(float hz : {80.f,200.f}) for(float speed : {0.f,1.f,2.f}) { Rig r; r.plain().with({{"threshold",-30},{"attack",8},{"release",240},{"speed",speed}}); auto b=sine(48000,3,hz,[](double){ return .3; }); r.run(b); const double f=tone(b,48000,hz,90000,48000); double all=0; for(int h=2;h<=7;++h) all+=std::pow(tone(b,48000,hz*h,90000,48000),2); check(100*std::sqrt(all)/f<(hz<100?3.:1.2),"a "+s1(hz,0)+" Hz note held back "+s1(db(.3/f))+" dB, speed "+s1(speed,0)+": "+s1(100*std::sqrt(all)/f,2)+" percent of overtones"); }
    // S sounds
    { auto parts=[](float smooth) { Rig r; r.with({{"smooth",smooth},{"tube",0},{"threshold",-28},{"ratio",5}}); auto v=singer(48000,13,.35f,2,2.5f); r.run(v); double s=0,w=0; for(int l=1;l<4;++l) for(int k=0;k<5;++k) { const int at=(int)(48000*(3.2*l+.4*k)); s+=juce::square(rms(v,0,at+(int)(48000*.345),1800)); w+=juce::square(rms(v,0,at+4800,9600)); } return std::pair<float,float>(db(std::sqrt(s/15)),db(std::sqrt(w/15))); }; const auto a=parts(0),b=parts(100),m=parts(35); check(b.first<a.first-3&&std::abs(b.second-a.second)<.6f,"smooth at 100: sharp S sounds "+s1(b.first-a.first)+" dB, words "+s1(b.second-a.second)+" dB; at 35: "+s1(m.first-a.first)+" and "+s1(m.second-a.second)+". S against words before: "+s1(a.first-a.second)); }
}
static void match() {
    for(float level : {.02f,.1f,.35f,.95f}) { Rig r; auto v=singer(48000,13,level); { auto first=singer(48000,8,level); r.run(first); } const bool heard=r.p.matchVoice(); r.p.takeReduction(); const double was=rms(v,0,48000,576000); r.run(v); const float loud=db(rms(v,0,48000,576000))-db(was),most=r.p.takeReduction(); check(heard&&most>4&&most<11.f&&std::abs(loud)<1.f,"voice peaks at "+s1(db(level),0)+" dB, heard "+s1(r.p.voiceLevel())+": deepest "+s1(most)+" dB, loudness "+s1(loud,2)+" dB"); }
    { Rig r; Buffer b(2,480000); b.clear(); r.run(b); check(!r.p.matchVoice(),"match needs a voice"); }
    { Rig r; auto v=singer(48000,8,.1f); r.run(v); r.p.matchVoice(); const float a=r.p.get("threshold"); r.p.matchVoice(); const float c=r.p.get("threshold"); check(std::abs(a-c)<.11f&&!r.p.presetChanged(),"pressing it twice changes nothing more"); r.p.loadPreset(3); check(!r.p.presetChanged()&&std::abs(r.p.get("threshold")-(r.p.voiceLevel()+14-22))<.11f,"and the next preset fits the voice too"); }
}
static void rates() {
    for(double rate : {44100.0,48000.0,88200.0,96000.0,176400.0,192000.0}) { Rig r(rate,256); auto b=singer(rate,5); const double before=rms(b,0,0,b.getNumSamples()); r.run(b); check(finite(b)&&peakOf(b)<1.2f,s1(rate/1000)+" kHz: loudness "+s1(db(rms(b,0,0,b.getNumSamples()))-db(before),2)+" dB, deepest "+s1(r.p.takeReduction())); }
    Buffer first; for(int block : {1,17,32,64,128,441,512,1024,4096}) { Rig r(48000,block); auto b=singer(48000,3); r.run(b); if(block==1) first=b; else check(apart(b,first)<2e-5f,"block "+juce::String(block)+" same as block 1, difference "+juce::String(apart(b,first))); }
    for(auto io : {std::array<int,3>{1,1,0},{1,2,0},{2,2,0},{1,1,1},{1,2,1},{2,2,1},{1,1,2},{1,2,2},{2,2,2}}) { Rig r(48000,512,io[0],io[1],io[2]); auto b=singer(48000,2,.35f,juce::jmax(io[0]+io[2],io[1])); const Buffer in(b); r.run(b); check(finite(b)&&apart(b,in,1)>.01f&&(io[1]<2||[&]{ float d=0; for(int i=0;i<b.getNumSamples();++i) d=juce::jmax(d,std::abs(b.getSample(0,i)-b.getSample(1,i))); return d; }()==0),juce::String(io[0])+" in, "+juce::String(io[1])+" out, side chain "+juce::String(io[2])); }
    { Rig r; juce::AudioProcessor::BusesLayout l; l.inputBuses.add(juce::AudioChannelSet::stereo()); l.inputBuses.add(juce::AudioChannelSet::disabled()); l.outputBuses.add(juce::AudioChannelSet::mono()); check(!r.p.checkBusesLayoutSupported(l),"stereo to mono is refused"); }
    { Rig r; for(int i=0;i<6;++i) r.p.prepareToPlay(i&1?96000:44100,i&1?64:2048); r.p.prepareToPlay(48000,512); auto b=singer(48000,1); r.run(b); check(finite(b),"set up again and again"); }
}
static void moves() {
    struct Move { const char* id; float a,b; }; const std::vector<Move> all={{"mix",100,100},{"threshold",-10,-45},{"threshold",-45,-10},{"ratio",1.5f,20},{"attack",.1f,300},{"release",30,5000},{"gain",-12,24},{"gain",24,-12},{"lowcut",20,500},{"smooth",0,100},{"smooth",100,0},{"tube",0,100},{"tube",100,0},{"mix",0,100},{"mix",100,0},{"speed",0,1},{"speed",1,2},{"speed",2,0},{"speed",2,1},{"autogain",0,1},{"bypass",0,1},{"bypass",1,0}};
    float calm=0; for(auto& m : all) { Rig r(48000,64); r.plain().with({{"threshold",-30},{"release",300},{"attack",10},{m.id,m.a}}); auto b=sine(48000,2,220,[](double){ return .2; }); r.run(b,[&](int at){ if(at>=48000&&at<48064) r.p.set(m.id,m.b); }); const float c=corner(b,0,24000,90000)/juce::jmax(.05f,peakOf(b,24000)); if(calm==0) calm=c; check(finite(b)&&c<calm+.0035f,juce::String(m.id)+" "+s1(m.a)+" to "+s1(m.b)+": sharpest corner "+juce::String(c,5)); }
    { Rig r; for(auto* id : {"ratio","gain","smooth","tube","mix"}) r.p.set(id,1000); r.p.set("threshold",-60); r.p.set("attack",.1f); r.p.set("release",30); auto b=singer(48000,6,1.f); r.run(b); check(finite(b)&&peakOf(b)<20,"everything at its end stays bounded, peak "+s1(db(peakOf(b)))+" dB"); }
}
static void state() {
    { Rig a; a.p.loadPreset(9); a.p.set("ratio",7.3f); a.p.set("speed",1); a.p.set("side",1); a.p.set("release",777); { auto v=singer(48000,8,.1f); a.run(v); } a.p.matchVoice(); juce::MemoryBlock m; a.p.getStateInformation(m); Rig b; b.p.setStateInformation(m.getData(),(int)m.getSize()); bool same=true; for(auto* q : a.p.getParameters()) { auto* r=dynamic_cast<juce::RangedAudioParameter*>(q); if(std::abs(b.p.parameters.getParameter(r->getParameterID())->getValue()-r->getValue())>1e-4f) { same=false; printf("  differs: %s\n",r->getParameterID().toRawUTF8()); } } check(same&&a.p.presetName()==b.p.presetName()&&b.p.presetChanged()&&a.p.voiceLevel()==b.p.voiceLevel(),"save and reopen, voice level included"); auto x=singer(48000,3),y=singer(48000,3); a.p.prepareToPlay(48000,512); b.p.prepareToPlay(48000,512); a.run(x); b.run(y); check(apart(x,y)==0,"and it sounds the same"); }
    { Rig a; auto x=singer(48000,3),y=singer(48000,3); a.run(x); a.p.reset(); a.run(y); check(apart(x,y)==0,"every bounce comes out the same"); }
    { Rig a; a.p.setStateInformation("rubbish",7); a.p.setStateInformation(nullptr,0); auto b=singer(48000,1); a.run(b); check(finite(b),"rubbish settings are ignored"); }
    {   // presets saved under the plugin's first name
        const auto top=juce::File::createTempFile("presets"),from=top.getChildFile("COMPRESSOR"),to=top.getChildFile("EJT 88"); check(!UserPresets::carryOver(from,to)&&!to.exists(),"no old presets, nothing made");
        from.getChildFile("More").createDirectory(); from.getChildFile("Mine.comp").replaceWithText("one"); from.getChildFile("Logic's own.aupreset").replaceWithText("two"); from.getChildFile("More/Deep.comp").replaceWithText("three");
        check(UserPresets::carryOver(from,to)&&to.getChildFile("Mine.comp").loadFileAsString()=="one"&&to.getChildFile("Logic's own.aupreset").loadFileAsString()=="two"&&to.getChildFile("More/Deep.comp").loadFileAsString()=="three","old presets are copied to the new name");
        check(from.getChildFile("Mine.comp").loadFileAsString()=="one"&&top.getNumberOfChildFiles(juce::File::findFilesAndDirectories)==2,"the old folder stays, nothing else is left over");
        to.getChildFile("Mine.comp").replaceWithText("changed"); to.getChildFile("More/Deep.comp").deleteFile(); check(!UserPresets::carryOver(from,to)&&to.getChildFile("Mine.comp").loadFileAsString()=="changed"&&!to.getChildFile("More/Deep.comp").exists(),"it happens once: later changes stay"); top.deleteRecursively();
    }
    { Rig a; { auto v=singer(48000,8,.1f); a.run(v); } a.p.matchVoice(); a.p.set("tube",77); const float at=a.p.get("threshold"); auto v=a.p.presetSettings(); check(!UserPresets::save("...",v),"a preset needs a name"); const juce::String n="Test preset 4711"; check(UserPresets::save(n,v),"saving a preset"); a.p.loadPreset(5); UserPresets u; u.refresh(); bool found=false; for(auto& i : u.items()) if(i.name==n) { a.p.loadPreset(i.name,i.values); found=true; } check(found&&std::abs(a.p.get("tube")-77)<.1f&&std::abs(a.p.get("threshold")-at)<.11f&&a.p.presetIndex()<0&&!a.p.presetChanged(),"and loading it"); UserPresets::folder().getChildFile(n+".comp").deleteFile(); }
}
static void presets() {
    for(int i=0;i<(int)factoryPresets().size();++i) { Rig r; { auto v=singer(48000,8); r.run(v); } r.p.matchVoice(); r.p.loadPreset(i); auto v=singer(48000,13); const double was=rms(v,0,48000,576000); r.p.reset(); r.p.takeReduction(); r.p.engine.takeReduction(); r.run(v); const float loud=db(rms(v,0,48000,576000))-db(was),most=r.p.takeReduction(); const auto& f=factoryPresets()[(size_t)i]; const bool own=r.p.get("autogain")<.5f; check(finite(v)&&!r.p.presetChanged()&&most>1&&(own||std::abs(loud)<2.f),juce::String(f.folder)+" / "+f.name+": deepest "+s1(most)+" dB, loudness "+s1(loud,2)+" dB, peak "+s1(db(peakOf(v)))); }
}
static void cost() {
    auto time=[](const char* what,double rate,int block,std::function<void(Rig&)> f,bool quiet=false) { double best=1e9; for(int k=0;k<3;++k) { Rig r(rate,block); f(r); auto b=singer(rate,10); if(quiet) { b.clear(); Buffer w(2,(int)(rate*8)); w.clear(); r.run(w); } const double t=cpu(); r.run(b); best=juce::jmin(best,(cpu()-t)*10); } printf("  %-44s %.2f%% of a core\n",what,best); };
    time("as it opens, 48 kHz, 128 samples",48000,128,[](Rig&){}); time("as it opens, 48 kHz, 1024 samples",48000,1024,[](Rig&){}); time("as it opens, 96 kHz, 128 samples",96000,128,[](Rig&){}); time("tube and smooth off",48000,128,[](Rig& r){ r.p.set("tube",0); r.p.set("smooth",0); }); time("silent track",48000,128,[](Rig&){},true);
}
int main(int c,char** v) {
    juce::ScopedJuceInitialiser_GUI gui; const std::pair<const char*,void(*)()> parts[]={{"basics",basics},{"times",times},{"tone",toneChecks},{"match",match},{"rates",rates},{"moves",moves},{"state",state},{"presets",presets},{"cost",cost}};
    for(auto& p : parts) { bool wanted=c<2; for(int i=1;i<c;++i) wanted=wanted||juce::String(v[i])==p.first; if(wanted) { printf("== %s\n",p.first); p.second(); } }
    printf("%d of %d fine\n",done-bad,done); return bad?1:0;
}
