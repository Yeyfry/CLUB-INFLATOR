#include "Controls.h"

namespace club
{
using namespace juce;

//============================================================================== ValueControl
ValueControl::ValueControl (Shared& s, const char* paramId) : RackItem (s), param (*s.proc.apvts.getParameter (paramId))
{
    setTitle (param.getName (64));
    setWantsKeyboardFocus (false);
}
ValueControl::~ValueControl() = default;

String ValueControl::valueText() const
{
    const auto unit = param.getLabel();
    return param.getCurrentValueAsText() + (unit.isNotEmpty() ? " " + unit : String());
}

void ValueControl::setNorm (float v, bool gesture)
{
    v = param.convertTo0to1 (param.convertFrom0to1 (jlimit (0.0f, 1.0f, v)));   // respeta el paso del rango
    if (gesture) param.beginChangeGesture();
    param.setValueNotifyingHost (v);
    if (gesture) param.endChangeGesture();
    nudge();
}

void ValueControl::mouseDown (const MouseEvent& e)
{
    editor.reset();
    if (e.mods.isPopupMenu())
    {
        if (auto* ed = findParentComponentOfClass<AudioProcessorEditor>())
            if (auto* host = ed->getHostContext())
                if (auto m = host->getContextMenuForParameter (&param)) { m->showNativeMenu (ed->getLocalPoint (nullptr, e.getScreenPosition())); return; }
        showTextEditor();
        return;
    }
    ui.proc.rememberForUndo();
    param.beginChangeGesture();
    dragging = true;
    dragFrom = canvasPos (e);
    float n = 0.0f;
    if (jumpTo (dragFrom, n)) setNorm (n, false);
    dragNorm = param.getValue();
    repaint();
}

void ValueControl::mouseDrag (const MouseEvent& e)
{
    if (! dragging) return;
    dragNorm = jlimit (0.0f, 1.0f, dragNorm + (float) dragDelta (e, dragFrom) * (e.mods.isShiftDown() ? 0.2f : 1.0f));
    dragFrom = canvasPos (e);
    setNorm (dragNorm, false);
}

void ValueControl::mouseUp (const MouseEvent& e)
{
    if (! dragging) return;
    dragging = false;
    param.endChangeGesture();
    if (isLabel (canvasPos (e)) && ! e.mouseWasDraggedSinceMouseDown()) showTextEditor();
    repaint();
}

void ValueControl::mouseDoubleClick (const MouseEvent& e)
{
    if (isLabel (canvasPos (e))) return;
    setNorm (param.getDefaultValue(), ! dragging);
    dragNorm = param.getValue();
}

void ValueControl::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    if (dragging || approximatelyEqual (w.deltaY, 0.0f)) return;
    if (Time::getMillisecondCounter() > showUntil || showUntil == 0) ui.proc.rememberForUndo();
    const float d = (w.isReversed ? -w.deltaY : w.deltaY) * (e.mods.isShiftDown() ? 0.02f : 0.1f);
    const auto& r = param.getNormalisableRange();
    const float step = r.interval / (r.end - r.start);
    setNorm (param.getValue() + (std::abs (d) < step ? (d > 0 ? step : -step) : d), true);
}

void ValueControl::showTextEditor()
{
    editor = std::make_unique<TextEditor>();
    auto& t = *editor;
    t.setFont (ui.skin.font (16.0f, true));
    t.setJustification (Justification::centred);
    t.setColour (TextEditor::backgroundColourId, Colour (0xff17181a));
    t.setColour (TextEditor::textColourId, Colours::white);
    t.setColour (TextEditor::outlineColourId, ui.th().curve);
    t.setColour (TextEditor::focusedOutlineColourId, ui.th().curve);
    t.setBounds (editorBounds());
    t.setText (param.getCurrentValueAsText(), false);
    addAndMakeVisible (t);
    t.selectAll();
    t.grabKeyboardFocus();

    auto close = [safe = SafePointer<ValueControl> (this)] { MessageManager::callAsync ([safe] { if (safe != nullptr) safe->editor.reset(); }); };
    t.onEscapeKey = close;
    t.onFocusLost = close;
    t.onReturnKey = [this, close]
    {
        if (editor->getText().containsAnyOf ("0123456789"))
        {
            ui.proc.rememberForUndo();
            setNorm (param.getValueForText (editor->getText()), true);
        }
        close();
    };
}

