#pragma once
#include <JuceHeader.h>

enum class Speed { quick, manual, twoStage };
struct CompSettings {
    float threshold=-24.f, ratio=4.f, attack=10.f, release=200.f, gain=0.f;   // dB, :1, ms, ms, dB
    float lowCut=80.f, smooth=.25f, tube=.2f, mix=1.f;                         // Hz, then 0 to 1
    Speed speed=Speed::twoStage; bool bypass=false;
};

// A levelling compressor that lets go the way an optical one does. One gain for both sides, so the middle stays in the middle. No latency.
class Compressor {
public:
    void prepare(double rate);
    void reset();
    // <right>, <key> and <keyRight> may be null. The key is what it listens to instead of the voice.
    void process(float* left,float* right,const float* key,const float* keyRight,int n,const CompSettings&);
    float takeReduction() { const float r=most; most=reduction; return r; }     // the deepest since the last call, in dB
    // How loud the loud words are, as the detector hears them, from the last ten seconds or so. False when there was too little to hear.
    bool heardLevel(float& db) const;
    // Reduction in dB once it has settled, for a level so far over the threshold
    static float curve(float over,float slope) { constexpr float knee=10.f; if(over<=-knee*.5f) return 0.f; if(over>=knee*.5f) return slope*over; const float x=over+knee*.5f; return slope*x*x/(2.f*knee); }
private:
    struct Side { float split=0,dc=0; double in=0,area=0; };   // what each channel remembers
    void control(const CompSettings&);
    float part(double ms) const { return ms<=0?1.f:(float)(1.0-std::exp(-1000.0/(ms*sr))); }
    double sr=48000; int until=0; bool fresh=true;
    std::array<Side,2> sides; std::array<std::array<float,2>,2> cut {};
    CompSettings now;
    float slope=.75f, cutG=0,cutH=0, splitG=0;
    float peak=0, first=0, second=0, slow=0, held=0, work=0, reduction=0, most=0, voice=0, high=0, tame=0;
    float gain=1,gainTo=1, mix=1,mixTo=1, off=0,offTo=0, smooth=0,smoothTo=0; double drive=1,tubeAmount=0; float glide=0;
    float attackPart=0,settlePart=0,releaseMs=200,quickAttack=0,chargePart=0,peakPart=0,heldPart=0,workPart=0,voiceUp=0,voiceDown=0,highPart=0,tameUp=0,tameDown=0,dcPart=0,followPart=0;
    static constexpr int bins=90; static constexpr float lowest=-78.f;
    std::array<std::atomic<float>,bins> heard {}; int listen=0,listenEvery=480,fade=0,since=0,still=192; float loudest=0;
};
