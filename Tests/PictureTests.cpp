// The window's pictures must keep their colours on every system. On a Mac a picture made for the screen has four bytes to a pixel, in the
// order blue, green, red, while a plain one has three, in the order red, green, blue: a copy byte by byte would swap red and blue.
#include "Photo.h"
#include <cstdio>
static int checks=0,failed=0;
static const juce::Colour paints[]={juce::Colour(0xffff2010),juce::Colour(0xff10e060),juce::Colour(0xff2040ff),juce::Colour(0xff6dffc0),juce::Colour(0xffa48bff),juce::Colour(0xffff8fc4)};
static juce::Rectangle<float> block(int i,int w,int h) { return {(float)(i%3)*(float)w/3.f,(float)(i/3)*(float)h/2.f,(float)w/3.f,(float)h/2.f}; }
static juce::Image picture(juce::Image::PixelFormat f,int w,int h,bool plain) {
    juce::Image i=plain?juce::Image(f,w,h,true,juce::SoftwareImageType()):juce::Image(f,w,h,true,juce::NativeImageType()); juce::Graphics g(i); for(int k=0;k<6;++k) { g.setColour(paints[k]); g.fillRect(block(k,w,h)); } return i;
}
static void same(const juce::Image& i,const juce::String& what,int most=2) {
    ++checks; int worst=0; for(int k=0;k<6;++k) { const auto p=block(k,i.getWidth(),i.getHeight()).getCentre().toInt(); const auto c=i.getPixelAt(p.x,p.y); for(int d : {c.getRed()-paints[k].getRed(),c.getGreen()-paints[k].getGreen(),c.getBlue()-paints[k].getBlue(),c.getAlpha()-255}) worst=juce::jmax(worst,std::abs(d)); }
    if(worst>most) { ++failed; printf("FAILED: %s, a colour is off by %d of 255\n",what.toRawUTF8(),worst); }
}
int main() {
    juce::ScopedJuceInitialiser_GUI gui; const auto RGB=juce::Image::RGB,ARGB=juce::Image::ARGB; auto name=[&](auto f){ return juce::String(f==juce::Image::ARGB?"ARGB":"RGB"); };
    // made smaller, larger and at odd sizes, between every two kinds of picture
    for(auto from : {ARGB,RGB}) for(bool plain : {true,false}) for(auto to : {RGB,ARGB}) for(auto [w,h] : {std::pair{240,160},{120,80},{480,320},{317,211},{97,61}}) {
        juce::Image small(to,w,h,true,juce::SoftwareImageType()); Photo::shrink(picture(from,240,160,plain),small); same(small,"shrink "+name(from)+(plain?" plain":" for the screen")+" to "+name(to)+" "+juce::String(w)+" x "+juce::String(h)); }
    // the whole way: a JPEG, fitted to the screen and drawn
    { juce::MemoryOutputStream jpeg; juce::JPEGImageFormat f; f.setQuality(1.f); f.writeImageToStream(picture(RGB,480,320,true),jpeg); juce::Component window;
      for(float scale : {2.f,1.f,1.5f,1.37f,3.f}) { Photo photo; photo.use({{(const char*)jpeg.getData(),(int)jpeg.getDataSize()}},240); juce::Image seen; photo.onNew=[&](const juce::Image& i,float){ seen=i; }; photo.fit(scale,window); same(seen,"window picture at "+juce::String(scale),8);
          juce::Image out(ARGB,240,160,true); { juce::Graphics g(out); photo.drawStill(g); } same(out,"window drawn at "+juce::String(scale),8); } }
    // loose parts
    for(auto f : {ARGB,RGB}) for(bool plain : {true,false}) { juce::Image shape(f,240,160,true,juce::SoftwareImageType()); shape.clear(shape.getBounds(),juce::Colours::white); if(!plain) shape=juce::NativeImageType().convert(shape); same(cutOut(picture(f,240,160,plain),shape),"cutOut "+name(f)+(plain?" plain":" for the screen")); }
    printf("%d checks, %d failed\n",checks,failed); return failed?1:0;
}