std::unique_ptr<AccessibilityHandler> ValueControl::createAccessibilityHandler()
{
    struct Value final : AccessibilityValueInterface
    {
        explicit Value (ValueControl& o) : c (o) {}
        bool isReadOnly() const override                      { return false; }
        double getCurrentValue() const override               { return c.param.convertFrom0to1 (c.param.getValue()); }
        String getCurrentValueAsString() const override       { return c.valueText(); }
        void setValue (double v) override                     { c.ui.proc.rememberForUndo(); c.setNorm (c.param.convertTo0to1 ((float) v), true); }
        void setValueAsString (const String& s) override      { setValue (c.param.convertFrom0to1 (c.param.getValueForText (s))); }
        AccessibleValueRange getRange() const override
        {
            const auto& r = c.param.getNormalisableRange();
            return { { (double) r.start, (double) r.end }, (double) r.interval };
        }
        ValueControl& c;
    };
    return std::make_unique<AccessibilityHandler> (*this, AccessibilityRole::slider, AccessibilityActions{},
                                                   AccessibilityHandler::Interfaces { std::make_unique<Value> (*this) });
}

//============================================================================== Knob
Knob::Knob (Shared& s, const Spec& sp) : ValueControl (s, sp.id), spec (sp)
{
    const float half = 58.0f;
    place (sp.x - half, sp.y - sp.radius - 6.0f, half * 2.0f, sp.labelY + 14.0f - (sp.y - sp.radius - 6.0f));
    setMouseCursor (MouseCursor::UpDownResizeCursor);
}

bool Knob::hitTest (int lx, int ly)
{
    const Point<float> p ((float) (lx + getX()), (float) (ly + getY()));
    return p.getDistanceFrom ({ spec.x, spec.y }) < spec.radius + 9.0f || (isLabel (p) && std::abs (p.x - spec.x) < 52.0f);
}

double Knob::dragDelta (const MouseEvent& e, Point<float> from) const
{
    const auto p = canvasPos (e);
    return ((from.y - p.y) + (p.x - from.x) * 0.5) / 190.0;
}

Rectangle<int> Knob::editorBounds() const
{
    return Rectangle<float> (spec.x - 40.0f, spec.labelY - 12.0f, 80.0f, 24.0f).toNearestInt() - getPosition();
}

void Knob::tick (float)
{
    const float n = param.getValue();
    const bool show = showingValue();
    if (modeChanged() || ! exactlyEqual (n, lastNorm) || show != wasShowing) { lastNorm = n; wasShowing = show; repaint(); }
}

void Knob::paint (Graphics& g)
{
    toCanvas (g);
    const auto& t = ui.th();
    const float k = spec.cap / 29.0f, c = spec.cap;
    {
        Graphics::ScopedSaveState ss (g);
        g.addTransform (AffineTransform::rotation (degreesToRadians (-150.0f + 300.0f * param.getValue())).translated (spec.x, spec.y));
        const float w1 = 1.8f * jmax (k, 0.85f);
        g.setColour (Colours::white.withAlpha (0.92f));  g.fillRect (-w1 * 0.5f, -c - 12.5f * k, w1, 9.5f * k);
        g.setColour (Colours::white.withAlpha (0.35f));  g.fillRect (0.6f - 2.6f * k, -c + 1.8f * k, 5.2f * k, 16.2f * k);
        g.setColour (t.pointer);                         g.fillRect (-1.9f * k, -c + 2.0f * k, 3.8f * k, 16.0f * k);
    }
    const bool show = showingValue();
    ui.skin.text (g, show ? valueText() : String (spec.name), spec.x, spec.labelY, 17.0f, show ? Colours::white : t.text, Justification::centred, true);
}

//============================================================================== Fader
Fader::Fader (Shared& s) : ValueControl (s, id::level)
{
    place (190, 832, 474, 88);
    setMouseCursor (MouseCursor::LeftRightResizeCursor);
}

double Fader::dragDelta (const MouseEvent& e, Point<float> from) const { return (canvasPos (e).x - from.x) / (x1 - x0); }

