#pragma once
#include <JuceHeader.h>

// A small, strongly blurred and slightly brighter copy of a picture, for what shows through frosted glass.
juce::Image makeFrost(const juce::Image&, int shrink, int radius);
// Frosted glass with a lit edge. <frostScale> is frost pixels to a window unit, <origin> where the graphics' 0,0 stands in the window.
struct GlassPaint { juce::Colour tint, light; float tintAmount, lightTop, lightBottom; };
void drawGlass(juce::Graphics&, juce::Rectangle<float>, float corner, const juce::Image& frost, float frostScale, juce::Point<float> origin, const GlassPaint&, bool shadow);
