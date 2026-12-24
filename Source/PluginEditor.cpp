#include "PluginEditor.h"

using namespace juce;

ClubInflatorEditor::MenuLook::MenuLook()
{
    setColour (PopupMenu::backgroundColourId,            Colour (0xff1b1c1e));
    setColour (PopupMenu::textColourId,                  Colour (0xffe9e6e8));
    setColour (PopupMenu::headerTextColourId,            Colour (0xff9a959a));
    setColour (PopupMenu::highlightedBackgroundColourId, Colour (0xffb03b6c));
    setColour (PopupMenu::highlightedTextColourId,       Colours::white);
    setColour (TooltipWindow::backgroundColourId,        Colour (0xff1b1c1e));
    setColour (TooltipWindow::textColourId,              Colour (0xffe9e6e8));
    setColour (TooltipWindow::outlineColourId,           Colour (0xff3a3b3e));
}

//==============================================================================
ClubInflatorEditor::Backdrop::Backdrop (club::Shared& s) : RackItem (s)
{
    place (0, 0, (float) club::Skin::W, (float) club::Skin::H);
    setOpaque (true);
    setBufferedToImage (true);
    setInterceptsMouseClicks (false, false);
    blend = (float) ui.mode();
}

void ClubInflatorEditor::Backdrop::tick (float dt)
{
    const float b = club::approach (blend, (float) ui.mode(), dt, 12.0f);
    if (modeChanged() || ! exactlyEqual (b, blend)) { blend = b; repaint(); }
}

void ClubInflatorEditor::Backdrop::paint (Graphics& g)
{
    ui.skin.prepare (g.getInternalContext().getPhysicalPixelScaleFactor());
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    const auto all = getLocalBounds().toFloat();
    g.drawImage (ui.skin.get (blend < 1.0f ? club::Skin::bgA : club::Skin::bgB), all);
    if (blend > 0.0f && blend < 1.0f)
    {
        g.setOpacity (blend);
        g.drawImage (ui.skin.get (club::Skin::bgB), all);
        g.setOpacity (1.0f);
    }

    const auto c = ui.th().text;
    const std::tuple<const char*, float, float> labels[] {
        { "0", 269.0f, 205.5f },       { "0", 431.6f, 205.5f },
        { "-12dB", 221.0f, 320.0f },   { "+12dB", 319.5f, 320.0f },
        { "-12dB", 383.0f, 320.0f },   { "+12dB", 482.0f, 320.0f },
        { "-12dB", 539.0f, 320.0f },   { "0dB", 638.0f, 320.0f },
        { "0", 139.2f, 985.5f },       { "-50", 103.0f, 1082.5f }, { "+50", 177.0f, 1082.5f },
        { "0%", 249.5f, 1082.5f },     { "100%", 329.0f, 1082.5f } };
    for (auto [s, x, y] : labels) ui.skin.text (g, s, x, y, 13.5f, c);
}

//==============================================================================
ClubInflatorEditor::ClubInflatorEditor (ClubInflatorProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      input   (shared, { club::id::input,   "INPUT",        269.0f, 269.5f,  45.0f, 29.0f, 339.0f }),
      output  (shared, { club::id::output,  "OUTPUT",       431.6f, 269.5f,  45.0f, 29.0f, 339.0f }),
      ceiling (shared, { club::id::ceiling, "CEILING",      589.0f, 271.5f,  36.0f, 23.0f, 339.0f }),
      curve   (shared, { club::id::curve,   "CURVE",        139.2f, 1041.0f, 35.0f, 23.0f, 1103.0f }),
      mix     (shared, { club::id::mix,     "EFFECT / MIX", 286.3f, 1041.5f, 35.0f, 23.0f, 1103.0f }),
      vblank (this, [this] (double now)
      {
          const float dt = lastTime > 0.0 ? (float) jlimit (0.001, 0.05, now - lastTime) : 0.016f;
          lastTime = now;
          advance (dt);
      })
{
    setLookAndFeel (&look);
    setOpaque (true);
    addAndMakeVisible (panel);
    panel.setInterceptsMouseClicks (false, true);
    panel.setSize (club::Skin::W, club::Skin::H);

    for (Component* c : std::initializer_list<Component*> { &backdrop, &toolbar, &input, &output, &ceiling, &clipLed, &power, &meterIn, &meterOut,
                                                            &screen, &fader, &curve, &mix, &split, &bypass, &oversampling })
        panel.addAndMakeVisible (c);

    toolbar.onScale = [this] (float s) { setSize (roundToInt ((float) club::Skin::W * s), roundToInt ((float) club::Skin::H * s)); };

    const float scale = proc.uiScale;
    setResizable (true, true);
    setResizeLimits (346, 461, 1728, 2304);
    getConstrainer()->setFixedAspectRatio ((double) club::Skin::W / (double) club::Skin::H);
    setSize (roundToInt ((float) club::Skin::W * scale), roundToInt ((float) club::Skin::H * scale));
    advance (0.016f);
}

ClubInflatorEditor::~ClubInflatorEditor() { setLookAndFeel (nullptr); }

void ClubInflatorEditor::resized()
{
    const float s = (float) getWidth() / (float) club::Skin::W;
    proc.uiScale = s;
    panel.setTransform (AffineTransform::scale (s));
}

void ClubInflatorEditor::advance (float dt)
{
    auto& m = proc.engine.meters;
    const float inL = m.in[0].exchange (0.0f), inR = m.in[1].exchange (0.0f);
    meterIn.feed (inL, inR);
    meterOut.feed (m.out[0].exchange (0.0f), m.out[1].exchange (0.0f));
    screen.feed (jmax (inL, inR));
    clipLed.clip      = m.clip.exchange (false)   ? 1.0f : jmax (0.0f, clipLed.clip - dt * 1.6f);
    oversampling.clip = m.osClip.exchange (false) ? 1.0f : jmax (0.0f, oversampling.clip - dt * 1.6f);

    for (club::RackItem* c : std::initializer_list<club::RackItem*> { &backdrop, &toolbar, &input, &output, &ceiling, &clipLed, &power, &meterIn, &meterOut,
                                                                     &screen, &fader, &curve, &mix, &split, &bypass, &oversampling })
        c->tick (dt);
}
