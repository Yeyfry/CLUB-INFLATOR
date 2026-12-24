#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Presets.h"
#include "dsp/InflatorEngine.h"

namespace club::id
{
inline constexpr const char *level = "inflammation", *mode = "mode", *input = "input", *output = "output",
                            *ceiling = "ceiling", *curve = "curve", *mix = "mix", *split = "bandsplit",
                            *bypass = "bypass", *os = "oversampling";
}

class ClubInflatorProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    ClubInflatorProcessor();
    ~ClubInflatorProcessor() override;

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override                                       { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter (club::id::bypass); }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                             { return true; }
    const juce::String getName() const override                 { return "CLUB-INFLATOR"; }
    bool acceptsMidi() const override                           { return false; }
    bool producesMidi() const override                          { return false; }
    double getTailLengthSeconds() const override                { return 0.0; }
    int getNumPrograms() override                               { return 1; }
    int getCurrentProgram() override                            { return 0; }
    void setCurrentProgram (int) override                       {}
    const juce::String getProgramName (int) override            { return "Default"; }
    void changeProgramName (int, const juce::String&) override  {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==============================================================================
    club::Settings readSettings() const noexcept;
    float value (const char* paramId) const noexcept            { return apvts.getRawParameterValue (paramId)->load(); }
    /** Cambia un parámetro desde la GUI avisando al host (graba automatización). */
    void setFromGui (const char* paramId, float plainValue);

    // Deshacer / rehacer: guarda fotos completas de los parámetros antes de cada gesto.
    void rememberForUndo();
    void undo();
    void redo();
    bool canUndo() const noexcept                               { return ! undoStack.empty(); }
    bool canRedo() const noexcept                               { return ! redoStack.empty(); }

    // Presets
    void applyFactoryPreset (int index);
    bool loadUserPreset (const juce::File&);
    bool saveUserPreset (const juce::File&);
    void resetToDefault();
    juce::String presetName { "DEFAULT" };

    juce::AudioProcessorValueTreeState apvts;
    club::InflatorEngine engine;

    // preferencias de la ventana (se guardan con la sesión)
    float uiScale = 0.7f;
    bool  curveInFront = false, animateSandwich = true;

private:
    struct Snapshot { std::vector<float> values; juce::String name; };
    Snapshot takeSnapshot() const;
    void restore (const Snapshot&);
    void applySettings (const club::Settings&);
    void run (juce::AudioBuffer<float>&, bool forceBypass) noexcept;
    void timerCallback() override;

    std::vector<Snapshot> undoStack, redoStack;
    std::array<std::atomic<float>*, 10> raw {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClubInflatorProcessor)
};
