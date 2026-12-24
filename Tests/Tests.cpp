/*  Pruebas de CLUB-INFLATOR. Uso:  ClubInflatorTests [carpeta_para_capturas]  */
#include "PluginEditor.h"
#include <iostream>

using namespace juce;
namespace
{
int failures = 0;
void check (bool ok, const String& what, const String& detail = {})
{
    std::cout << (ok ? "  ok    " : "  FAIL  ") << what << (detail.isNotEmpty() ? "  [" + detail + "]" : String()) << std::endl;
    if (! ok) ++failures;
}

constexpr double SR = 48000.0;
using Buf = AudioBuffer<float>;

Buf sine (double hz, float amp, int n, double sr = SR)
{
    Buf b (2, n);
    for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, amp * (float) std::sin (MathConstants<double>::twoPi * hz * i / sr));
    return b;
}
Buf noise (float amp, int n)
{
    Buf b (2, n); Random r (42);
    for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, amp * (r.nextFloat() * 2 - 1));
    return b;
}
int process (Buf& b, const club::Settings& s, int block = 256, double sr = SR)
{
    club::InflatorEngine e; e.prepare (sr, block, b.getNumChannels(), s);
    for (int p = 0; p < b.getNumSamples(); p += block)
    {
        float* ch[2] { b.getWritePointer (0) + p, b.getWritePointer (b.getNumChannels() - 1) + p };
        Buf v (ch, b.getNumChannels(), jmin (block, b.getNumSamples() - p)); e.process (v, s);
    }
    return e.getLatencySamples();
}
/** Amplitud de un componente (Goertzel con ventana de Hann). */
double tone (const Buf& b, double hz, int from, int n, double sr = SR)
{
    double re = 0, im = 0, w = 0;
    for (int i = 0; i < n; ++i)
    {
        const double win = 0.5 - 0.5 * std::cos (MathConstants<double>::twoPi * i / n), a = MathConstants<double>::twoPi * hz * i / sr;
        const double x = b.getSample (0, from + i) * win; re += x * std::cos (a); im -= x * std::sin (a); w += win;
    }
    return 2.0 * std::sqrt (re * re + im * im) / w;
}
double dB (double a) { return 20.0 * std::log10 (jmax (a, 1.0e-12)); }
double rms (const Buf& b, int from, int n) { return b.getRMSLevel (0, from, n); }
float maxStep (const Buf& b, int from, int to) { float m = 0; for (int i = from + 1; i < to; ++i) m = jmax (m, std::abs (b.getSample (0, i) - b.getSample (0, i - 1))); return m; }

