#include "ScreenView.h"

namespace club
{
using namespace juce;
namespace { constexpr float X0 = 227, X1 = 638, Y0 = 426, Y1 = 726, topGain = 1.258925f; }   // +2 dB arriba

ScreenView::ScreenView (Shared& s) : RackItem (s)
{
    place (199, 388, 454, 361);
    setInterceptsMouseClicks (false, false);
    setTitle ("Club Inflator Engine");
    squash = ui.proc.value (id::level);
    blend  = (float) ui.mode();
}

void ScreenView::tick (float dt)
{
    if (ui.proc.animateSandwich)
    {
        const float target = ui.proc.value (id::level), h = dt * 0.25f;
        for (int i = 0; i < 4; ++i)
        {
            velocity += ((target - squash) * 190.0f - velocity * 19.0f) * h;
            squash   += velocity * h;
        }
        squash = jlimit (-6.0f, 106.0f, squash);
        if (std::abs (target - squash) < 0.02f && std::abs (velocity) < 0.05f) { squash = target; velocity = 0.0f; }
    }
    else { squash = 50.0f; velocity = 0.0f; }

    const float e = jmin (pending, 1.0f);
    pending  = 0.0f;
    fast     = jmax (e, fast * std::exp (-dt * 7.0f));
    slow    += (e * 0.45f - slow) * jmin (1.0f, dt * 5.0f);
    if (fast < 0.0005f) fast = 0.0f;
    if (slow < 0.0005f) slow = 0.0f;
    blend    = approach (blend, (float) ui.mode(), dt, 12.0f);
    bypassed = approach (bypassed, ui.proc.value (id::bypass), dt, 18.0f);

    const float key[12] { squash, blend, bypassed, fast, slow, ui.proc.value (id::level), ui.proc.value (id::curve), ui.proc.value (id::mix),
                          ui.proc.value (id::ceiling), (float) ui.mode(), ui.proc.curveInFront ? 1.0f : 0.0f, 1.0f };
    if (! std::equal (std::begin (key), std::end (key), std::begin (lastKey)))
    {
        std::copy (std::begin (key), std::end (key), std::begin (lastKey));
        repaint();
    }
}

void ScreenView::paint (Graphics& g)
{
    toCanvas (g);
    const auto& t = ui.th();
    const auto& sk = ui.skin;
    const bool isB = ui.mode() == 1;
    const float w = X1 - X0, h = Y1 - Y0;
    auto yOf = [h] (float a) { return Y1 - a / topGain * h; };
    auto vline = [&] (float x) { g.fillRect (x - 0.5f, Y0, 1.0f, h); };

    sk.text (g, "CLUB INFLATOR ENGINE", 432.0f, 405.0f, 18.3f, t.screenText, Justification::centred, true);

    // rejilla
    g.setColour (t.grid.withAlpha (isB ? 0.20f : 0.17f));
    if (isB) for (int i = 1; i < 12; ++i) vline (X0 + w * (float) i / 12.0f);
    else     for (int q = 0; q < 4; ++q) for (int k = 2; k < 10; ++k) vline (X0 + w * ((float) q + std::log10 ((float) k)) * 0.25f);

    g.setColour (t.grid.withAlpha (0.42f));
    for (int q = 1; q < 4; ++q) vline (X0 + w * (float) q * 0.25f);
    const std::pair<float, const char*> rows[] { { 2.0f, "+2" }, { 0.0f, "0" }, { -3.0f, "-3" }, { -6.0f, "-6" }, { -12.0f, "-12" } };
    for (auto [db, name] : rows)
    {
        const float y = yOf (Decibels::decibelsToGain (db));
        g.setColour (t.grid.withAlpha (0.42f));  g.fillRect (X0, y - 0.5f, w, 1.0f);
        sk.text (g, name, X0 - 6.0f, y, 12.0f, t.screenText, Justification::right);
    }
    g.setColour (t.grid.withAlpha (0.62f));  g.drawRect (X0 - 0.5f, Y0 - 0.5f, w + 1.0f, h + 1.0f, 1.0f);
    const String cols[] { String::fromUTF8 ("-\xe2\x88\x9e"), "25%", "50%", "75%", "0 dB" };
    for (int i = 0; i < 5; ++i) sk.text (g, cols[i], X0 + w * 0.25f * (float) i, 738.0f, 12.5f, t.screenText);

    // curva real: la misma función que usa el motor de audio
    const float lv = ui.proc.value (id::level) * 0.01f * (1.0f - bypassed), mx = ui.proc.value (id::mix) * 0.01f, cu = ui.proc.value (id::curve);
    const float ceil = Decibels::decibelsToGain (ui.proc.value (id::ceiling));
    const float ce = ceil + (2.0f - ceil) * bypassed;
    auto f = [&] (float x, float c) { return yOf (displayTransfer (x, c, lv, mx, blend, ce)); };
    auto trace = [&] (float c, int n)
    {
        Path p;
        p.startNewSubPath (X0, Y1);
        for (int i = 1; i <= n; ++i) { const float x = (float) i / (float) n; p.lineTo (X0 + x * w, f (x, c)); }
        return p;
    };
    const Rectangle<int> plot ((int) X0, (int) Y0, (int) w, (int) h);

    auto drawCurve = [&]
    {
        const auto p = trace (cu, 100);
        auto pen = [] (float wd) { return PathStrokeType (wd, PathStrokeType::curved, PathStrokeType::rounded); };
        g.setColour (t.glow.withAlpha (0.16f));                g.strokePath (p, pen (11.0f));
        g.setColour (t.glow.withAlpha (0.28f));                g.strokePath (p, pen (6.0f));
        g.setColour (t.curve);                                 g.strokePath (p, pen (2.6f));
        g.setColour (Colours::white.withAlpha (0.45f));        g.strokePath (p, pen (0.9f));
    };

    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (plot);
        const float dash[] { 3.0f, 4.0f };
        g.setColour (t.ghost.withAlpha (0.30f));
        g.drawDashedLine ({ X0, Y1, X1, yOf (1.0f) }, dash, 2, 1.0f);
        g.setColour (t.ghost.withAlpha (0.17f));
        for (int i = 0; i <= 8; ++i) g.strokePath (trace (-50.0f + 12.5f * (float) i, 36), PathStrokeType (0.9f));
        if (! ui.proc.curveInFront) drawCurve();
    }
    drawSandwich (g);
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (plot);
        if (ui.proc.curveInFront) drawCurve();
        for (float e : { slow, fast })
        {
            if (e < 0.01f) continue;
            const float px = X0 + e * w, py = f (e, cu);
            auto dot = [&] (float r, Colour c) { g.setColour (c); g.fillEllipse (px - r, py - r, 2 * r, 2 * r); };
            dot (9.0f, t.glow.withAlpha (0.35f));  dot (5.6f, t.curve);  dot (3.0f, Colours::white);
        }
    }
}

