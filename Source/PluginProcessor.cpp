#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;
namespace
{
constexpr const char* ids[] = { club::id::level, club::id::mode, club::id::input, club::id::output, club::id::ceiling,
                                club::id::curve, club::id::mix, club::id::split, club::id::bypass, club::id::os };

AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using P = AudioParameterFloat;
    auto dbText  = [] (float v, int) { if (std::abs (v) < 0.05f) v = 0.0f; return (v > 0 ? "+" : "") + String (v, 1); };
    auto intText = [] (float v, int) { return String (roundToInt (v)); };
    auto signTxt = [] (float v, int) { const int i = roundToInt (v); return (i > 0 ? "+" : "") + String (i); };
    auto parse   = [] (const String& s) { return s.replaceCharacter (',', '.').retainCharacters ("0123456789.-").getFloatValue(); };
    auto attr = [parse] (const char* label, auto toText)
    { return AudioParameterFloatAttributes().withLabel (label).withStringFromValueFunction (toText).withValueFromStringFunction (parse); };
    auto pid = [] (const char* s) { return ParameterID { s, 1 }; };

    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<P> (pid (club::id::level),   "Level of Inflammation", NormalisableRange<float> (0, 100, 0.1f), 50.0f, attr ("%", intText)));
    l.add (std::make_unique<AudioParameterChoice> (pid (club::id::mode), "Mode", StringArray { "A", "B" }, 0));
    l.add (std::make_unique<P> (pid (club::id::input),   "Input",        NormalisableRange<float> (-12, 12, 0.01f), 0.0f, attr ("dB", dbText)));
    l.add (std::make_unique<P> (pid (club::id::output),  "Output",       NormalisableRange<float> (-12, 12, 0.01f), 0.0f, attr ("dB", dbText)));
    l.add (std::make_unique<P> (pid (club::id::ceiling), "Ceiling",      NormalisableRange<float> (-12,  0, 0.01f), 0.0f, attr ("dB", dbText)));
    l.add (std::make_unique<P> (pid (club::id::curve),   "Curve",        NormalisableRange<float> (-50, 50, 0.1f),  0.0f, attr ("", signTxt)));
    l.add (std::make_unique<P> (pid (club::id::mix),     "Effect / Mix", NormalisableRange<float> (0, 100, 0.1f), 100.0f, attr ("%", intText)));
    l.add (std::make_unique<AudioParameterBool> (pid (club::id::split),  "Band Split", false));
    l.add (std::make_unique<AudioParameterBool> (pid (club::id::bypass), "Bypass", false));
    l.add (std::make_unique<AudioParameterChoice> (pid (club::id::os), "Oversampling", StringArray { "1x", "2x", "4x" }, 0));
    return l;
}
} // namespace

ClubInflatorProcessor::ClubInflatorProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "CLUBINFLATOR", createLayout())
{
    for (size_t i = 0; i < raw.size(); ++i) raw[i] = apvts.getRawParameterValue (ids[i]);
    startTimerHz (20);
}

ClubInflatorProcessor::~ClubInflatorProcessor() { stopTimer(); }

club::Settings ClubInflatorProcessor::readSettings() const noexcept
{
    auto v = [this] (size_t i) { return raw[i]->load (std::memory_order_relaxed); };
    club::Settings s;
    s.inflammation = v (0);  s.mode = roundToInt (v (1));  s.inputDb = v (2);  s.outputDb = v (3);  s.ceilingDb = v (4);
    s.curve = v (5);  s.mix = v (6);  s.bandSplit = v (7) > 0.5f;  s.bypass = v (8) > 0.5f;  s.oversampling = roundToInt (v (9));
    return s;
}

bool ClubInflatorProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto& out = l.getMainOutputChannelSet();
    return (out == AudioChannelSet::mono() || out == AudioChannelSet::stereo()) && out == l.getMainInputChannelSet();
}

void ClubInflatorProcessor::prepareToPlay (double rate, int block)
{
    engine.prepare (rate, block, getTotalNumOutputChannels(), readSettings());
    setLatencySamples (engine.getLatencySamples());
}

void ClubInflatorProcessor::timerCallback()
{
    // El cambio 1x/2x/4x altera la latencia: se avisa al host desde el hilo de mensajes.
    if (getSampleRate() > 0.0 && engine.getLatencySamples() != getLatencySamples())
        setLatencySamples (engine.getLatencySamples());
}

void ClubInflatorProcessor::run (AudioBuffer<float>& b, bool forceBypass) noexcept
{
    ScopedNoDenormals noDenormals;
    if (b.getNumChannels() == 0 || b.getNumSamples() == 0) return;
    auto s = readSettings();
    s.bypass = s.bypass || forceBypass;
    engine.process (b, s);
}

