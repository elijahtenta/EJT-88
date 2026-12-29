#pragma once
#include "Photo.h"

// The liquid crystal screen. Its picture exists twice, with every crystal clear and with every crystal dark, so a segment that is on
// just uncovers its shape in the dark one. Real screens show a faint shadow of each segment on the mirror behind it, and so does this.
class CrystalLook {
public:
    CrystalLook(const Photo&);
    juce::Font small(float size) const { return juce::Font(juce::FontOptions(label).withPointHeight(size)); }
    static juce::Path words(const juce::Font&,const juce::String&,juce::Rectangle<float>,juce::Justification);
    void dark(juce::Graphics&,juce::Point<int> origin,const juce::Path& inWindow,float alpha=1.f,float shadow=1.6f) const;
    static void ghost(juce::Graphics&,const juce::Path&,float alpha=.055f);          // a segment that is off
    const Photo& photo; juce::Typeface::Ptr label,seven,fourteen;
};

// A part of the screen that changes on its own. Places are in window points.
class ScreenPart : public juce::Component {
public:
    ScreenPart(const CrystalLook& l,juce::Rectangle<int> r) : look(l) { setBounds(r); setInterceptsMouseClicks(false,false); }
protected:
    juce::Point<int> origin() const { return getPosition(); }
    void refresh(juce::Rectangle<float> inWindow) { repaint((inWindow.expanded(3.f)-getPosition().toFloat()).getSmallestIntegerContainer()); }
    const CrystalLook& look;
};

class Digits : public ScreenPart {   // large seven-segment figures: how much is held back, or the level
public:
    static constexpr int cells=4;    // two whole figures, one after the point, and a sign before them
    using ScreenPart::ScreenPart;
    void show(float value);
    float value() const { return shown; }
    void paint(juce::Graphics&) override;
    static void drawGhosts(const CrystalLook&,juce::Graphics&,juce::Rectangle<int>);
private:
    static juce::Path cell(const CrystalLook&,juce::Rectangle<int>,int which,juce::juce_wchar);
    juce::String text="  0.0"; float shown=0;
};

class InfoLine : public ScreenPart {   // fifteen letters
public:
    static constexpr int letters=15;
    using ScreenPart::ScreenPart;
    void show(const juce::String& t) { if(t!=text) { text=t; repaint(); } }
    void paint(juce::Graphics&) override;
    static juce::Path line(const CrystalLook&,juce::Rectangle<int>,const juce::String&);
private:
    juce::String text;
};

class ReductionBar : public ScreenPart {   // 0 to 20 dB
public:
    static constexpr int segments=56; static constexpr float full=20.f;
    using ScreenPart::ScreenPart;
    void show(float db,float deepest);
    void paint(juce::Graphics&) override;
    static juce::Rectangle<float> segment(juce::Rectangle<int>,int);
private:
    int on=0,fading=0,held=0;        // crystals take a moment to clear; <held> is the one that stays a while
};

class History : public ScreenPart {   // the last seconds: what came in, and what is left of it
public:
    static constexpr int columns=70,rows=16; static constexpr float pitch=8.f,top=0.f,bottom=-48.f;
    using ScreenPart::ScreenPart;
    void add(float inDb,float reduction);
    void paint(juce::Graphics&) override;
    static juce::Rectangle<float> dot(juce::Rectangle<int>,int column,int row);
    static int rowsFor(float db) { return juce::jlimit(0,rows,juce::roundToInt((db-bottom)/(top-bottom)*(float)rows)); }
private:
    std::array<juce::uint8,columns> in{},left{}; int at=0;
};

class LevelBars : public ScreenPart {   // in and out
public:
    static constexpr int segments=22; static constexpr float bottom=-42.f;
    using ScreenPart::ScreenPart;
    void show(float inDb,float outDb);
    void paint(juce::Graphics&) override;
    static juce::Rectangle<float> segment(juce::Rectangle<int>,int which,int);
private:
    std::array<int,2> on{},fading{}; std::array<float,2> level{{-90.f,-90.f}};
};

class ThresholdMark : public ScreenPart {   // the small arrow beside the picture
public:
    using ScreenPart::ScreenPart;
    void show(float db) { const int y=juce::roundToInt((db-History::bottom)/(History::top-History::bottom)*(float)History::rows*2.f); if(y!=step) { step=y; repaint(); } }
    void paint(juce::Graphics&) override;
private:
    int step=-99;
};

class Signs : public ScreenPart {   // words that light up one by one
public:
    Signs(const CrystalLook&,juce::Rectangle<int>,juce::StringArray);
    void show(int which,bool);
    void paint(juce::Graphics&) override;
    void drawGhosts(juce::Graphics&) const;
private:
    juce::StringArray names; std::vector<juce::Rectangle<float>> places; std::vector<bool> on;
};