bool Fader::jumpTo (Point<float> p, float& n) const
{
    if (std::abs (p.x - capX()) <= 44.0f) return false;
    n = (p.x - x0) / (x1 - x0);
    return true;
}

Rectangle<int> Fader::editorBounds() const { return Rectangle<float> (capX() - 32.0f, 834.0f, 64.0f, 22.0f).toNearestInt() - getPosition(); }

void Fader::tick (float)
{
    const float n = param.getValue();
    const bool show = showingValue();
    if (modeChanged() || ! exactlyEqual (n, lastNorm) || show != wasShowing) { lastNorm = n; wasShowing = show; repaint(); }
}

void Fader::paint (Graphics& g)
{
    toCanvas (g);
    const auto& t = ui.th();
    const float cx = capX();
    if (cx > 240.0f)
    {
        Graphics::ScopedSaveState ss (g);
        Path slot;  slot.addRoundedRectangle (238.5f, 877.4f, 374.0f, 9.4f, 4.7f);
        g.reduceClipRegion (slot);
        const Rectangle<float> r (238.0f, 877.0f, cx - 238.0f, 10.4f);
        g.setGradientFill (ColourGradient (t.fader0, 238.0f, 0.0f, t.fader1, 612.0f, 0.0f, false));
        g.fillRect (r);
        ColourGradient tube (Colours::black.withAlpha (0.45f), 0.0f, 877.0f, Colours::black.withAlpha (0.35f), 0.0f, 887.0f, false);
        tube.addColour (0.35, Colours::white.withAlpha (0.35f));
        tube.addColour (0.60, Colours::white.withAlpha (0.20f));
        g.setGradientFill (tube);
        g.fillRect (r);
    }
    for (int i = 0; i < 7; ++i)      // sombra blanda de la tapa
    {
        const float e = 8.0f - (float) i * 1.6f;
        g.setColour (Colours::black.withAlpha (0.085f));
        g.fillRoundedRectangle (Rectangle<float> (cx - 43.0f, 865.0f, 86.0f, 43.0f).expanded (e), 5.0f + jmax (0.0f, e));
    }
    g.setOpacity (1.0f);
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (ui.skin.get (Skin::fader), Rectangle<float> (cx - 50.3f, 852.0f, 101.0f, 62.0f));

    if (showingValue())
    {
        g.setColour (Colour (0xeb121214));
        g.fillRoundedRectangle (cx - 27.0f, 836.0f, 54.0f, 19.0f, 4.0f);
        ui.skin.text (g, valueText(), cx, 845.5f, 13.5f, Colours::white);
    }
}

//============================================================================== Band split
BandSplitSwitch::BandSplitSwitch (Shared& s) : RackItem (s)
{
    place (368, 976, 128, 140);
    setTitle ("Band Split");
    pos = ui.proc.value (id::split);
}

void BandSplitSwitch::tick (float dt)
{
    const float p = approach (pos, ui.proc.value (id::split), dt, 18.0f);
    if (modeChanged() || ! exactlyEqual (p, pos)) { pos = p; repaint(); }
}

void BandSplitSwitch::mouseDown (const MouseEvent&)
{
    ui.proc.rememberForUndo();
    ui.proc.setFromGui (id::split, ui.proc.value (id::split) > 0.5f ? 0.0f : 1.0f);
}

void BandSplitSwitch::paint (Graphics& g)
{
    toCanvas (g);
    const auto c = ui.th().text;
    const auto& sk = ui.skin;
    sk.text (g, "OFF", 390.5f, 992.0f, 13.5f, c);     sk.text (g, "ON", 472.5f, 992.0f, 13.5f, c);
    sk.text (g, "OFF", 386.5f, 1049.5f, 13.5f, c);    sk.text (g, "ON", 473.5f, 1049.5f, 13.5f, c);
    sk.text (g, "BAND SPLIT", 431.7f, 1103.0f, 17.0f, c, Justification::centred, true);
    Skin::led (g, 390.5f, 1012.0f, 5.8f, Colour (0xff6fae5a), 0.75f * (1.0f - pos));
    Skin::led (g, 472.5f, 1012.0f, 5.8f, Colour (0xffffb93a), pos);

    const auto rot = AffineTransform::scale (1.0f, 1.0f - 0.22f * std::sin (MathConstants<float>::pi * pos))
                         .rotated (degreesToRadians (62.0f - 124.0f * pos)).translated (431.6f, 1048.6f);
    for (int i = 0; i < 3; ++i)
    {
        Path sh;  sh.addRoundedRectangle (-7.5f + (float) i, -2.0f + (float) i, 15.0f - 2.0f * (float) i, 33.0f - 2.0f * (float) i, 7.0f);
        g.setColour (Colours::black.withAlpha (0.16f));
        g.fillPath (sh, rot.translated (0.0f, 3.0f));
    }
    const auto& im = sk.get (Skin::lever);
    g.setOpacity (1.0f);
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImageTransformed (im, AffineTransform::scale (28.0f / (float) im.getWidth(), 54.0f / (float) im.getHeight())
                                    .translated (-13.2f, -18.6f).followedBy (rot));
}

