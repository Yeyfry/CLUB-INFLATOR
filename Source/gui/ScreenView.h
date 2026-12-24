#pragma once
#include "Controls.h"

namespace club
{
/** Pantalla CLUB INFLATOR ENGINE: rejilla, curva real de transferencia y sándwich animado. */
class ScreenView final : public RackItem
{
public:
    explicit ScreenView (Shared&);
    void paint (juce::Graphics&) override;
    void tick (float dt) override;
    void feed (float peak) { pending = juce::jmax (pending, peak); }

private:
    void drawSandwich (juce::Graphics&) const;
    float squash = 50.0f, velocity = 0.0f;                 // muelle: 0 abierto .. 100 aplastado
    float blend = 0.0f, bypassed = 0.0f;
    float fast = 0.0f, slow = 0.0f, pending = 0.0f;        // nivel de entrada para los puntos
    float lastKey[12] {};
};
} // namespace club
