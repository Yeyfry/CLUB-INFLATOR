#pragma once
#include "Skin.h"
#include "../PluginProcessor.h"

namespace club
{
/** Datos comunes que comparten todos los controles del rack. */
struct Shared
{
    ClubInflatorProcessor& proc;
    Skin& skin;
    int mode() const { return proc.value (id::mode) > 0.5f ? 1 : 0; }
    const Theme& th() const { return theme (mode()); }
};

/** Control del rack: se redibuja solo cuando cambia algo que le afecta. */
class RackItem : public juce::Component
{
public:
    explicit RackItem (Shared& s) : ui (s) {}
    virtual void tick (float dt) = 0;
    void place (float x, float y, float w, float h)   // posición en el lienzo de diseño
    {
        const auto r = juce::Rectangle<float> (x, y, w, h).getSmallestIntegerContainer();
        setBounds (r);
    }
    /** Lleva el origen de dibujo a coordenadas del lienzo. */
    void toCanvas (juce::Graphics& g) const { g.setOrigin (-getX(), -getY()); }
protected:
    Shared& ui;
    int lastMode = -1;
    bool modeChanged() { const int m = ui.mode(); const bool c = m != lastMode; lastMode = m; return c; }
};

/** Arrastre, rueda, doble clic, valor escrito y menú del host sobre un parámetro continuo. */
class ValueControl : public RackItem
{
public:
    ValueControl (Shared&, const char* paramId);
    ~ValueControl() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { hover = true;  repaint(); }
    void mouseExit  (const juce::MouseEvent&) override { hover = false; repaint(); }
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

protected:
    virtual double dragDelta (const juce::MouseEvent&, juce::Point<float> from) const = 0;   // en 0..1
    virtual bool   isLabel (juce::Point<float> canvas) const { juce::ignoreUnused (canvas); return false; }
    virtual bool   jumpTo (juce::Point<float> canvas, float& norm) const { juce::ignoreUnused (canvas, norm); return false; }
    virtual juce::Rectangle<int> editorBounds() const = 0;    // local
    juce::Point<float> canvasPos (const juce::MouseEvent& e) const { return e.position + getPosition().toFloat(); }
    juce::String valueText() const;
    void setNorm (float, bool gesture);
    void showTextEditor();
    void nudge() { showUntil = juce::Time::getMillisecondCounter() + 900; }
    bool showingValue() const { return hover || dragging || juce::Time::getMillisecondCounter() < showUntil; }

    juce::RangedAudioParameter& param;
    bool hover = false, dragging = false, wasShowing = false;
    float lastNorm = -1.0f, dragNorm = 0.0f;
    juce::uint32 showUntil = 0;
    juce::Point<float> dragFrom;
    std::unique_ptr<juce::TextEditor> editor;
};

class Knob final : public ValueControl
{
public:
    struct Spec { const char* id; const char* name; float x, y, radius, cap, labelY; };
    Knob (Shared&, const Spec&);
    void paint (juce::Graphics&) override;
    void tick (float) override;
    bool hitTest (int, int) override;
private:
    double dragDelta (const juce::MouseEvent&, juce::Point<float>) const override;
    bool   isLabel (juce::Point<float> p) const override { return std::abs (p.y - spec.labelY) < 12.0f; }
    juce::Rectangle<int> editorBounds() const override;
    const Spec spec;
};

class Fader final : public ValueControl
{
public:
    explicit Fader (Shared&);
    void paint (juce::Graphics&) override;
    void tick (float) override;
private:
    static constexpr float x0 = 247.0f, x1 = 605.5f;
    float capX() const { return x0 + (x1 - x0) * param.getValue(); }
    double dragDelta (const juce::MouseEvent&, juce::Point<float>) const override;
    bool   jumpTo (juce::Point<float>, float&) const override;
    juce::Rectangle<int> editorBounds() const override;
};

class BandSplitSwitch final : public RackItem
{
public:
    explicit BandSplitSwitch (Shared&);
    void paint (juce::Graphics&) override;
    void tick (float) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    float pos = 0.0f;
};

class BypassButton final : public RackItem
{
public:
    explicit BypassButton (Shared&);
    void paint (juce::Graphics&) override;
    void tick (float) override;
    bool hitTest (int, int) override;
    void mouseDown (const juce::MouseEvent&) override;
    float amount = 0.0f;
};

class OversamplingControl final : public RackItem
{
public:
    explicit OversamplingControl (Shared&);
    void paint (juce::Graphics&) override;
    void tick (float) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { pressed = false; repaint(); }
    float clip = 0.0f;      // lo alimenta el editor
private:
    int lastOs = -1; float lastClip = -1.0f; bool pressed = false;
};

/** LED CLIP del techo; clic para apagarlo. */
class ClipLed final : public RackItem
{
public:
    explicit ClipLed (Shared&);
    void paint (juce::Graphics&) override;
    void tick (float) override;
    void mouseDown (const juce::MouseEvent&) override { clip = 0.0f; }
    float clip = 0.0f;
private:
    float lastClip = -1.0f;
};

/** Piloto verde: se apaga con el bypass. */
class PowerLed final : public RackItem
{
public:
    explicit PowerLed (Shared&);
    void paint (juce::Graphics&) override;
    void tick (float) override;
private:
    float off = 0.0f;
};

class Meter final : public RackItem
{
public:
    Meter (Shared&, float centreX, const juce::String& title);
    void paint (juce::Graphics&) override;
    void tick (float dt) override;
    void feed (float left, float right);
private:
    struct Ch { float db = -100, peak = -100, hold = 0; } ch[2];
    float cx; float pending[2] { 0, 0 };
    juce::uint64 lastKey = 0;
};

class Toolbar final : public RackItem, public juce::SettableTooltipClient
{
public:
    explicit Toolbar (Shared&);
    void paint (juce::Graphics&) override;
    void tick (float) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = none; repaint(); }
    std::function<void (float)> onScale;
private:
    enum Item { none, preset, modeA, modeB, undo, redo, reset, menu, gear, clock };
    static juce::Rectangle<float> area (Item);
    Item itemAt (juce::Point<float>) const;
    void presetMenu();  void fileMenu();  void settingsMenu();
    juce::Rectangle<int> screenArea (Item) const;
    Item hover = none;
    juce::String lastKey;
    std::unique_ptr<juce::FileChooser> chooser;
};
} // namespace club
