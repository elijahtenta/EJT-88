#pragma once
#include "PluginProcessor.h"
#include "Glass.h"
#include "Photo.h"
#include "Screen.h"
#include "PixelCache.h"

class VioletLook : public juce::LookAndFeel_V4 {   // colours, letters and glass
public:
    VioletLook();
    juce::Font text(float size) const { return juce::Font(juce::FontOptions(label).withPointHeight(size)); }
    juce::Font sign(float size) const { return juce::Font(juce::FontOptions(title).withPointHeight(size)); }
    static juce::Colour ink(float a=1.f) { return juce::Colour(0xfffff4d2).withAlpha(a); }
    static juce::Colour deep(float a=1.f) { return juce::Colour(0xff1d0a36).withAlpha(a); }
    static juce::Colour yellow(float a=1.f) { return juce::Colour(0xffffd43e).withAlpha(a); }
    void pane(juce::Graphics&, juce::Rectangle<float>, float corner, juce::Point<float> origin) const;
    juce::Image frost; float frostScale=1.f; Photo photo;
    juce::Font getPopupMenuFont() override { return text(15.f); }
    void drawPopupMenuBackground(juce::Graphics&, int, int) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;
private:
    juce::Typeface::Ptr label, title;
};

class MetalKnob : public juce::Slider {   // the picture holds the knob; the lit slot in its top, the ring of light and the value are drawn
public:
    MetalKnob(const VioletLook&, const juce::String& name, const juce::String& id, bool big);
    void paint(juce::Graphics&) override;
    juce::String getTextFromValue(double v) override { return worded(id,v); }
    double getValueFromText(const juce::String&) override;
    static juce::String worded(const juce::String& id, double value);
    void rest(bool r) { if(r!=resting) { resting=r; repaint(); } }   // a knob that does nothing just now
private:
    const VioletLook& look; juce::String id; bool big, resting=false;
};

class CompressorEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    static constexpr int baseWidth=1180, baseHeight=720;
    explicit CompressorEditor(CompressorProcessor&);
    ~CompressorEditor() override;
    void paint(juce::Graphics& g) override { g.fillAll(VioletLook::deep()); }
    void resized() override;
    void tick() { timerCallback(); }                // for the tests
private:
    using Attach=juce::AudioProcessorValueTreeState;
    struct Panel : juce::Component {   // everything that stands still, drawn once and kept as a picture
        explicit Panel(CompressorEditor& e) : editor(e) { setOpaque(true); setBufferedToImage(true); }
        void paint(juce::Graphics&) override;
        CompressorEditor& editor;
    };
    struct Readout : juce::Component {
        explicit Readout(std::function<void(juce::Graphics&,Readout&)> d) : draw(std::move(d)) { setInterceptsMouseClicks(false,false); }
        void paint(juce::Graphics& g) override { draw(g,*this); }
        void show(const juce::String& t) { if(t!=words) { words=t; repaint(); } }
        std::function<void(juce::Graphics&,Readout&)> draw; juce::String words;
    };
    void timerCallback() override;
    void controls();
    void say(const juce::String& t,int ms) { message=t; messageUntil=juce::Time::getMillisecondCounter()+(juce::uint32)ms; }
    void choosePreset();
    void stepPreset(int by);
    void askName(bool);
    CompressorProcessor& processor;
    VioletLook look; CrystalLook crystal { look.photo };
    // <window> holds the still picture and, over it, the parts of the screen that move while the song plays.
    juce::Component window;
    Panel panel { *this };
    Digits digits; InfoLine info; History history; ReductionBar bar; LevelBars levels; ThresholdMark mark; Signs signs;
    Readout hint, about;
    std::vector<std::unique_ptr<MetalKnob>> knobs; std::vector<std::unique_ptr<Attach::SliderAttachment>> knobLinks;
    juce::TextButton preset, before { "<" }, after { ">" }, bypass { "BYPASS" }, side { "SIDE CHAIN" }, match { "MATCH MY VOICE" }, automatic { "AUTO GAIN" }, saveName { "SAVE" };
    std::array<juce::TextButton,3> speeds; juce::TextEditor name; juce::TooltipWindow tips { nullptr, 700 };
    std::vector<std::unique_ptr<Attach::ButtonAttachment>> buttonLinks;
    struct Unseen : juce::Button { Unseen() : juce::Button("About") { setMouseCursor(juce::MouseCursor::PointingHandCursor); } void paintButton(juce::Graphics&,bool,bool) override {} } logo;
    UserPresets own; int ticks=0; std::vector<float> lastValues; juce::String lastName, message; juce::uint32 messageUntil=0; float shownReduction=0, deepest=0; int heldFor=0; float historyIn=0, historyReduction=0; std::array<float,2> peaks{};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CompressorEditor)
};
