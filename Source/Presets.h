#pragma once
#include <JuceHeader.h>
#include <map>
#include <vector>

using PresetValues = std::map<juce::String, float>;   // control id and value

struct Preset { const char* folder; const char* name; const char* settings; };   // a control left out sits at its default
const std::vector<Preset>& factoryPresets();

// Presets the user saves: one small file each, so they can be copied to and from other people.
class UserPresets {
public:
    struct Item { juce::String name; PresetValues values; };
    static juce::File folder();
    static void carryOver();                                                   // presets saved under the plugin's first name, COMPRESSOR (0.1.0)
    static bool carryOver(const juce::File& from, const juce::File& to);       // copies the folder once, when there is none under the new name yet
    void refresh();
    const std::vector<Item>& items() const { return list; }
    static juce::String cleanName(const juce::String&);
    static bool save(const juce::String& name, const PresetValues&);
private:
    std::vector<Item> list;
};