//============================================================================== Bypass
BypassButton::BypassButton (Shared& s) : RackItem (s) { place (532, 1008, 81, 108); setTitle ("Bypass"); amount = ui.proc.value (id::bypass); }

bool BypassButton::hitTest (int x, int y) { return Point<int> (x + getX(), y + getY()).toFloat().getDistanceFrom ({ 572.6f, 1047.0f }) < 37.0f; }

void BypassButton::mouseDown (const MouseEvent&)
{
    ui.proc.rememberForUndo();
    ui.proc.setFromGui (id::bypass, ui.proc.value (id::bypass) > 0.5f ? 0.0f : 1.0f);
}

void BypassButton::tick (float dt)
{
    const float a = approach (amount, ui.proc.value (id::bypass), dt, 18.0f);
    if (modeChanged() || ! exactlyEqual (a, amount)) { amount = a; repaint(); }
}

void BypassButton::paint (Graphics& g)
{
    toCanvas (g);
    const auto& t = ui.th();
    auto ring = [&] (float width, Colour c) { g.setColour (c); g.drawEllipse (572.6f - 23.2f, 1047.0f - 23.2f, 46.4f, 46.4f, width); };
    const float on = 0.24f + 0.76f * amount;
    ring (7.0f, t.ring.withAlpha (0.18f * on));
    ring (3.4f, t.ring.withAlpha (on));
    ring (1.0f, Colours::white.withAlpha (0.6f * amount));
    ui.skin.text (g, "BYPASS", 572.5f, 1103.0f, 17.0f, t.text, Justification::centred, true);
}

//============================================================================== Oversampling
OversamplingControl::OversamplingControl (Shared& s) : RackItem (s) { place (642, 976, 136, 140); setTitle ("Oversampling"); }

void OversamplingControl::tick (float)
{
    const int o = roundToInt (ui.proc.value (id::os));
    if (modeChanged() || o != lastOs || std::abs (clip - lastClip) > 0.01f) { lastOs = o; lastClip = clip; repaint(); }
}

void OversamplingControl::mouseDown (const MouseEvent& e)
{
    const auto p = e.position + getPosition().toFloat();
    int next = -1;
    if (p.y < 1026.0f)
    {
        for (int i = 0; i < 3; ++i) if (std::abs (p.x - (665.0f + 30.0f * (float) i)) < 14.0f) next = i;
        if (p.x > 742.0f) clip = 0.0f;
    }
    else if (p.y < 1072.0f) { next = (roundToInt (ui.proc.value (id::os)) + 1) % 3; pressed = true; }
    if (next >= 0) { ui.proc.rememberForUndo(); ui.proc.setFromGui (id::os, (float) next); }
    repaint();
}

