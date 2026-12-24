#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/InflatorEngine.h"

namespace club
{
struct FactoryPreset { const char* name; Settings s; };
const std::vector<FactoryPreset>& factoryPresets();

/** Presets de usuario: un XML por archivo en la carpeta de datos de la aplicación. */
namespace UserPresets
{
    inline constexpr const char* extension = ".clubpreset";
    juce::File        folder();
    juce::Array<juce::File> list();
}
} // namespace club
