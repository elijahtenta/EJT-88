#include "Glass.h"

juce::Image makeFrost(const juce::Image& source,int shrink,int radius) {
    const int w=juce::jmax(1,source.getWidth()/shrink),h=juce::jmax(1,source.getHeight()/shrink);
    std::vector<float> a((size_t)(w*h*3)),b(a.size());
    { const juce::Image::BitmapData in(source,juce::Image::BitmapData::readOnly);
      for(int y=0;y<h;++y) for(int x=0;x<w;++x) { float s[3]{}; int n=0; for(int j=0;j<shrink;j+=2) for(int i=0;i<shrink;i+=2) { const auto c=in.getPixelColour(juce::jmin(in.width-1,x*shrink+i),juce::jmin(in.height-1,y*shrink+j)); s[0]+=c.getRed(); s[1]+=c.getGreen(); s[2]+=c.getBlue(); ++n; } for(int k=0;k<3;++k) a[(size_t)((y*w+x)*3+k)]=s[k]/(float)n; } }
    auto pass=[radius](const std::vector<float>& from,std::vector<float>& to,int lines,int length,int lineStep,int step) {   // running average along each line
        for(int l=0;l<lines;++l) for(int k=0;k<3;++k) {
            auto at=[&](int i)->float { return from[(size_t)((l*lineStep+juce::jlimit(0,length-1,i)*step)*3+k)]; };
            float sum=0.f; for(int i=-radius;i<=radius;++i) sum+=at(i);
            for(int i=0;i<length;++i) { to[(size_t)((l*lineStep+i*step)*3+k)]=sum/(float)(2*radius+1); sum+=at(i+radius+1)-at(i-radius); }
        }
    };
    for(int i=0;i<3;++i) { pass(a,b,h,w,w,1); pass(b,a,w,h,1,w); }   // three rounds look like a true gaussian
    juce::Image out(juce::Image::RGB,w,h,false); juce::Image::BitmapData d(out,juce::Image::BitmapData::writeOnly);
    for(int y=0;y<h;++y) for(int x=0;x<w;++x) {
        const float* p=&a[(size_t)((y*w+x)*3)]; const float grey=(p[0]+p[1]+p[2])/3.f; auto v=[&](int k){ return (juce::uint8)juce::jlimit(0.f,255.f,(grey+(p[k]-grey)*1.25f)*1.06f); };
        d.setPixelColour(x,y,juce::Colour(v(0),v(1),v(2)));
    }
    return out;
}

void drawGlass(juce::Graphics& g,juce::Rectangle<float> r,float corner,const juce::Image& frost,float frostScale,juce::Point<float> origin,const GlassPaint& paint,bool shadow) {
    juce::Path shape; shape.addRoundedRectangle(r,corner);
    if(shadow) {   // only outside, so the glass itself stays clear
        juce::Graphics::ScopedSaveState keep(g); juce::Path outside; outside.addRectangle(r.expanded(60.f)); outside.addPath(shape); outside.setUsingNonZeroWinding(false); g.reduceClipRegion(outside);
        juce::DropShadow(juce::Colours::black.withAlpha(.34f),22,{0,9}).drawForPath(g,shape);
    }
    {
        juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(shape); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.setOpacity(1.f); if(frost.isValid()) g.drawImageTransformed(frost,juce::AffineTransform::scale(1.f/frostScale).translated(-origin.x,-origin.y)); else { g.setColour(paint.tint); g.fillRect(r); }
        g.setColour(paint.tint.withAlpha(paint.tintAmount)); g.fillRect(r);
        juce::ColourGradient sheen(paint.light.withAlpha(paint.lightTop),r.getX(),r.getY(),paint.light.withAlpha(paint.lightBottom),r.getX()+juce::jmin(r.getWidth(),r.getHeight()*2.4f),r.getBottom(),false); g.setGradientFill(sheen); g.fillRect(r);
    }
    juce::ColourGradient edge(paint.light.withAlpha(.78f),r.getX(),r.getY(),paint.light.withAlpha(.14f),r.getX()+juce::jmin(r.getWidth(),r.getHeight()*3.f),r.getBottom(),false); edge.addColour(.35,paint.light.withAlpha(.30f));
    g.setGradientFill(edge); g.drawRoundedRectangle(r.reduced(.6f),corner-.5f,1.2f);
}