void OversamplingControl::paint (Graphics& g)
{
    toCanvas (g);
    const auto& t = ui.th();
    const char* names[] = { "1x", "2x", "4x" };
    const int os = roundToInt (ui.proc.value (id::os));
    for (int i = 0; i < 3; ++i)
    {
        const float x = 665.0f + 30.0f * (float) i;
        ui.skin.text (g, names[i], x, 992.0f, 13.5f, t.text);
        if (i < 2) ui.skin.text (g, "/", x + 15.0f, 992.0f, 13.5f, t.text);
        Skin::led (g, x, 1012.0f, 5.8f, os == i ? t.osLed : Colour (0xff8a7a35), os == i ? 1.0f : 0.1f);
    }
    ui.skin.text (g, "CLIP", 758.0f, 992.0f, 13.5f, t.text);
    Skin::led (g, 758.0f, 1012.0f, 5.8f, Colour (0xffff2a2a), clip);
    ui.skin.text (g, "OVERSAMPLING", 710.0f, 1103.0f, 17.0f, t.text, Justification::centred, true);
    if (pressed) { g.setColour (Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (684.0f, 1035.0f, 52.0f, 26.0f, 4.0f); }
}

//============================================================================== LEDs
ClipLed::ClipLed (Shared& s) : RackItem (s) { place (640, 243, 48, 50); setTitle ("Clip"); }
void ClipLed::tick (float) { if (modeChanged() || std::abs (clip - lastClip) > 0.01f) { lastClip = clip; repaint(); } }
void ClipLed::paint (Graphics& g)
{
    toCanvas (g);
    ui.skin.text (g, "CLIP", 664.0f, 252.0f, 14.5f, ui.th().text);
    Skin::led (g, 664.0f, 271.5f, 6.2f, Colour (0xffff2a2a), clip);
}

PowerLed::PowerLed (Shared& s) : RackItem (s) { place (730, 181, 44, 44); setInterceptsMouseClicks (false, false); }
void PowerLed::tick (float dt) { const float o = approach (off, ui.proc.value (id::bypass), dt, 18.0f); if (! exactlyEqual (o, off)) { off = o; repaint(); } }
void PowerLed::paint (Graphics& g)
{
    if (off <= 0.0f) return;
    toCanvas (g);
    g.setGradientFill (ColourGradient (Colour (0xff5c7a55).withAlpha (off), 748.0f, 198.0f, Colour (0xff14200f).withAlpha (off), 769.0f, 203.0f, true));
    g.fillEllipse (752.0f - 16.6f, 203.0f - 16.6f, 33.2f, 33.2f);
}

//============================================================================== Medidores
namespace
{
constexpr float meterDb[] = { 6, 3, 0, -3, -6, -12, -18, -24, -36, -60 };
constexpr float meterTop = 405.6f, meterStep = 37.72f;
float meterY (float d)
{
    if (d >= 6.0f) return meterTop;
    for (int i = 0; i < 9; ++i)
        if (d >= meterDb[i + 1]) return meterTop + meterStep * ((float) i + (meterDb[i] - d) / (meterDb[i] - meterDb[i + 1]));
    return 1.0e4f;
}
}

Meter::Meter (Shared& s, float centre, const String& title) : RackItem (s), cx (centre)
{
    place (cx - 34.0f, 376, 68, 384);
    setTitle (title);
    setInterceptsMouseClicks (false, false);
}

void Meter::feed (float l, float r) { pending[0] = jmax (pending[0], l); pending[1] = jmax (pending[1], r); }

void Meter::tick (float dt)
{
    uint64 key = (uint64) ui.mode() + 1;
    for (int c = 0; c < 2; ++c)
    {
        auto& m = ch[c];
        const float d = Decibels::gainToDecibels (pending[c], -100.0f);
        pending[c] = 0.0f;
        m.db = jmax (d, m.db - 26.0f * dt, -100.0f);
        if (d >= m.peak) { m.peak = d; m.hold = 1.1f; }
        else if ((m.hold -= dt) <= 0.0f) m.peak = jmax (-100.0f, m.peak - 22.0f * dt);
        key = key * 131 + (uint64) (int64) jlimit (0.0f, 900.0f, meterY (m.db) * 0.5f);
        key = key * 131 + (uint64) (int64) jlimit (0.0f, 900.0f, meterY (m.peak) * 0.5f);
    }
    if (key != lastKey) { lastKey = key; repaint(); }
}

void Meter::paint (Graphics& g)
{
    toCanvas (g);
    const auto& t = ui.th();
    ui.skin.text (g, "L", cx - 21.3f, 387.0f, 14.0f, Colour (0xffd9dcdd));
    ui.skin.text (g, "R", cx + 21.3f, 387.0f, 14.0f, Colour (0xffd9dcdd));
    for (int i = 0; i < 10; ++i)
        ui.skin.text (g, (meterDb[i] > 0 ? "+" : "") + String (roundToInt (meterDb[i])), cx, meterTop + meterStep * (float) i, 13.0f, Colour (0xffdfe2e3));

    for (int c = 0; c < 2; ++c)
    {
        const float x = cx + (c == 0 ? -21.3f : 21.3f), yv = meterY (ch[c].db), yp = meterY (ch[c].peak);
        for (int i = 0; i <= 41; ++i)
        {
            const float y = meterTop - 2.0f + (float) i * 8.29f, f = (float) i / 41.0f * 9.0f;
            const int zone = f < 1.0f ? 0 : f < 3.0f ? 1 : f < 3.3f ? 2 : 3;
            const Colour on[]  { t.hot,    Colour (0xffffb52e), Colour (0xffc8d23c), Colour (0xff3fe05e) };
            const Colour off[] { t.hotDim, Colour (0xff33260f), Colour (0xff2a2d12), Colour (0xff12291a) };
            if (y + 2.0f >= yv || (ch[c].peak > -60.0f && std::abs (y + 2.0f - yp) < 4.15f))
            {
                g.setColour (on[zone].withAlpha (0.22f));          g.fillRect (x - 8.0f, y - 1.8f, 16.0f, 9.0f);
                g.setColour (on[zone]);                            g.fillRect (x - 6.0f, y, 12.0f, 5.4f);
                g.setColour (Colours::white.withAlpha (0.28f));    g.fillRect (x - 6.0f, y, 12.0f, 1.8f);
            }
            else { g.setColour (off[zone]); g.fillRect (x - 6.0f, y, 12.0f, 5.4f); }
        }
    }
}

//============================================================================== Barra superior
Toolbar::Toolbar (Shared& s) : RackItem (s) { place (56, 120, 750, 38); setTitle ("Toolbar"); }

Rectangle<float> Toolbar::area (Item i)
{
    switch (i)
    {
        case preset: return { 133, 126, 266, 26 };
        case modeA:  return { 450, 127, 30, 24 };
        case modeB:  return { 480, 127, 30, 24 };
        case undo:   return { 537, 127, 30, 24 };
        case redo:   return { 567, 127, 30, 24 };
        case reset:  return { 605, 127, 29, 24 };
        case menu:   return { 634, 127, 31, 24 };
        case gear:   return { 692, 127, 29, 24 };
        case clock:  return { 731, 127, 67, 24 };
        case none:   break;
    }
    return {};
}

Toolbar::Item Toolbar::itemAt (Point<float> local) const
{
    const auto p = local + getPosition().toFloat();
    for (auto i : { preset, modeA, modeB, undo, redo, reset, menu, gear, clock })
        if (area (i).expanded (0.0f, 4.0f).contains (p)) return i;
    return none;
}

void Toolbar::tick (float)
{
    const auto k = ui.proc.presetName + String (ui.mode()) + String ((int) ui.proc.canUndo()) + String ((int) ui.proc.canRedo()) + String (ui.proc.getSampleRate());
    if (k != lastKey) { lastKey = k; repaint(); }
}

void Toolbar::mouseMove (const MouseEvent& e)
{
    const auto i = itemAt (e.position);
    if (i == hover) return;
    hover = i;
    const char* tips[] = { "", "Presets", "Mode A: Classic", "Mode B: Warm", "Undo", "Redo", "Reset to default", "Menu", "Settings", "Host sample rate" };
    setTooltip (tips[(int) i]);
    setMouseCursor (i == none || i == clock ? MouseCursor::NormalCursor : MouseCursor::PointingHandCursor);
    repaint();
}

void Toolbar::mouseDown (const MouseEvent& e)
{
    auto& p = ui.proc;
    switch (itemAt (e.position))
    {
        case preset: presetMenu();   break;
        case menu:   fileMenu();     break;
        case gear:   settingsMenu(); break;
        case modeA:  if (ui.mode() != 0) { p.rememberForUndo(); p.setFromGui (id::mode, 0.0f); } break;
        case modeB:  if (ui.mode() != 1) { p.rememberForUndo(); p.setFromGui (id::mode, 1.0f); } break;
        case undo:   p.undo(); break;
        case redo:   p.redo(); break;
        case reset:  p.resetToDefault(); break;
        case none: case clock: break;
    }
    repaint();
}

Rectangle<int> Toolbar::screenArea (Item i) const { return localAreaToGlobal ((area (i) - getPosition().toFloat()).toNearestInt()); }

void Toolbar::presetMenu()
{
    PopupMenu m;
    m.addSectionHeader ("Factory");
    const auto& f = factoryPresets();
    for (int i = 0; i < (int) f.size(); ++i)
        m.addItem (f[(size_t) i].name, true, ui.proc.presetName == f[(size_t) i].name, [this, i] { ui.proc.applyFactoryPreset (i); });
    if (const auto files = UserPresets::list(); ! files.isEmpty())
    {
        m.addSectionHeader ("User");
        for (const auto& file : files)
            m.addItem (file.getFileNameWithoutExtension(), true, ui.proc.presetName == file.getFileNameWithoutExtension(),
                       [this, file] { ui.proc.loadUserPreset (file); });
    }
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (screenArea (preset)).withMinimumWidth (screenArea (preset).getWidth())
                         .withDeletionCheck (*this));
}

