#include "Screen.h"
#include "BinaryData.h"

namespace { juce::Typeface::Ptr face(const char* data,int size) { return juce::Typeface::createSystemTypefaceFor(data,(size_t)size); } }

CrystalLook::CrystalLook(const Photo& p) : photo(p), label(face(BinaryData::ChakraPetch600_ttf,BinaryData::ChakraPetch600_ttfSize)), seven(face(BinaryData::DSEG7ClassicBold_ttf,BinaryData::DSEG7ClassicBold_ttfSize)), fourteen(face(BinaryData::DSEG14ClassicBold_ttf,BinaryData::DSEG14ClassicBold_ttfSize)) {}
juce::Path CrystalLook::words(const juce::Font& f,const juce::String& t,juce::Rectangle<float> r,juce::Justification j) { juce::GlyphArrangement a; a.addLineOfText(f,t,0,0); const auto w=a.getBoundingBox(0,-1,true).getWidth(); const float x=j.testFlags(juce::Justification::right)?r.getRight()-w:j.testFlags(juce::Justification::horizontallyCentred)?r.getCentreX()-w*.5f:r.getX(); juce::Path p; a.createPath(p); juce::Path h; { juce::GlyphArrangement q; q.addLineOfText(f,"H",0,0); q.createPath(h); } p.applyTransform(juce::AffineTransform::translation(x,r.getCentreY()+h.getBounds().getHeight()*.5f)); return p; }
void CrystalLook::dark(juce::Graphics& g,juce::Point<int> origin,const juce::Path& p,float alpha,float deep) const {
    if(p.isEmpty()) return;
    if(deep>0.f) { g.setColour(juce::Colour(0xff5a3206).withAlpha(.17f*alpha)); g.fillPath(p,juce::AffineTransform::translation(deep-(float)origin.x,deep*1.5f-(float)origin.y)); }
    photo.light(g,origin,p,alpha);
}
void CrystalLook::ghost(juce::Graphics& g,const juce::Path& p,float alpha) { g.setColour(juce::Colour(0xff3a1a50).withAlpha(alpha)); g.fillPath(p); }

//==============================================================================
juce::Path Digits::cell(const CrystalLook& look,juce::Rectangle<int> area,int which,juce::juce_wchar c) {
    // slanted a little, like the figures of old laboratory instruments
    const float h=(float)area.getHeight()-6.f,em=h; const juce::Font f(juce::FontOptions(look.seven).withPointHeight(em)); juce::Path p; if(c==' ') return p;
    juce::GlyphArrangement a; a.addLineOfText(f,juce::String::charToString(c),0,0); a.createPath(p);
    static constexpr float place[]={0.f,.58f,1.40f,2.52f}; const float x=(float)area.getX()+(c=='.'?place[which]+1.10f:place[which])*em*.80f+h*.10f; p.applyTransform(juce::AffineTransform::shear(-.10f,0.f).translated(x+(which==0?-.13f*em:0.f),(float)area.getBottom()-3.f)); return p;
}
void Digits::drawGhosts(const CrystalLook& l,juce::Graphics& g,juce::Rectangle<int> r) { juce::Path p; p.addPath(cell(l,r,0,'-')); for(int i=1;i<cells;++i) p.addPath(cell(l,r,i,'8')); p.addPath(cell(l,r,2,'.')); CrystalLook::ghost(g,p); }
void Digits::show(float v) { shown=v; const auto t=(v>.05f?juce::String("-"):juce::String(" "))+juce::String(juce::jlimit(0.f,99.9f,v),1).paddedLeft(' ',4); if(t!=text) { text=t; repaint(); } }
void Digits::paint(juce::Graphics& g) { const auto r=getBounds(); juce::Path p; p.addPath(cell(look,r,0,text[0])); p.addPath(cell(look,r,1,text[1])); p.addPath(cell(look,r,2,text[2])); p.addPath(cell(look,r,2,'.')); p.addPath(cell(look,r,3,text[4])); look.dark(g,origin(),p,1.f,2.3f); }