void testDsp()
{
    std::cout << "\nCurva y motor" << std::endl;
    club::Settings full; full.inflammation = 100;

    {   // la curva A contra la fórmula publicada, punto a punto
        double worst = 0;
        for (float cu : { -50.f, -20.f, 0.f, 35.f, 50.f }) for (double x = 0; x <= 1.0; x += 0.01)
        {
            const double A = 1 + (cu + 50) / 100.0, B = -cu / 50.0, C = (cu - 50) / 100.0, D = 0.0625 - cu / 400.0 + cu * cu / 40000.0;
            const double y = A * x + B * x * x + C * x * x * x - D * (x * x - 2 * x * x * x + x * x * x * x);
            club::ShapeA s; s.setCurve (cu); worst = jmax (worst, std::abs (y - (double) s ((float) x)));
        }
        check (worst < 1e-6, "Modo A = polinomio tipo Inflator", "error max " + String (worst, 9));
    }
    for (int mode : { 0, 1 })
    {
        bool mono = true, bound = true, grows = true;
        for (float cu = -50; cu <= 50; cu += 5)
        {
            float last = -1, lastF = 0;
            for (float x = 0; x <= 1.0f; x += 0.002f)
            {
                const float y = club::displayTransfer (x, cu, 1, 1, (float) mode, 1); mono &= y >= last - 1e-5f; bound &= y <= 1.00001f; grows &= y >= x - 1e-4f; last = y;
            }
            ignoreUnused (lastF);
        }
        check (mono && bound && grows, String ("Modo ") + (mode ? "B" : "A") + ": monotona, nunca pasa de 0 dBFS y siempre infla");
    }
    {   // más nivel percibido con el mismo pico
        auto dry = noise (0.7f, 48000), wet = dry; process (wet, full);
        const double up = dB (rms (wet, 4800, 40000)) - dB (rms (dry, 4800, 40000));
        check (up > 1.0 && wet.getMagnitude (0, 48000) <= 1.0f, "Sube la densidad sin subir de 0 dBFS", "+" + String (up, 2) + " dB RMS");
    }
    {   // Level en 0 % y Mix en 0 % son transparentes
        for (int os = 0; os < 3; ++os)
        {
            club::Settings s; s.inflammation = 0; s.oversampling = os;
            auto in = sine (997, 0.8f, 24000), out = in; const int lat = process (out, s);
            double e = 0; for (int i = 4000; i < 20000; ++i) e = jmax (e, (double) std::abs (out.getSample (0, i) - in.getSample (0, i - lat)));
            check (e < (os ? 2e-3 : 1e-7), "Level 0 % transparente a " + String (1 << os) + "x", "latencia " + String (lat) + ", error " + String (dB (e), 1) + " dB");
        }
        club::Settings s = full; s.mix = 0; s.mode = 1; s.bandSplit = true; s.inputDb = 9;
        auto in = noise (0.6f, 24000), out = in; process (out, s);
        double e = 0; for (int i = 4000; i < 20000; ++i) e = jmax (e, (double) std::abs (out.getSample (0, i) - in.getSample (0, i)));
        check (e < 1e-6, "Mix 0 % = entrada original, aun con Input a +9 dB");
    }
    for (int os = 0; os < 3; ++os)
    {   // techo
        club::Settings s = full; s.inputDb = 12; s.outputDb = 12; s.ceilingDb = -3; s.oversampling = os; s.mode = os & 1; s.bandSplit = true;
        auto b = noise (1.0f, 24000); process (b, s);
        check (b.getMagnitude (0, 24000) <= Decibels::decibelsToGain (-3.0f) + 1e-5f, "Ceiling -3 dB se respeta a " + String (1 << os) + "x", String (dB (b.getMagnitude (0, 24000)), 3) + " dB");
    }
    {   // aliasing: 10 kHz -> 3.er armónico (30 kHz) se refleja en 18 kHz
        double a[3];
        for (int os = 0; os < 3; ++os) { auto s = full; s.oversampling = os; auto b = sine (10000, 0.9f, 48000); process (b, s); a[os] = dB (tone (b, 18000, 9600, 32000)); }
        check (a[1] < a[0] - 20 && a[2] < a[0] - 20, "El oversampling reduce el aliasing", String (a[0], 1) + " / " + String (a[1], 1) + " / " + String (a[2], 1) + " dB a 1x/2x/4x");
    }
    {   // carácter: A más brillante, B con 2.º armónico
        double hi[2], h2[2];
        for (int m : { 0, 1 }) { auto s = full; s.mode = m; s.oversampling = 2; auto b = sine (1500, 0.7f, 48000); process (b, s);
            const double f = tone (b, 1500, 9600, 32000); hi[m] = 0; for (int k = 3; k <= 9; k += 2) hi[m] += square (tone (b, 1500.0 * k, 9600, 32000)); hi[m] = dB (std::sqrt (hi[m]) / f); h2[m] = dB (tone (b, 3000, 9600, 32000) / f); }
        check (hi[0] > hi[1] + 2.5, "Modo A genera mas presencia (4.5-13.5 kHz) que B", String (hi[0], 1) + " vs " + String (hi[1], 1) + " dB");
        check (h2[1] > h2[0] + 20, "Modo B anade 2.o armonico", String (h2[1], 1) + " vs " + String (h2[0], 1) + " dB");
    }
    {   // band split reduce la intermodulación grave/agudo
        double im[2];
        for (int sp : { 0, 1 }) { auto s = full; s.bandSplit = sp; auto b = sine (60, 0.5f, 48000); b.addFrom (0, 0, sine (5000, 0.3f, 48000), 0, 0, 48000); process (b, s); im[sp] = dB (tone (b, 5120, 9600, 32000)); }
        check (im[1] < im[0] - 6, "Band Split reduce la intermodulacion", String (im[0], 1) + " -> " + String (im[1], 1) + " dB");
    }
    {   // sin clics: conmutar todo sobre un seno grave
        club::InflatorEngine e; club::Settings s = full; e.prepare (SR, 128, 2, s);
        auto b = sine (110, 0.5f, 96000); const float natural = maxStep (b, 0, 96000);
        for (int p = 0, n = 0; p < 96000; p += 128, ++n)
        {
            if (n % 40 == 10) s.mode ^= 1;
            if (n % 40 == 20) s.bandSplit = ! s.bandSplit;
            if (n % 40 == 30) s.bypass = ! s.bypass;
            if (n % 80 == 39) s.curve = -s.curve + 30;
            float* ch[2] { b.getWritePointer (0) + p, b.getWritePointer (1) + p }; Buf v (ch, 2, 128); e.process (v, s);
        }
        check (maxStep (b, 0, 96000) < natural * 2.6f, "A/B, Band Split, Bypass y Curve sin clics", "salto max " + String (maxStep (b, 0, 96000), 4) + " (natural " + String (natural, 4) + ")");
        auto o = sine (110, 0.5f, 96000); club::Settings q = full; e.prepare (SR, 128, 2, q);
        for (int p = 0, n = 0; p < 96000; p += 128, ++n)
        {
            if (n % 90 == 40) q.oversampling = (q.oversampling + 1) % 3;
            float* ch[2] { o.getWritePointer (0) + p, o.getWritePointer (1) + p }; Buf v (ch, 2, 128); e.process (v, q);
        }
        check (maxStep (o, 0, 96000) < natural * 2.6f, "Cambiar 1x/2x/4x sin clics", "salto max " + String (maxStep (o, 0, 96000), 4));
    }
    for (int os = 0; os < 3; ++os)
    {   // bypass exacto
        auto s = full; s.bypass = true; s.oversampling = os; s.inputDb = 6; auto in = noise (0.9f, 9000), out = in; const int lat = process (out, s, 100);
        bool same = true; for (int i = 1000; i < 9000; ++i) same &= exactlyEqual (out.getSample (1, i), in.getSample (1, i - lat));
        check (same, "Bypass identico bit a bit a " + String (1 << os) + "x");
    }
    {   // robustez
        club::Settings s = full; s.oversampling = 2; Buf b (2, 512); club::InflatorEngine e; e.prepare (SR, 64, 2, s); bool ok = true;
        for (int k = 0; k < 40; ++k) { b.clear(); if (k == 3) for (int i = 0; i < 512; ++i) b.setSample (0, i, std::numeric_limits<float>::quiet_NaN()); if (k == 6) b.setSample (1, 5, 1e30f); e.process (b, s);
            for (int i = 0; i < 512; ++i) ok &= std::isfinite (b.getSample (0, i)) && std::isfinite (b.getSample (1, i)); }
        check (ok && b.getMagnitude (0, 512) < 1e-6f, "Aguanta NaN, picos absurdos y bloques mayores de lo anunciado");
        auto big = noise (0.5f, 480000); const auto t0 = Time::getMillisecondCounterHiRes(); s.bandSplit = true; process (big, s, 512);
        const double cpu = (Time::getMillisecondCounterHiRes() - t0) / 10000.0 * 100.0;
        check (cpu < 25.0, "CPU a 4x, estereo, 48 kHz", String (cpu, 2) + " % de un nucleo");
    }
}

