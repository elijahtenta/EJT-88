#pragma once
#include "Compressor.h"
#include "Presets.h"

class CompressorProcessor : public juce::AudioProcessor {
public:
    CompressorProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    void reset() override { resetWanted=true; }
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return PLUGIN_TITLE; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return PLUGIN_TITLE; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return parameters.getParameter("bypass"); }

    void set(const juce::String& id, float value);                 // in the control's own units
    float get(const juce::String& id) const { return parameters.getRawParameterValue(id)->load(); }
    void loadPreset(int index);                                    // a built-in one
    void loadPreset(const juce::String& name, const PresetValues&);// one of the user's own
    PresetValues presetSettings() const;                           // as they are now, with the threshold for a voice at the usual level
    int presetIndex() const { return currentPreset; }              // -1 for one of the user's own
    juce::String presetName() const { return currentName; }
    bool presetChanged() const;

    static constexpr float usualVoice=-14.f;                       // the loud words of a voice recorded at a common level, in dB
    float voiceLevel() const { return voice.load(); }
    bool matchVoice();                                             // fits the preset to the voice that was just playing. False if there was none
    float autoGain() const;                                        // dB that AUTO GAIN adds
    bool hasKey() const { return keyThere.load(); }

    float takePeak(int which) { return peaks[(size_t)which].exchange(0.f); }   // 0 in, 1 out
    float takeReduction() { return deepest.exchange(0.f); }

    juce::AudioProcessorValueTreeState parameters;
    Compressor engine;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    CompSettings read() const;
    void apply(const PresetValues&);
    struct Raw { std::atomic<float> *threshold,*ratio,*attack,*release,*gain,*lowcut,*smooth,*tube,*mix,*speed,*autogain,*side,*bypass; } raw {};
    std::atomic<bool> resetWanted { false }, keyThere { false };
    std::atomic<float> voice { usualVoice }, deepest { 0.f }; std::array<std::atomic<float>,2> peaks{};
    int currentPreset=0; juce::String currentName; PresetValues presetValues;   // for a voice at the usual level
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CompressorProcessor)
};