void ClubInflatorProcessor::processBlock (AudioBuffer<float>& b, MidiBuffer&)         { run (b, false); }
void ClubInflatorProcessor::processBlockBypassed (AudioBuffer<float>& b, MidiBuffer&) { run (b, true); }

//==============================================================================
void ClubInflatorProcessor::getStateInformation (MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", presetName, nullptr);
    state.setProperty ("uiScale", uiScale, nullptr);
    state.setProperty ("curveInFront", curveInFront, nullptr);
    state.setProperty ("animate", animateSandwich, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void ClubInflatorProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size); xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        auto state = ValueTree::fromXml (*xml);
        presetName      = state.getProperty ("presetName", "DEFAULT").toString();
        uiScale         = jlimit (0.4f, 2.0f, (float) state.getProperty ("uiScale", 0.7f));
        curveInFront    = state.getProperty ("curveInFront", false);
        animateSandwich = state.getProperty ("animate", true);
        apvts.replaceState (state);
    }
}

//==============================================================================
void ClubInflatorProcessor::setFromGui (const char* paramId, float plain)
{
    if (auto* p = apvts.getParameter (paramId))
    {
        const float n = p->convertTo0to1 (plain);
        if (approximatelyEqual (n, p->getValue())) return;
        p->beginChangeGesture();
        p->setValueNotifyingHost (n);
        p->endChangeGesture();
    }
}

ClubInflatorProcessor::Snapshot ClubInflatorProcessor::takeSnapshot() const
{
    Snapshot s { {}, presetName };
    for (auto* i : ids) s.values.push_back (value (i));
    return s;
}

void ClubInflatorProcessor::restore (const Snapshot& s)
{
    for (size_t i = 0; i < s.values.size(); ++i) setFromGui (ids[i], s.values[i]);
    presetName = s.name;
}

void ClubInflatorProcessor::rememberForUndo()
{
    auto s = takeSnapshot();
    redoStack.clear();
    if (! undoStack.empty() && undoStack.back().values == s.values) return;
    undoStack.push_back (std::move (s));
    if (undoStack.size() > 100) undoStack.erase (undoStack.begin());
}

void ClubInflatorProcessor::undo()
{
    const auto now = takeSnapshot();
    while (! undoStack.empty() && undoStack.back().values == now.values) undoStack.pop_back();   // gestos sin cambio
    if (undoStack.empty()) return;
    redoStack.push_back (now);
    const auto s = undoStack.back(); undoStack.pop_back();
    restore (s);
}

void ClubInflatorProcessor::redo()
{
    if (redoStack.empty()) return;
    undoStack.push_back (takeSnapshot());
    const auto s = redoStack.back(); redoStack.pop_back();
    restore (s);
}

void ClubInflatorProcessor::applySettings (const club::Settings& s)
{
    const float v[] = { s.inflammation, (float) s.mode, s.inputDb, s.outputDb, s.ceilingDb, s.curve, s.mix,
                        s.bandSplit ? 1.0f : 0.0f, 0.0f, (float) s.oversampling };
    for (size_t i = 0; i < std::size (v); ++i)
        if (ids[i] != club::id::bypass) setFromGui (ids[i], v[i]);
}

void ClubInflatorProcessor::applyFactoryPreset (int index)
{
    const auto& all = club::factoryPresets();
    if (! isPositiveAndBelow (index, (int) all.size())) return;
    rememberForUndo();
    applySettings (all[(size_t) index].s);
    presetName = all[(size_t) index].name;
}

void ClubInflatorProcessor::resetToDefault()
{
    rememberForUndo();
    auto s = club::factoryPresets().front().s;
    s.mode = readSettings().mode;                 // el modo A/B se conserva
    applySettings (s);
    presetName = "DEFAULT";
}

bool ClubInflatorProcessor::saveUserPreset (const File& f)
{
    XmlElement xml ("CLUBPRESET");
    for (auto* i : ids)
        if (i != club::id::bypass) xml.setAttribute (i, (double) value (i));
    if (! f.getParentDirectory().createDirectory() || ! xml.writeTo (f)) return false;
    presetName = f.getFileNameWithoutExtension();
    return true;
}

bool ClubInflatorProcessor::loadUserPreset (const File& f)
{
    auto xml = parseXML (f);
    if (xml == nullptr || ! xml->hasTagName ("CLUBPRESET")) return false;
    rememberForUndo();
    for (auto* i : ids)
        if (i != club::id::bypass && xml->hasAttribute (i)) setFromGui (i, (float) xml->getDoubleAttribute (i));
    presetName = f.getFileNameWithoutExtension();
    return true;
}

AudioProcessorEditor* ClubInflatorProcessor::createEditor()   { return new ClubInflatorEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter()            { return new ClubInflatorProcessor(); }