void testPlugin()
{
    std::cout << "\nPlugin" << std::endl;
    ClubInflatorProcessor p; p.setPlayConfigDetails (2, 2, SR, 512); p.prepareToPlay (SR, 512);
    check (p.getLatencySamples() == 0, "1x sin latencia");
    p.setFromGui (club::id::os, 2); p.prepareToPlay (SR, 512);
    check (p.getLatencySamples() > 0 && p.getLatencySamples() == p.engine.getLatencySamples(), "4x informa su latencia al host", String (p.getLatencySamples()) + " muestras");

    p.applyFactoryPreset (4); const auto name = p.presetName; const float c = p.value (club::id::curve);
    MemoryBlock state; p.getStateInformation (state);
    ClubInflatorProcessor q; q.setStateInformation (state.getData(), (int) state.getSize());
    check (q.presetName == name && approximatelyEqual (q.value (club::id::curve), c) && q.value (club::id::mode) > 0.5f, "Guarda y recupera el estado", name);
    p.undo(); check (p.value (club::id::mode) < 0.5f && p.presetName == "DEFAULT", "Undo"); p.redo(); check (p.presetName == name, "Redo");
    p.resetToDefault(); check (approximatelyEqual (p.value (club::id::level), 50.0f) && p.value (club::id::mode) > 0.5f, "Reset conserva el modo");
    auto f = File::createTempFile (".clubpreset"); p.setFromGui (club::id::input, 4.5f); const bool saved = p.saveUserPreset (f); p.setFromGui (club::id::input, 0);
    check (saved && p.loadUserPreset (f) && std::abs (p.value (club::id::input) - 4.5f) < 0.02f, "Presets de usuario"); f.deleteFile();
    for (auto* a : p.getParameters()) if (! a->isAutomatable()) check (false, "Parametro automatizable: " + a->getName (30));
}

void shots (const File& dir)
{
    dir.createDirectory();
    ClubInflatorProcessor p; p.setPlayConfigDetails (2, 2, 44100, 512); p.prepareToPlay (44100, 512); p.uiScale = 1.0f;
    auto shot = [&] (const String& name, float drive)
    {
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor()); auto* e = dynamic_cast<ClubInflatorEditor*> (ed.get());
        for (int i = 0; i < 90; ++i) { auto b = sine (220, drive * (0.7f + 0.3f * std::sin ((float) i)), 512, 44100); MidiBuffer m; p.processBlock (b, m); e->advance (0.016f); }
        auto im = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f);
        auto file = dir.getChildFile (name); file.deleteFile(); FileOutputStream o (file); PNGImageFormat().writeImageToStream (im, o);
        std::cout << "  " << file.getFullPathName() << std::endl;
    };
    shot ("modo-A.png", 0.45f);
    p.setFromGui (club::id::mode, 1); p.setFromGui (club::id::level, 100); p.setFromGui (club::id::split, 1); p.setFromGui (club::id::os, 1); p.setFromGui (club::id::curve, 30); p.setFromGui (club::id::input, 6);
    shot ("modo-B.png", 0.6f);
    p.setFromGui (club::id::mode, 0); p.setFromGui (club::id::level, 0); p.setFromGui (club::id::bypass, 1);
    shot ("modo-A-abierto-bypass.png", 0.2f);
}
} // namespace

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    testDsp(); testPlugin();
    if (argc > 1) shots (File::getCurrentWorkingDirectory().getChildFile (String (argv[1])));
    std::cout << (failures == 0 ? "\nTODO CORRECTO" : "\nFALLOS: " + String (failures)) << std::endl;
    return failures == 0 ? 0 : 1;
}
