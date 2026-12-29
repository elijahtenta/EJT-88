#pragma once
#include <JuceHeader.h>

// Keeps a component as a finished picture whose pixels sit exactly on the screen's, so showing it again is a plain copy.
// Only the parts that asked to be repainted are drawn afresh, each on its own. That matters on a Mac, where all the areas
// that change in one frame are joined into a single large rectangle: everything between them is then only copied.
class PixelCache : public juce::CachedComponentImage {
public:
    explicit PixelCache(juce::Component& c) : owner(c) {}
    void paint(juce::Graphics& g) override {
        const float s=g.getInternalContext().getPhysicalPixelScaleFactor(); const auto a=(owner.getBounds().toFloat()*s).getSmallestIntegerContainer();
        if(picture.isNull()||a!=area||s!=scale) { area=a; scale=s; picture=juce::Image(juce::Image::ARGB,juce::jmax(1,a.getWidth()),juce::jmax(1,a.getHeight()),true); valid.clear(); }
        const auto all=owner.getLocalBounds(); const auto toPixels=juce::AffineTransform::translation(owner.getPosition().toFloat()).scaled(scale).translated(-(float)area.getX(),-(float)area.getY());
        if(!valid.containsRectangle(all)) {
            juce::RectangleList<int> stale(all); for(auto& r : valid) stale.subtract(r);
            for(auto& r : stale) {   // whole pixels, so that nothing is left behind along the edges
                const auto p=r.toFloat().transformedBy(toPixels).getSmallestIntegerContainer().getIntersection(picture.getBounds()); if(p.isEmpty()) continue;
                picture.clear(p); juce::Graphics to(picture); to.reduceClipRegion(p); to.addTransform(toPixels); owner.paintEntireComponent(to,true);
            }
            valid=all;
        }
        g.setColour(juce::Colours::black); g.drawImageTransformed(picture,toPixels.inverted());
    }
    bool invalidateAll() override { valid.clear(); return true; }
    bool invalidate(const juce::Rectangle<int>& r) override { valid.subtract(r); return true; }
    void releaseResources() override { picture={}; }
private:
    juce::Component& owner; juce::Image picture; juce::RectangleList<int> valid; juce::Rectangle<int> area; float scale=0.f;
};
