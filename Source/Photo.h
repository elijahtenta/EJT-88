#pragma once
#include <JuceHeader.h>

struct Channels {   // where red, green and blue stand in a picture's pixels: not the same in every kind of picture, nor on every system
    int r,g,b;
    explicit Channels(const juce::Image::BitmapData& d) : Channels(d.pixelFormat==juce::Image::ARGB) { jassert(d.pixelFormat!=juce::Image::SingleChannel); }
private:
    explicit Channels(bool four) : r(four?(int)juce::PixelARGB::indexR:(int)juce::PixelRGB::indexR), g(four?(int)juce::PixelARGB::indexG:(int)juce::PixelRGB::indexG), b(four?(int)juce::PixelARGB::indexB:(int)juce::PixelRGB::indexB) {}
};

// The window is a photograph-like picture, made twice: with everything off, and with everything lit. A control that is on
// copies its own part of the lit picture over the other. Both are kept at the size of the screen's pixels, so that is a plain copy.
// Everything is seen a little from below: what stands higher shows a little further up (<lean> of its height).
class Photo {
public:
    static constexpr float lean=.1944f;
    struct Source { const char* data; int size; juce::Rectangle<int> area {}; };   // a JPEG at two pixels to a point; <area> is what it shows, in points, or all of the window
    static juce::Image read(Source s) { return juce::ImageFileFormat::loadFrom(s.data,(size_t)s.size).convertedToFormat(juce::Image::RGB); }
    // off, lit, and for some windows a third with one more state
    void use(std::vector<Source> pictures,int windowWidth) { sources=std::move(pictures); width=windowWidth; shown.clear(); scale=0.f; }
    std::function<void(const juce::Image& still,float pixelsPerPoint)> onNew;
    // Makes the pictures for this screen. While the window is being resized the old ones are stretched, and made anew when it rests.
    void fit(float pixelsPerPoint,juce::Component& window) {
        if(!shown.empty()&&std::abs(pixelsPerPoint-scale)<.001f) return;
        const auto now=juce::Time::getMillisecondCounter();
        if(!shown.empty()) {
            if(std::abs(pixelsPerPoint-wanted)>.001f) { wanted=pixelsPerPoint; since=now; }
            if(now-since<200) { juce::Timer::callAfterDelay(230,[w=juce::Component::SafePointer<juce::Component>(&window)]{ if(w!=nullptr) w->repaint(); }); return; }
        }
        scale=wanted=pixelsPerPoint; shown.clear(); juce::Image first;
        for(size_t i=0;i<sources.size();++i) {
            auto p=read(sources[i]); if(i==0) first=p;
            if(const auto a=sources[i].area;!a.isEmpty()) { auto full=first.createCopy(); juce::Graphics(full).drawImageAt(p,a.getX()*2,a.getY()*2); p=full; }
            const int w=juce::roundToInt((float)width*scale),h=juce::roundToInt((float)width*scale*(float)p.getHeight()/(float)p.getWidth());
            if(p.getWidth()!=w||p.getHeight()!=h) { juce::Image small(juce::Image::RGB,w,h,false,juce::SoftwareImageType()); shrink(p,small); p=small; }
            if(i==0&&onNew) onNew(p,scale);
            shown.push_back(juce::NativeImageType().convert(p));
        }
    }
    bool loaded() const { return !sources.empty(); }
    void drawStill(juce::Graphics& g) const { if(!shown.empty()) g.drawImageTransformed(shown[0],juce::AffineTransform::scale(1.f/scale)); }
    // Copies the lit picture inside <shape>, which is in window points. <origin> is where the graphics' 0,0 stands in the window.
    void light(juce::Graphics& g,juce::Point<int> origin,const juce::Path& shape,float alpha=1.f) const { copy(1,g,origin,shape,alpha); }
    void third(juce::Graphics& g,juce::Point<int> origin,const juce::Path& shape) const { copy(2,g,origin,shape,1.f); }
    // a lit key: its raised body, with a little of its glow around it
    void key(juce::Graphics& g,juce::Point<int> origin,juce::Rectangle<float> r,float corner,float top=14.f,float alpha=1.f) const {
        const auto body=r.withTop(r.getY()-top*lean-.4f).withBottom(r.getBottom()-1.2f);
        for(auto [out,a] : {std::pair{2.6f,.35f},{1.3f,.55f},{.3f,1.f}}) { juce::Path p; p.addRoundedRectangle(body.expanded(out),corner+out); light(g,origin,p,a*alpha); }
    }
    // the mean of all the pixels that fall together, so that a small window stays as clean as a large one
    static void shrink(const juce::Image& from,juce::Image& to) {
        const int sw=from.getWidth(),sh=from.getHeight(),w=to.getWidth(),h=to.getHeight();
        const juce::Image::BitmapData in(from,juce::Image::BitmapData::readOnly); juce::Image::BitmapData out(to,juce::Image::BitmapData::writeOnly); const Channels i3(in),o3(out);
        struct Part { int first; std::vector<float> share; };
        auto parts=[](int n,int size) { std::vector<Part> all((size_t)n); const double step=(double)size/n,reach=juce::jmax(1.0,step);
            for(int i=0;i<n;++i) { const double mid=(i+.5)*step-.5; const int a=juce::jmax(0,(int)std::floor(mid-reach)+1),b=juce::jmin(size-1,(int)std::ceil(mid+reach)-1); auto& p=all[(size_t)i]; p.first=a; float sum=0.f; for(int k=a;k<=b;++k) { const auto v=(float)juce::jmax(0.0,1.0-std::abs(k-mid)/reach); p.share.push_back(v); sum+=v; } for(auto& v : p.share) v/=sum; }
            return all; };
        const auto across=parts(w,sw),down=parts(h,sh); std::vector<float> rows((size_t)(w*3*sh));
        for(int y=0;y<sh;++y) { const auto* line=in.getLinePointer(y); auto* o=rows.data()+(size_t)(y*w*3); for(int x=0;x<w;++x) { const auto& p=across[(size_t)x]; float s[3]{}; const auto* q=line+p.first*in.pixelStride; for(const float v : p.share) { s[0]+=v*q[i3.r]; s[1]+=v*q[i3.g]; s[2]+=v*q[i3.b]; q+=in.pixelStride; } *o++=s[0]; *o++=s[1]; *o++=s[2]; } }
        std::vector<float> sum((size_t)(w*3));
        for(int y=0;y<h;++y) { std::fill(sum.begin(),sum.end(),0.f); const auto& p=down[(size_t)y]; for(size_t k=0;k<p.share.size();++k) { const auto* r=rows.data()+(size_t)((p.first+(int)k)*w*3); const float v=p.share[k]; for(int i=0;i<w*3;++i) sum[(size_t)i]+=v*r[i]; }
            auto* o=out.getLinePointer(y); for(int x=0;x<w;++x,o+=out.pixelStride) { const float* t=sum.data()+x*3; if(out.pixelFormat==juce::Image::ARGB) o[juce::PixelARGB::indexA]=255; o[o3.r]=(juce::uint8)(t[0]+.5f); o[o3.g]=(juce::uint8)(t[1]+.5f); o[o3.b]=(juce::uint8)(t[2]+.5f); } }
    }
private:
    void copy(size_t which,juce::Graphics& g,juce::Point<int> origin,const juce::Path& shape,float alpha) const {
        if(which>=shown.size()) return;
        juce::Graphics::ScopedSaveState keep(g); g.addTransform(juce::AffineTransform::translation(-(float)origin.x,-(float)origin.y));
        const auto clip=g.getClipBounds().toFloat(); if(!shape.getBounds().intersects(clip)) return;
        g.reduceClipRegion(shape); g.setOpacity(alpha); g.drawImageTransformed(shown[which],juce::AffineTransform::scale(1.f/scale));
    }
    std::vector<Source> sources; std::vector<juce::Image> shown; int width=0; float scale=0.f,wanted=0.f; juce::uint32 since=0;
};

// A loose part with its own shadow, kept as two JPEGs: the colours, and the shape. That is a small part of the size of one with a see-through part.
inline juce::Image cutOut(juce::Image colour,juce::Image shape) {
    colour=colour.convertedToFormat(juce::Image::RGB); shape=shape.convertedToFormat(juce::Image::RGB); juce::Image out(juce::Image::ARGB,colour.getWidth(),colour.getHeight(),true);
    const juce::Image::BitmapData c(colour,juce::Image::BitmapData::readOnly),a(shape,juce::Image::BitmapData::readOnly); const Channels c3(c),a3(a); juce::Image::BitmapData to(out,juce::Image::BitmapData::writeOnly);
    for(int y=0;y<out.getHeight();++y) for(int x=0;x<out.getWidth();++x) {
        const auto* p=c.getPixelPointer(x,y); const juce::uint8 alpha=a.getPixelPointer(x,y)[a3.g],v=alpha<3?(juce::uint8)0:alpha;
        *reinterpret_cast<juce::PixelARGB*>(to.getPixelPointer(x,y))=juce::PixelARGB(v,juce::jmin(v,p[c3.r]),juce::jmin(v,p[c3.g]),juce::jmin(v,p[c3.b]));
    }
    return out;
}
