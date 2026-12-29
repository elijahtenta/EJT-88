#include "Presets.h"
#include <cmath>

// Named by what they do. The first one opens with the plugin. Thresholds are for loud words at -14 dB; MATCH moves them to where the voice really is.
const std::vector<Preset>& factoryPresets() {
    static const std::vector<Preset> all={
        {"Vocal","Smooth lead",        "threshold=-21.5 ratio=4 attack=8 release=240 speed=Twostage lowcut=90 smooth=32 tube=24"},
        {"Vocal","Barely there",       "threshold=-18 ratio=2 attack=18 release=300 speed=Manual lowcut=90 smooth=15 tube=12"},
        {"Vocal","Up front",           "threshold=-24.5 ratio=5 attack=5 release=160 speed=Twostage lowcut=100 smooth=42 tube=32"},
        {"Vocal","Long notes",         "threshold=-22 ratio=3 attack=25 release=600 speed=Manual lowcut=80 smooth=25 tube=22"},
        {"Vocal","Catch the peaks",    "threshold=-17.5 ratio=8 attack=1 release=90 speed=Quick lowcut=90 smooth=25 tube=10"},
        {"Vocal","Whisper close",      "threshold=-28 ratio=3.5 attack=6 release=280 speed=Twostage lowcut=120 smooth=55 tube=28"},
        {"R&B","Silk lead",            "threshold=-22.5 ratio=3.5 attack=12 release=320 speed=Twostage lowcut=90 smooth=45 tube=30"},
        {"R&B","Falsetto glass",       "threshold=-24 ratio=3 attack=15 release=380 speed=Twostage lowcut=140 smooth=55 tube=18"},
        {"R&B","Stacked harmonies",    "threshold=-25 ratio=5 attack=4 release=220 speed=Twostage lowcut=150 smooth=50 tube=22"},
        {"Rap","In your face",         "threshold=-24 ratio=6 attack=3 release=110 speed=Twostage lowcut=110 smooth=38 tube=42"},
        {"Rap","Fast flow",            "threshold=-21.5 ratio=5 attack=2 release=70 speed=Quick lowcut=110 smooth=35 tube=30"},
        {"Rap","Melodic and wet",      "threshold=-23.5 ratio=4.5 attack=6 release=200 speed=Twostage lowcut=100 smooth=48 tube=28"},
        {"Rap","Ad-libs pinned",       "threshold=-28 ratio=10 attack=1 release=100 speed=Quick lowcut=160 smooth=45 tube=50"},
        {"Pop","Radio lead",           "threshold=-24 ratio=5 attack=4 release=140 speed=Twostage lowcut=110 smooth=46 tube=26"},
        {"Pop","Bright and held",      "threshold=-23 ratio=4 attack=10 release=180 speed=Twostage lowcut=120 smooth=60 tube=15"},
        {"Afro and Latin","Log drum pocket","threshold=-22 ratio=4 attack=9 release=130 speed=Twostage lowcut=130 smooth=35 tube=26"},
        {"Afro and Latin","Bongo flava lead","threshold=-23 ratio=4.5 attack=7 release=190 speed=Twostage lowcut=110 smooth=42 tube=30"},
        {"Afro and Latin","Crowd chorus","threshold=-26 ratio=6 attack=5 release=240 speed=Twostage lowcut=140 smooth=45 tube=32"},
        {"Parallel","Crushed under",   "threshold=-34 ratio=10 attack=1 release=120 speed=Quick lowcut=90 smooth=50 tube=60 mix=35"},
        {"Parallel","Thick whisper",   "threshold=-36 ratio=6 attack=2 release=200 speed=Twostage lowcut=120 smooth=65 tube=45 mix=40"},
        {"Instruments","Bass that stays","threshold=-23 ratio=4 attack=20 release=260 speed=Manual lowcut=30 smooth=0 tube=40"},
        {"Instruments","Acoustic guitar","threshold=-20 ratio=3 attack=15 release=180 speed=Twostage lowcut=100 smooth=20 tube=15"},
        {"Instruments","Keys and pads","threshold=-20 ratio=2.5 attack=30 release=450 speed=Manual lowcut=80 smooth=10 tube=20"},
        {"Instruments","Snare snap",   "threshold=-22 ratio=5 attack=22 release=90 speed=Manual lowcut=60 smooth=0 tube=30"},
        {"Bus","Mix glue",             "threshold=-18 ratio=2 attack=30 release=250 speed=Twostage lowcut=120 smooth=0 tube=14"},
        {"Bus","Vocal group",          "threshold=-20 ratio=2.5 attack=15 release=300 speed=Twostage lowcut=110 smooth=30 tube=18"},
        {"Bus","Duck under the voice", "threshold=-26 ratio=3 attack=8 release=280 speed=Manual lowcut=120 smooth=0 tube=0 autogain=0"},
    };
    return all;
}

namespace {
juce::File folderNamed(const juce::String& title) {
    const auto home=juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    return home.getChildFile("Audio/Presets/Feedem Music Inc/"+title);
   #else
    return home.getChildFile("Feedem Music Inc/"+title+" Presets");
   #endif
}
}
juce::File UserPresets::folder() { return folderNamed(PLUGIN_TITLE); }
void UserPresets::carryOver() { carryOver(folderNamed("COMPRESSOR"),folder()); }
bool UserPresets::carryOver(const juce::File& from,const juce::File& to) {
    if(to.exists()||!from.isDirectory()) return false;
    // Copied beside it first, so a copy that stops halfway never passes for the whole folder. The old folder stays as it is.
    const auto part=to.getSiblingFile("."+to.getFileName()+" "+juce::Uuid().toString());
    if(from.copyDirectoryTo(part)&&!to.exists()&&part.moveFileTo(to)) return true;
    part.deleteRecursively(); return false;
}
juce::String UserPresets::cleanName(const juce::String& name) { return juce::File::createLegalFileName(name.trim()).trimCharactersAtStart(".").substring(0,40).trim(); }
bool UserPresets::save(const juce::String& name,const PresetValues& values) {
    const auto clean=cleanName(name); if(clean.isEmpty()||folder().createDirectory().failed()) return false;
    juce::XmlElement xml("COMP_PRESET"); for(auto& [id,value] : values) { auto* p=xml.createNewChildElement("PARAM"); p->setAttribute("id",id); p->setAttribute("value",(double)value); }
    return xml.writeTo(folder().getChildFile(clean+".comp"));
}
void UserPresets::refresh() {
    list.clear(); auto files=folder().findChildFiles(juce::File::findFiles,false,"*.comp"); files.sort();
    for(auto& file : files) {
        if(list.size()>=500||file.getSize()>65536) continue;
        const auto xml=juce::parseXML(file); if(xml==nullptr||!xml->hasTagName("COMP_PRESET")) continue;
        Item item { file.getFileNameWithoutExtension(), {} };
        for(auto* p : xml->getChildWithTagNameIterator("PARAM")) if(const double v=p->getDoubleAttribute("value"); std::isfinite(v)) item.values[p->getStringAttribute("id")]=(float)v;
        if(!item.values.empty()) list.push_back(std::move(item));
    }
}
