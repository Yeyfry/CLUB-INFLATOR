#pragma once
#include "PluginProcessor.h"
#include "gui/ScreenView.h"

class ClubInflatorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ClubInflatorEditor (ClubInflatorProcessor&);
    ~ClubInflatorEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
    void resized() override;
    /** Avanza la animación (lo llama el refresco de pantalla; las pruebas lo usan directamente). */
    void advance (float seconds);

private:
    /** Chasis y rótulos fijos; al cambiar A/B funde una piel con la otra. */
    struct Backdrop final : club::RackItem
    {
        explicit Backdrop (club::Shared&);
        void paint (juce::Graphics&) override;
        void tick (float) override;
        float blend = 0.0f;
    };
    struct MenuLook final : juce::LookAndFeel_V4
    {
        MenuLook();
        void drawCornerResizer (juce::Graphics&, int, int, bool, bool) override {}   // la esquina redimensiona, sin dibujo encima del rack
    };

    ClubInflatorProcessor& proc;
    club::Skin skin;
    club::Shared shared { proc, skin };
    MenuLook look;
    juce::Component panel;

    Backdrop backdrop { shared };
    club::Toolbar toolbar { shared };
    club::Knob input, output, ceiling, curve, mix;
    club::ClipLed clipLed { shared };
    club::PowerLed power { shared };
    club::Meter meterIn { shared, 122.0f, "Input meter" }, meterOut { shared, 741.0f, "Output meter" };
    club::ScreenView screen { shared };
    club::Fader fader { shared };
    club::BandSplitSwitch split { shared };
    club::BypassButton bypass { shared };
    club::OversamplingControl oversampling { shared };
    juce::TooltipWindow tips { this, 700 };

    double lastTime = 0.0;
    juce::VBlankAttachment vblank;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClubInflatorEditor)
};