/*  La tapa gira sobre su esquina derecha: arriba con 0 %, pose original al 50 %,
    y aplastada contra el relleno (que se achata y se ensancha) al 100 %.            */
void ScreenView::drawSandwich (Graphics& g) const
{
    const float v = squash * 0.01f, up = jmax (0.0f, 1.0f - v * 2.0f), down = jmax (0.0f, v * 2.0f - 1.0f);
    const float angle = degreesToRadians (13.0f * up - 8.5f * down);
    const float k = 0.94f / 3.0f, pump = 1.0f - 0.018f * fast * (1.0f - bypassed);

    const auto body = AffineTransform::translation (-427.5f, -697.0f)
                          .scaled (k * (1.0f - 0.015f * up + 0.07f * down), k * (1.0f + 0.03f * up - 0.20f * down) * pump)
                          .translated (432.5f, 694.0f);

    const auto c = Point<float> (427.0f, 440.0f).transformedBy (body);
    const float a = 0.20f + 0.16f * v, r = 163.0f;
    ColourGradient halo (Colour (0xffff821e).withAlpha (a), c.x, c.y, Colour (0x00ff640a), c.x + r, c.y, true);
    halo.addColour (0.23, Colour (0xffff821e).withAlpha (a));
    halo.addColour (0.65, Colour (0xffff6e14).withAlpha (a * 0.42f));
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (199, 388, 454, 361);
        g.setGradientFill (halo);
        g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    }

    auto draw = [&] (Skin::Art art, const AffineTransform& tr)
    {
        const auto& im = ui.skin.get (art);
        g.setOpacity (1.0f);
        g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.drawImageTransformed (im, AffineTransform::scale (855.0f / (float) im.getWidth(), 720.0f / (float) im.getHeight()).followedBy (tr));
    };
    draw (Skin::bread,   AffineTransform::rotation (angle, 757.0f, 255.0f).followedBy (body));
    draw (Skin::filling, body);
}
} // namespace club
