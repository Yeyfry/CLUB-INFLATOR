#include "Skin.h"
#include "BinaryData.h"

namespace club
{
using juce::Colour;

const Theme& theme (int mode)
{
    static const Theme t[2] = {
        { Colour (0xfff9bcd8), Colour (0xffeda9c6), Colour (0xffd65c92), Colour (0xffff5fb4), Colour (0xffff3ca0), Colour (0xffffbedc),
          Colour (0xffc22573), Colour (0xffff4fae), Colour (0xffff9aa8), Colour (0xffff45b0), Colour (0xff4a1626),
          Colour (0xffff4fa6), Colour (0xffb03b6c), Colour (0xffff3b62), Colour (0xffff7fbe), Colour (0xff240a18) },
        { Colour (0xffd3d5d6), Colour (0xffc3d3d8), Colour (0xff7896a0), Colour (0xffb8d2dc), Colour (0xff78bed7), Colour (0xffbed7e1),
          Colour (0xff1d1f20), Colour (0xffff9a2e), Colour (0xffc95cff), Colour (0xffff5a3c), Colour (0xff4a1d14),
          Colour (0xff58d02f), Colour (0xff7d868b), Colour (0xffff4a44), Colour (0xffd5d7d8), Colour (0xff1b1d1f) }
    };
    return t[mode == 1 ? 1 : 0];
}

Skin::Skin()
{
    auto img = [] (const void* d, int n) { return juce::ImageFileFormat::loadFrom (d, (size_t) n); };
    original[bgA]     = img (BinaryData::bg_a_jpg,    BinaryData::bg_a_jpgSize);
    original[bgB]     = img (BinaryData::bg_b_jpg,    BinaryData::bg_b_jpgSize);
    original[bread]   = img (BinaryData::bread_png,   BinaryData::bread_pngSize);
    original[filling] = img (BinaryData::filling_png, BinaryData::filling_pngSize);
    original[fader]   = img (BinaryData::fader_png,   BinaryData::fader_pngSize);
    original[lever]   = img (BinaryData::lever_png,   BinaryData::lever_pngSize);
    medium = juce::Typeface::createSystemTypefaceFor (BinaryData::ClubPanelMedium_ttf,   BinaryData::ClubPanelMedium_ttfSize);
    semi   = juce::Typeface::createSystemTypefaceFor (BinaryData::ClubPanelSemiBold_ttf, BinaryData::ClubPanelSemiBold_ttfSize);
    prepare (1.0f);
}

void Skin::prepare (float physicalScale)
{
    physicalScale = juce::jlimit (0.25f, 4.0f, physicalScale);
    if (std::abs (physicalScale - scale) < 0.001f) return;
    scale = physicalScale;

    // ancho de cada pieza en el lienzo de diseño
    constexpr float width[numArt] = { (float) W, (float) W, 268.0f, 268.0f, 101.0f, 28.0f };

    for (size_t i = 0; i < numArt; ++i)
    {
        auto im = original[i];
        const int target = juce::jmax (8, juce::roundToInt (width[i] * scale));
        // Mitades sucesivas = promedio de área: sin aliasing al reducir mucho.
        while (im.getWidth() >= target * 2)
            im = im.rescaled (im.getWidth() / 2, im.getHeight() / 2, juce::Graphics::mediumResamplingQuality);
        if (im.getWidth() > target)
            im = im.rescaled (target, juce::roundToInt ((float) im.getHeight() * (float) target / (float) im.getWidth()),
                              juce::Graphics::highResamplingQuality);
        fitted[i] = im;
    }
}

juce::Font Skin::font (float px, bool b) const
{
    return juce::Font (juce::FontOptions (b ? semi : medium).withPointHeight (px));
}

void Skin::text (juce::Graphics& g, const juce::String& s, float x, float y, float px, Colour c,
                 juce::Justification just, bool b) const
{
    const auto f = font (px, b);
    juce::GlyphArrangement ga;
    ga.addLineOfText (f, s, 0.0f, 0.0f);
    const float w = juce::GlyphArrangement::getStringWidth (f, s);
    if (just.testFlags (juce::Justification::right))                    x -= w;
    else if (just.testFlags (juce::Justification::horizontallyCentred)) x -= w * 0.5f;
    g.setColour (c);
    ga.draw (g, juce::AffineTransform::translation (x, y + px * 0.355f));
}

void Skin::led (juce::Graphics& g, float x, float y, float r, Colour c, float on)
{
    auto disc = [&] (float cx, float cy, float rad) { g.fillEllipse (cx - rad, cy - rad, rad * 2, rad * 2); };
    auto radial = [&] (float cx, float cy, float rad, Colour a, Colour b)
    { return juce::ColourGradient (a, cx, cy, b, cx + rad, cy, true); };

    auto well = radial (x, y, r + 2.6f, juce::Colours::black.withAlpha (0.5f), juce::Colours::transparentBlack);
    well.addColour (0.75, juce::Colours::black.withAlpha (0.66f));
    g.setGradientFill (well);  disc (x, y, r + 2.6f);

    if (on > 0.0f) { g.setGradientFill (radial (x, y, r * 3.4f, c.withAlpha (0.66f * on), c.withAlpha (0.0f)));  disc (x, y, r * 3.4f); }

    g.setColour (Colour (0xff191512));                 disc (x, y, r);
    g.setColour (c.withAlpha (0.26f + 0.74f * on));    disc (x, y, r * 0.93f);
    auto lens = radial (x - r * 0.25f, y - r * 0.3f, r * 1.2f, juce::Colours::white.withAlpha (0.22f + 0.66f * on), juce::Colours::black.withAlpha (0.42f));
    lens.addColour (0.42, juce::Colours::white.withAlpha (0.04f + 0.18f * on));
    g.setGradientFill (lens);                          disc (x, y, r * 0.93f);
}
} // namespace club