void Toolbar::fileMenu()
{
    PopupMenu m;
    const String pattern = String ("*") + UserPresets::extension;
    m.addItem ("Save preset...", [this, pattern]
    {
        UserPresets::folder().createDirectory();
        chooser = std::make_unique<FileChooser> ("Save preset", UserPresets::folder().getChildFile (String ("My preset") + UserPresets::extension), pattern);
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                              [safe = SafePointer<Toolbar> (this)] (const FileChooser& fc)
        {
            if (safe != nullptr && fc.getResult() != File())
                safe->ui.proc.saveUserPreset (fc.getResult().withFileExtension (UserPresets::extension));
        });
    });
    m.addItem ("Load preset...", [this, pattern]
    {
        chooser = std::make_unique<FileChooser> ("Load preset", UserPresets::folder(), pattern);
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                              [safe = SafePointer<Toolbar> (this)] (const FileChooser& fc)
        {
            if (safe != nullptr && fc.getResult().existsAsFile()) safe->ui.proc.loadUserPreset (fc.getResult());
        });
    });
    m.addItem ("Show presets folder", [] { UserPresets::folder().createDirectory(); UserPresets::folder().revealToUser(); });
    m.addSeparator();
    m.addItem ("CLUB-INFLATOR " JucePlugin_VersionString, false, false, nullptr);
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (screenArea (menu)).withDeletionCheck (*this));
}

