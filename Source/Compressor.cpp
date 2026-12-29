#include "Compressor.h"

namespace {
constexpr int stepLength=32;                  // controls are looked at this often
constexpr float dbToLog2=.166096405f;         // dB / 6.02
constexpr double bias=.25, tanhBias=.24491866240370913, slopeAtBias=1.0-tanhBias*tanhBias;
inline float toDb(float x) { return 20.f*std::log10(x+1.0e-9f); }
// The tube: a soft, slightly lopsided curve. <area> is its integral, which keeps the overtones it makes from folding back.
inline double lnCosh(double x) { x=std::abs(x); return x+std::log1p(std::exp(-2.0*x))-.6931471805599453; }
inline double area(double u,double d) { return (lnCosh(u*d+bias)/d-tanhBias*u)/(d*slopeAtBias); }
inline double bend(double u,double d) { return (std::tanh(u*d+bias)-tanhBias)/(d*slopeAtBias); }
}

void Compressor::prepare(double rate) {
    sr=rate; splitG=(float)std::tan(juce::MathConstants<double>::pi*juce::jmin(5200.0,rate*.45)/rate); splitG/=1.f+splitG;
    // both poles together reach 63 percent in the time on the knob
    quickAttack=part(1.0/2.146); peakPart=part(12); heldPart=part(900); workPart=part(3000); voiceUp=part(60); voiceDown=part(1500); highPart=part(9); tameUp=part(1.2); tameDown=part(35); dcPart=part(16); followPart=part(12);
    glide=(float)(1.0-std::exp(-stepLength/(.012*rate))); listenEvery=juce::jmax(1,(int)(rate*.01)); still=(int)(rate*.004); reset();
}
void Compressor::reset() {
    sides={}; cut={}; peak=first=second=slow=held=work=reduction=most=high=tame=0; voice=.12f; until=0; fresh=true; listen=0; loudest=0; fade=0; since=0; for(auto& b : heard) b.store(0.f,std::memory_order_relaxed);
}
void Compressor::control(const CompSettings& s) {
    if(s.speed!=now.speed&&!fresh) { first=juce::jmax(first,slow); if(s.speed==Speed::twoStage) slow=0; }
    slope=1.f-1.f/juce::jmax(1.f,s.ratio); attackPart=part(s.attack/2.146); settlePart=attackPart; chargePart=part(s.attack); releaseMs=s.release;
    { const auto w=(float)std::tan(juce::MathConstants<double>::pi*juce::jlimit(5.0,sr*.4,(double)s.lowCut)/sr); cutG=w; cutH=1.f/(1.f+w*(w+1.41421356f)); }
    gainTo=std::exp2(s.gain*dbToLog2); mixTo=s.mix; offTo=s.bypass?1.f:0.f; smoothTo=s.smooth;
    const double t=s.tube;
    if(fresh) { gain=gainTo; mix=mixTo; off=offTo; smooth=smoothTo; tubeAmount=t; drive=.2+1.3*t; fresh=false; for(auto& c : sides) c.area=area(c.in,drive); }
    else if(std::abs(t-tubeAmount)>1.0e-5) { tubeAmount+=(t-tubeAmount)*glide; if(std::abs(t-tubeAmount)<=1.0e-4) tubeAmount=t; drive=.2+1.3*tubeAmount; for(auto& c : sides) c.area=area(c.in,drive); }
    now=s;
}
void Compressor::process(float* left,float* right,const float* key,const float* keyRight,int n,const CompSettings& s) {
    float* const out[2]={left,right}; const int channels=right!=nullptr?2:1; const float* const listenTo[2]={key!=nullptr?key:left,key!=nullptr?(keyRight!=nullptr?keyRight:key):right}; const int ears=key!=nullptr?(keyRight!=nullptr?2:1):channels;
    // Rest: nothing comes in and nothing is left inside
    { bool quiet=true; for(int c=0;c<channels&&quiet;++c) quiet=juce::FloatVectorOperations::findMaximum(out[c],n)==0.f&&juce::FloatVectorOperations::findMinimum(out[c],n)==0.f; if(quiet&&key!=nullptr) for(int c=0;c<ears&&quiet;++c) { const auto r=juce::FloatVectorOperations::findMinAndMax(listenTo[c],n); quiet=r.getStart()==0.f&&r.getEnd()==0.f; }
      if(quiet&&reduction<.002f&&std::abs(sides[0].dc)+std::abs(sides[1].dc)<1.0e-7f&&peak<1.0e-6f) { sides={}; cut={}; first=second=slow=reduction=high=tame=peak=0; held=work=0; for(auto& c : sides) c.area=area(0.0,drive); fresh=true; return; } }
    const float gainStep=1.f/(float)(.012*sr);
    for(int at=0;at<n;) {
        if(until==0) { control(s); until=stepLength; }
        const int m=juce::jmin(n-at,until); until-=m;
        const float glidePart=followPart; const bool tubeOn=tubeAmount>1.0e-4, twoStage=now.speed==Speed::twoStage, quick=now.speed==Speed::quick; const float tubeMix=(float)juce::jmin(1.0,tubeAmount*4.0);
        const float inPart=quick||twoStage?quickAttack:attackPart, outMs=quick||twoStage?50.f:releaseMs, k=1.41421356f;
        // letting go gets slower towards the end, and after long hard work, as in an optical cell. The first numbers make the whole of it take the time on the knob
        auto letGo=[&](float value,float ms) { const float left01=held>.05f?juce::jlimit(0.f,1.f,value/held):1.f; return 1000.f/(juce::jmax(9.f,(ms-24.f)*.56f)*(1.f+1.1f*(1.f-left01))*(1.f+.035f*juce::jmin(work,20.f))*(float)sr); };
        const float releasePart=juce::jmin(1.f,letGo(first,outMs)),slowPart=juce::jmin(1.f,letGo(slow,releaseMs));
        for(int i=at;i<at+m;++i) {
            // what it hears
            float d=0.f;
            for(int c=0;c<ears;++c) { const float x=listenTo[c][i]; auto& z=cut[(size_t)c]; const float hp=(x-(cutG+k)*z[0]-z[1])*cutH,bp=cutG*hp+z[0],lp=cutG*bp+z[1]; z[0]=cutG*hp+bp; z[1]=cutG*bp+lp; d=juce::jmax(d,std::abs(hp)); }
            if(!(d<1.0e6f)) { d=0.f; cut={}; }
            since=d>peak*.5f?0:since+1; peak=d>peak?d:peak+(d-peak)*peakPart; loudest=juce::jmax(loudest,peak);
            // how much to hold back
            const float level=toDb(peak),want=curve(level-now.threshold,slope);
            first+=(want-first)*(want>first?inPart:releasePart);
            float target=first;
            if(twoStage) { if(first<slow) slow+=(first-slow)*slowPart; else if(since<still) slow+=(first-slow)*chargePart;   // the slow part fills only while the peak lasts
                 target=juce::jmax(first,slow); }
            second+=(target-second)*(target>second?(quick||twoStage?quickAttack:settlePart):quickAttack);
            reduction=second; most=juce::jmax(most,second); held=second>held?second:held+(second-held)*heldPart; work+=(second-work)*workPart;
            const float g=std::exp2(-second*dbToLog2);
            gain+=(gainTo-gain)*glidePart; mix+=(mixTo-mix)*glidePart; smooth+=(smoothTo-smooth)*glidePart; off+=juce::jlimit(-gainStep,gainStep,offTo-off);
            // the harsh part of the top, held back when it stands out
            float hi[2]{}, less=0.f; const bool smoothOn=smooth>1.0e-4f; float highest=0.f;
            for(int c=0;c<channels;++c) { auto& z=sides[(size_t)c]; const float x=out[c][i],v=(x-z.split)*splitG,lp=v+z.split; z.split=lp+v; hi[c]=x-lp; highest=juce::jmax(highest,std::abs(hi[c])); if(!(std::abs(z.split)<1.0e6f)) { z={}; hi[c]=0; } }
            high=highest>high?highest:high+(highest-high)*highPart; voice+=(peak-voice)*(peak>voice?voiceUp:voiceDown);
            if(smoothOn) { const float wanted=high>voice*.126f?juce::jmin(11.f,(toDb(high)-toDb(juce::jmax(voice,.004f))+18.f)*.75f)*(.45f+.55f*juce::jmin(1.f,second/6.f)):0.f; tame+=(juce::jmax(0.f,wanted)*smooth-tame)*(wanted*smooth>tame?tameUp:tameDown); less=1.f-std::exp2(-tame*dbToLog2); } else tame=0;
            const float wet=mix*(1.f-off),dry=1.f-wet;
            for(int c=0;c<channels;++c) {
                const float x=out[c][i]; float y=(x-less*hi[c])*g*gain; auto& z=sides[(size_t)c];
                if(tubeOn) { const double u=y,F=area(u,drive),du=u-z.in; const double mid=.5*(u+z.in); const auto more=(float)((std::abs(du)>1.0e-4?(F-z.area)/du:bend(mid,drive))-mid); z.in=u; z.area=F; if(!(std::abs(more)<1.0e4f)) { z={}; } else { z.dc+=(more-z.dc)*dcPart; y+=(more-z.dc)*tubeMix; } }
                else { z.in=y; z.dc=0; }
                out[c][i]=dry*x+wet*y;
            }
            if(++listen>=listenEvery) {   // remember how loud it was
                listen=0; const float db=toDb(loudest); loudest=0; if(db>lowest) { auto& b=heard[(size_t)juce::jlimit(0,bins-1,(int)(db-lowest))]; b.store(b.load(std::memory_order_relaxed)+1.f,std::memory_order_relaxed); if(++fade>=10) { fade=0; for(auto& q : heard) q.store(q.load(std::memory_order_relaxed)*.99f,std::memory_order_relaxed); } }
            }
        }
        if(!tubeOn) for(auto& c : sides) c.area=area(c.in,drive);
        at+=m;
    }
}
bool Compressor::heardLevel(float& db) const {
    std::array<float,bins> h; int top=-1; float all=0; for(int i=0;i<bins;++i) { h[(size_t)i]=heard[(size_t)i].load(std::memory_order_relaxed); if(h[(size_t)i]>1.5f) top=i; }
    if(top<18) return false;   // nothing louder than -60 dB
    const int from=juce::jmax(0,top-28); for(int i=from;i<bins;++i) all+=h[(size_t)i];   // gaps and breaths don't count
    if(all<100.f) return false;   // a second of voice
    float above=0; for(int i=bins;--i>=from;) { if(above+h[(size_t)i]>=all*.07f) { const float share=(all*.07f-above)/h[(size_t)i]; db=lowest+(float)i+1.f-share; return true; } above+=h[(size_t)i]; }
    return false;
}