juce::Path InfoLine::line(const CrystalLook& look,juce::Rectangle<int> r,const juce::String& t) {
    const float step=(float)(r.getWidth()-6)/(float)letters; const juce::Font f(juce::FontOptions(look.fourteen).withPointHeight(step/.83f)); juce::Path p; int at=0;
    for(int i=0;i<t.length();++i) { const auto c=t[i]; if(c==' ') { ++at; continue; } const bool point=c=='.'||c==':'; if(at>=letters&&!point) break; juce::GlyphArrangement a; a.addLineOfText(f,juce::String::charToString(c),0,0); juce::Path q; a.createPath(q); q.applyTransform(juce::AffineTransform::shear(-.08f,0.f).translated((float)r.getX()+3.f+step*(float)at,(float)r.getBottom()-2.f)); p.addPath(q); if(c!='.') ++at; }
    return p;
}
void InfoLine::paint(juce::Graphics& g) { look.dark(g,origin(),line(look,getBounds(),text),1.f,1.1f); }

juce::Rectangle<float> ReductionBar::segment(juce::Rectangle<int> r,int i) { const float w=(float)r.getWidth()/(float)segments; return {(float)r.getX()+w*(float)i+.5f,(float)r.getY()+3.f,w-2.f,(float)r.getHeight()-7.f}; }
void ReductionBar::show(float db,float deepest) {
    auto count=[](float v) { return juce::jlimit(0,segments,juce::roundToInt(v/full*(float)segments)); };
    const int next=count(db),fade=next<on?on:next,hold=juce::jmax(next,count(deepest)); if(next==on&&fade==fading&&hold==held) return;
    if(next!=on||fade!=fading) { const int low=juce::jmin(next,on,juce::jmin(fade,fading)),high=juce::jmax(juce::jmax(next,on),juce::jmax(fade,fading)); if(high>low) refresh(segment(getBounds(),low).getUnion(segment(getBounds(),high-1))); }
    if(hold!=held) for(int h : {hold,held}) if(h>0) refresh(segment(getBounds(),h-1));
    on=next; fading=fade; held=hold;
}
void ReductionBar::paint(juce::Graphics& g) {
    const auto clip=(g.getClipBounds()+getPosition()).toFloat(); juce::Path whole,half; for(int i=0;i<juce::jmax(fading,held);++i) { const auto s=segment(getBounds(),i); if(!s.expanded(3.f).intersects(clip)) continue; if(i<on||i==held-1) whole.addRectangle(s); else if(i<fading) half.addRectangle(s); }
    look.dark(g,origin(),whole); look.dark(g,origin(),half,.42f);
}

juce::Rectangle<float> History::dot(juce::Rectangle<int> r,int c,int row) { return {(float)r.getX()+(float)c*pitch+.75f,(float)r.getY()+(float)(rows-1-row)*pitch+.75f,pitch-1.5f,pitch-1.5f}; }
void History::add(float inDb,float reduction) {
    const auto whole=(juce::uint8)rowsFor(inDb); auto rest=(juce::uint8)rowsFor(inDb-reduction); if(rest==whole&&whole>0&&reduction>1.2f) --rest;
    auto put=[&](int column,juce::uint8 a,juce::uint8 b) {   // a column that stays as it was, as on a silent track, costs nothing
        const auto k=(size_t)(column%columns); if(in[k]==a&&left[k]==b) return; in[k]=a; left[k]=b; refresh(dot(getBounds(),(int)k,0).getUnion(dot(getBounds(),(int)k,rows-1)));
    };
    put(at,whole,rest); for(int i=1;i<=3;++i) put(at+i,0,0); at=(at+1)%columns;
}
void History::paint(juce::Graphics& g) {
    const auto clip=(g.getClipBounds()+getPosition()).toFloat(); juce::Path whole,taken;
    for(int c=0;c<columns;++c) { if(in[(size_t)c]==0||!dot(getBounds(),c,0).getUnion(dot(getBounds(),c,rows-1)).expanded(3.f).intersects(clip)) continue; for(int r=0;r<in[(size_t)c];++r) { const auto d=dot(getBounds(),c,r); if(r<left[(size_t)c]) whole.addRectangle(d); else taken.addRectangle(d.reduced(1.9f)); } }
    look.dark(g,origin(),whole,1.f,0.f); look.dark(g,origin(),taken,.85f,0.f);
}