void Toolbar::settingsMenu()
{
    PopupMenu m, size;
    for (int pc : { 50, 60, 70, 80, 90, 100, 125, 150 })
        size.addItem (String (pc) + " %", true, std::abs (ui.proc.uiScale * 100.0f - (float) pc) < 1.0f,
                      [this, pc] { if (onScale) onScale ((float) pc * 0.01f); });
    m.addSubMenu ("Window size", size);
    m.addItem ("Curve in front of the sandwich", true, ui.proc.curveInFront, [this] { ui.proc.curveInFront = ! ui.proc.curveInFront; });
    m.addItem ("Animate the sandwich", true, ui.proc.animateSandwich, [this] { ui.proc.animateSandwich = ! ui.proc.animateSandwich; });
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (screenArea (gear)).withDeletionCheck (*this));
}

void Toolbar::paint (Graphics& g)
{
    toCanvas (g);
    const auto& t = ui.th();
    const auto& sk = ui.skin;
    auto box = [&] (Rectangle<float> r, Colour c, bool hov)
    {
        g.setColour (c);                                                    g.fillRoundedRectangle (r, 3.0f);
        g.setColour (Colours::white.withAlpha (hov ? 0.33f : 0.08f));       g.drawRoundedRectangle (r, 3.0f, 1.0f);
    };

    sk.text (g, "PRESET:", 68.0f, 139.0f, 15.0f, Colour (0xffc9cccd), Justification::left);
    box (area (preset), t.presetBox, hover == preset);
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (Rectangle<int> (136, 126, 236, 26));
        sk.text (g, ui.proc.presetName, 142.0f, 139.0f, 15.0f, Colour (0xffeceeee), Justification::left);
    }
    Path tri;  tri.addTriangle (381.0f, 135.4f, 392.0f, 135.4f, 386.5f, 143.6f);
    g.setColour (t.triangle);  g.fillPath (tri);

    const int mode = ui.mode();
    box ({ 450, 127, 60, 24 }, Colour (0xff26292a), hover == modeA || hover == modeB);
    g.setColour (t.segment);  g.fillRoundedRectangle (area (mode == 1 ? modeB : modeA), 3.0f);
    sk.text (g, "A", 465.0f, 139.0f, 15.0f, mode == 0 ? Colours::white : Colour (0xff8b8f91), Justification::centred, true);
    sk.text (g, "B", 495.0f, 139.0f, 15.0f, mode == 1 ? Colours::white : Colour (0xff8b8f91), Justification::centred, true);

    for (float x : { 524.0f, 679.0f })
    {
        g.setColour (Colours::black.withAlpha (0.5f));   g.fillRect (x, 127.0f, 1.0f, 24.0f);
        g.setColour (Colours::white.withAlpha (0.07f));  g.fillRect (x + 1.0f, 127.0f, 1.0f, 24.0f);
    }
    box ({ 537, 127, 60, 24 }, Colour (0xff2b2e2f), false);
    box ({ 605, 127, 60, 24 }, Colour (0xff2b2e2f), false);
    box (area (gear), Colour (0xff2b2e2f), false);
    g.setColour (Colours::black.withAlpha (0.4f));  g.fillRect (566.5f, 128.0f, 1.0f, 22.0f);  g.fillRect (634.0f, 128.0f, 1.0f, 22.0f);

    for (auto i : { undo, redo, reset, menu, gear })
    {
        const bool dis = (i == undo && ! ui.proc.canUndo()) || (i == redo && ! ui.proc.canRedo());
        g.setColour (dis ? Colour (0xff5d6163) : hover == i ? Colours::white : Colour (0xffc9cccd));
        auto at = AffineTransform::translation (area (i).getCentreX(), 139.0f);
        const PathStrokeType pen (1.8f, PathStrokeType::curved, PathStrokeType::rounded);
        Path p;
        if (i == undo || i == redo)
        {
            p.startNewSubPath (-3.0f, -6.5f);  p.lineTo (-6.5f, -3.0f);  p.lineTo (-3.0f, 0.5f);
            p.startNewSubPath (-6.5f, -3.0f);  p.lineTo (2.5f, -3.0f);
            p.addCentredArc (2.5f, 0.9f, 3.9f, 3.9f, 0.0f, 0.0f, MathConstants<float>::pi);
            p.lineTo (-2.5f, 4.8f);
            g.strokePath (p, pen, i == redo ? AffineTransform::scale (-1.0f, 1.0f).followedBy (at) : at);
        }
        else if (i == reset)
        {
            p.addCentredArc (0.0f, 0.4f, 6.0f, 6.0f, 0.0f, MathConstants<float>::halfPi + 0.25f, MathConstants<float>::twoPi + 0.67f, true);
            g.strokePath (p, pen, at);
            Path head;  head.addTriangle (6.6f, -6.4f, 6.6f, -1.6f, 1.8f, -2.4f);
            g.fillPath (head, at);
        }
        else if (i == menu)
        {
            for (float d : { -5.0f, 0.0f, 5.0f }) { p.startNewSubPath (-6.5f, d); p.lineTo (6.5f, d); }
            g.strokePath (p, pen, at);
        }
        else
        {
            p.setUsingNonZeroWinding (false);
            p.addEllipse (-5.4f, -5.4f, 10.8f, 10.8f);  p.addEllipse (-2.4f, -2.4f, 4.8f, 4.8f);
            g.fillPath (p, at);
            for (int k = 0; k < 8; ++k)
            {
                Path tooth;  tooth.addRectangle (-1.7f, -7.6f, 3.4f, 3.0f);
                g.fillPath (tooth, AffineTransform::rotation ((float) k * MathConstants<float>::pi * 0.25f).followedBy (at));
            }
        }
    }
    box (area (clock), Colour (0xff1a1c1d), false);
    const double sr = ui.proc.getSampleRate();
    sk.text (g, String ((sr > 0 ? sr : 44100.0) / 1000.0, 1) + " kHz", 764.5f, 139.0f, 14.5f, Colour (0xffe2e4e4));
}
} // namespace club
