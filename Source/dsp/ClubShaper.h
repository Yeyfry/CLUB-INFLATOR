#pragma once
#include <algorithm>
#include <cmath>

/*  CLUB-INFLATOR - núcleo matemático (C++ puro, sin dependencias).

    Modo A  "Classic": polinomio de inflado con la misma forma de curva que
            popularizó Oxford Inflator (aproximación pública medida por la
            comunidad; no contiene código de Sonnox).
    Modo B  "Warm":    saturación suave de raíz, con un toque de 2.º armónico y
            agudos generados más discretos: más cuerpo, menos brillo.          */
namespace club
{
struct ShapeA
{
    float a = 1.5f, b = 0.0f, c = -0.5f, d = 0.0625f;

    void setCurve (float curve) noexcept   // -50 .. +50
    {
        a = 1.0f + (curve + 50.0f) * 0.01f;
        b = -curve * 0.02f;
        c = (curve - 50.0f) * 0.01f;
        d = 0.0625f - curve * 0.0025f + curve * curve * 0.000025f;
    }

    float operator() (float x) const noexcept
    {
        const float s  = std::min (std::abs (x), 1.0f);
        const float s2 = s * s, s3 = s2 * s;
        const float y  = a * s + b * s2 + c * s3 - d * (s2 - 2.0f * s3 + s2 * s2);
        return x < 0.0f ? -y : y;
    }
};

struct ShapeB
{
    static constexpr float even = 0.08f;
    float h = 1.5f;

    void setCurve (float curve) noexcept   { h = 1.5f * std::exp2 (curve * 0.03f); }

    float odd (float x) const noexcept
    {
        x = std::clamp (x, -1.0f, 1.0f);
        return x * std::sqrt ((1.0f + h) / (1.0f + h * x * x));
    }

    float operator() (float x) const noexcept
    {
        x = std::clamp (x, -1.0f, 1.0f);
        const float x2 = x * x;
        return odd (x) + even * x2 * (1.0f - x2);
    }
};

/** Curva estática que dibuja la pantalla (entrada y salida en amplitud lineal, x >= 0). */
inline float displayTransfer (float x, float curve, float level, float mix, float modeBlend, float ceiling) noexcept
{
    ShapeA sa; sa.setCurve (curve);
    ShapeB sb; sb.setCurve (curve);
    const float u   = std::min (x, 1.0f);
    const float f   = sa (u) + (sb.odd (u) - sa (u)) * modeBlend;
    const float wet = u + level * (f - u);
    return std::min (x + (wet - x) * mix, ceiling);
}

struct OnePole
{
    float z = 0.0f, k = 0.0f;
    void  setCutoff (double hz, double sr) noexcept { k = (float) (1.0 - std::exp (-2.0 * 3.14159265358979323846 * hz / sr)); }
    float operator() (float x) noexcept             { z += k * (x - z); return z; }
    void  reset() noexcept                          { z = 0.0f; }
};

/** Estado por canal + una muestra de proceso. */
struct ChannelCore
{
    OnePole low, high, dc, air, body;

    void prepare (double sr) noexcept
    {
        low.setCutoff (240.0, sr);  high.setCutoff (2400.0, sr);
        dc.setCutoff (8.0, sr);     air.setCutoff (1500.0, sr);   body.setCutoff (180.0, sr);
        reset();
    }
    void reset() noexcept { low.reset(); high.reset(); dc.reset(); air.reset(); body.reset(); }

    /** Devuelve solo lo que el inflado AÑADE a d (|d| <= 1).  modeB y split son mezclas 0..1. */
    float inflate (float d, const ShapeA& sa, const ShapeB& sb, float modeB, float split) noexcept
    {
        // Tres bandas complementarias: low + mid + high == d exactamente (sin giro de fase).
        const float lo = low (d), hi = d - high (d), mid = d - lo - hi;

        auto run = [&] (const auto& f)
        {
            float r = 0.0f;
            if (split < 1.0f) r += (1.0f - split) * (f (d) - d);
            if (split > 0.0f) r += split * (f (lo) + f (mid) + f (hi) - d);
            return r;
        };

        float delta = 0.0f;
        if (modeB < 1.0f) delta += (1.0f - modeB) * run (sa);
        if (modeB > 0.0f)
        {
            float w = run (sb);
            w -= dc (w);
            delta += modeB * (0.25f * w + 0.75f * air (w) + 0.20f * body (w));
        }
        return delta;
    }
};
} // namespace club
