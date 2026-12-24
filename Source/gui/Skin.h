#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

/*  Todo el diseño se expresa en un lienzo de 864 x 1152 y se escala al tamaño de la ventana.
    Las dos pieles (A rosa, B grafito) comparten exactamente la misma geometría.            */
namespace club
{
struct Theme
{
    juce::Colour text, screenText, grid, curve, glow, ghost, pointer, fader0, fader1, hot, hotDim,
                 ring, segment, osLed, triangle, presetBox;
};

const Theme& theme (int mode);

class Skin
{
public:
    static constexpr int W = 864, H = 1152;
    enum Art { bgA, bgB, bread, filling, fader, lever, numArt };

    Skin();
    /** Prepara copias reducidas con buena calidad para la escala física actual. */
    void prepare (float physicalScale);
    const juce::Image& get (Art a) const noexcept { return fitted[(size_t) a]; }

    juce::Font font (float px, bool semiBold = false) const;
    void text (juce::Graphics&, const juce::String&, float x, float y, float px, juce::Colour,
               juce::Justification = juce::Justification::centred, bool semiBold = false) const;
    static void led (juce::Graphics&, float x, float y, float r, juce::Colour, float amount);

private:
    std::array<juce::Image, numArt> original, fitted;
    juce::Typeface::Ptr medium, semi;
    float scale = 0.0f;
};

inline float approach (float v, float to, float dt, float rate) noexcept
{
    return std::abs (to - v) < 0.002f ? to : v + (to - v) * juce::jmin (1.0f, dt * rate);
}
} // namespace club