juce::Rectangle<float> LevelBars::segment(juce::Rectangle<int> r,int which,int i) { const float h=(float)(r.getHeight()-4)/(float)segments,w=(float)r.getWidth()*.5f; return {(float)r.getX()+w*(float)which+4.f,(float)r.getBottom()-2.f-h*(float)(i+1)+.8f,w-12.f,h-1.8f}; }
void LevelBars::show(float a,float b) {
    const float now[]={a,b}; for(int c=0;c<2;++c) { const auto k=(size_t)c; level[k]=juce::jmax(now[c],level[k]-4.f,-90.f); const int next=juce::jlimit(0,segments,(int)std::ceil((level[k]-bottom)*.5f)),fade=next<on[k]?on[k]:next; if(next==on[k]&&fade==fading[k]) continue; const int low=juce::jmin(next,on[k],juce::jmin(fade,fading[k])),high=juce::jmax(juce::jmax(next,on[k]),juce::jmax(fade,fading[k])); on[k]=next; fading[k]=fade; if(high>low) refresh(segment(getBounds(),c,low).getUnion(segment(getBounds(),c,high-1))); }
}
void LevelBars::paint(juce::Graphics& g) { const auto clip=(g.getClipBounds()+getPosition()).toFloat(); juce::Path a,b; for(int c=0;c<2;++c) for(int i=0;i<fading[(size_t)c];++i) { const auto s=segment(getBounds(),c,i); if(s.expanded(3.f).intersects(clip)) (i<on[(size_t)c]?a:b).addRectangle(s); } look.dark(g,origin(),a); look.dark(g,origin(),b,.42f); }

void ThresholdMark::paint(juce::Graphics& g) { const float room=(float)(getHeight()-10),y=(float)getBottom()-5.f-juce::jlimit(0.f,1.f,(float)step/(float)(History::rows*2))*room; juce::Path p; p.addTriangle((float)getX()+1.f,y-5.f,(float)getX()+1.f,y+5.f,(float)getRight()-2.f,y); look.dark(g,origin(),p); }

Signs::Signs(const CrystalLook& l,juce::Rectangle<int> r,juce::StringArray n) : ScreenPart(l,r), names(std::move(n)), on((size_t)names.size(),false) {
    const auto f=l.small(12.5f); std::vector<float> w; float all=0; for(auto& s : names) { w.push_back(CrystalLook::words(f,s,{},juce::Justification::left).getBounds().getWidth()+14.f); all+=w.back(); }
    const float gap=((float)r.getWidth()-all)/(float)juce::jmax(1,names.size()-1); float x=(float)r.getX(); for(float q : w) { places.push_back({x,(float)r.getY()+1.f,q,(float)r.getHeight()-4.f}); x+=q+gap; }
}
void Signs::show(int which,bool b) { if(on[(size_t)which]!=b) { on[(size_t)which]=b; refresh(places[(size_t)which]); } }
void Signs::paint(juce::Graphics& g) { juce::Path p; p.setUsingNonZeroWinding(false); for(size_t i=0;i<places.size();++i) if(on[i]) { p.addRoundedRectangle(places[i],3.f); p.addPath(CrystalLook::words(look.small(12.5f),names[(int)i],places[i],juce::Justification::centred)); } look.dark(g,origin(),p); }
void Signs::drawGhosts(juce::Graphics& g) const { juce::Path p; for(size_t i=0;i<places.size();++i) p.addPath(CrystalLook::words(look.small(12.5f),names[(int)i],places[i],juce::Justification::centred)); CrystalLook::ghost(g,p,.13f); }
