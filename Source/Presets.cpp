#include "Presets.h"

namespace club
{
const std::vector<FactoryPreset>& factoryPresets()
{
    //                      level mode  in    out  ceil  curve  mix  split  byp  os
    static const std::vector<FactoryPreset> list {
        { "DEFAULT",        { 50,  0,  0.0f,  0.0f,  0.0f,   0, 100, false, false, 0 } },
        { "CLUB MASTER",    { 62,  0,  1.5f, -1.0f, -0.3f,   8, 100, false, false, 2 } },
        { "LOUD & PROUD",   { 100, 0,  3.0f, -0.5f, -0.3f,  20, 100, false, false, 2 } },
        { "DRUM BUS PUNCH", { 75,  0,  2.0f, -1.0f,  0.0f,  25,  80, false, false, 1 } },
        { "DEMBOW BODY",    { 80,  1,  2.5f, -1.5f, -0.3f,  15, 100, true,  false, 1 } },
        { "VOCAL PRESENCE", { 55,  0,  0.0f, -1.0f,  0.0f, -15,  85, false, false, 1 } },
        { "808 THICKENER",  { 90,  1,  3.0f, -2.0f,  0.0f,  35, 100, false, false, 2 } },
        { "WARM GLUE",      { 45,  1,  0.0f,  0.0f,  0.0f, -10,  90, false, false, 1 } },
        { "PARALLEL CRUSH", { 100, 0,  9.0f, -3.0f,  0.0f,  40,  35, false, false, 2 } },
        { "GENTLE LIFT",    { 30,  0,  0.0f,  0.0f, -0.3f, -30, 100, false, false, 1 } },
    };
    return list;
}

juce::File UserPresets::folder()
{
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    base = base.getChildFile ("Application Support");
   #endif
    return base.getChildFile ("CLUB-INFLATOR").getChildFile ("Presets");
}

juce::Array<juce::File> UserPresets::list()
{
    auto files = folder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + extension);
    files.sort();
    return files;
}
} // namespace club
