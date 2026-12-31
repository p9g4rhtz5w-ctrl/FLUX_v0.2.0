#include "PluginProcessor.h"
#include "PluginEditor.h"

FluxProcessor::FluxProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "FLUX", layout())
{
    dataFolder = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("FLUX");
    reloadLibrary();
    for (int i = 0; i < (int) presets.size(); ++i)
        if (presets[(size_t) i].category == 2) { loadPreset (i); break; }
}

void FluxProcessor::setPatch (const flux::Patch& p)
{
    const juce::SpinLock::ScopedLockType lock (patchLock);
    pending = p;
}

void FluxProcessor::reloadLibrary()
{
    presets = flux::factoryPresets();
    for (const auto& f : dataFolder.getChildFile ("Presets").findChildFiles (juce::File::findFiles, false, "*.fluxpreset"))
        if (auto xml = juce::parseXML (f))
        {
            flux::Preset pr;
            pr.name = xml->getStringAttribute ("name");
            pr.style = "Usuario";
            pr.category = juce::jlimit (0, 9, xml->getIntAttribute ("category"));
            pr.patch = flux::patchFromString (xml->getStringAttribute ("patch"));
            pr.user = true;
            if (pr.name.isNotEmpty()) presets.push_back (pr);
        }
    favourites.clear();
    juce::StringArray lines;
    dataFolder.getChildFile ("favoritos.txt").readLines (lines);
    for (const auto& l : lines) if (l.isNotEmpty()) favourites.insert (l);
}

int FluxProcessor::currentIndex() const
{
    for (int i = 0; i < (int) presets.size(); ++i)
        if (presets[(size_t) i].name == currentName) return i;
    return -1;
}

void FluxProcessor::loadPreset (int index)
{
    if (index < 0 || index >= (int) presets.size()) return;
    const auto& pr = presets[(size_t) index];
    currentName = pr.name;
    category = pr.category;
    setPatch (pr.patch);
    // Los knobs vuelven al centro; un preset de usuario ya lleva sus ajustes dentro.
    for (auto* id : { "cutoff", "reso", "envamt", "pitch" })
    {
        auto* q = params.getParameter (id);
        q->setValueNotifyingHost (q->getDefaultValue());
    }
}

std::vector<int> FluxProcessor::presetsFor (int cat, const juce::String& search, bool onlyFav) const
{
    std::vector<int> result;
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        const auto& pr = presets[(size_t) i];
        if (cat >= 0 && pr.category != cat) continue;
        if (onlyFav && favourites.count (pr.name) == 0) continue;
        if (search.isNotEmpty() && ! pr.name.containsIgnoreCase (search) && ! pr.style.containsIgnoreCase (search)) continue;
        result.push_back (i);
    }
    return result;
}

void FluxProcessor::stepPreset (int direction)
{
    const auto list = presetsFor (category, {}, false);
    if (list.empty()) return;
    const int size = (int) list.size();
    int pos = direction > 0 ? -1 : 0;
    for (int i = 0; i < size; ++i) if (list[(size_t) i] == currentIndex()) pos = i;
    loadPreset (list[(size_t) ((pos + direction + size) % size)]);
}

bool FluxProcessor::saveUserPreset (const juce::String& rawName)
{
    const auto name = rawName.trim();
    const int base = currentIndex();
    if (name.isEmpty() || base < 0) return false;
    for (const auto& pr : presets)                       // sin nombres repetidos
        if (pr.name.equalsIgnoreCase (name)) return false;

    // El preset guardado incluye lo que se haya movido con los knobs.
    auto patch = presets[(size_t) base].patch;
    auto value = [this] (const char* id) { return params.getRawParameterValue (id)->load(); };
    patch.v[flux::cutoff] *= std::pow (2.0f, value ("cutoff"));
    patch.v[flux::reso]    = juce::jlimit (0.0f, 0.95f, patch.v[flux::reso] + value ("reso"));
    patch.v[flux::envAmt] += value ("envamt");

    juce::XmlElement xml ("FLUXPRESET");
    xml.setAttribute ("name", name);
    xml.setAttribute ("category", presets[(size_t) base].category);
    xml.setAttribute ("patch", flux::patchToString (patch));
    const auto folder = dataFolder.getChildFile ("Presets");
    if (! folder.createDirectory()) return false;
    const auto file = folder.getNonexistentChildFile (juce::File::createLegalFileName (name), ".fluxpreset");
    if (! xml.writeTo (file)) return false;
    reloadLibrary();
    currentName = name;
    setPatch (patch);
    // Pitch es una transposicion de interpretacion: no se guarda en el preset.
    for (auto* id : { "cutoff", "reso", "envamt" })
    {
        auto* q = params.getParameter (id);
        q->setValueNotifyingHost (q->getDefaultValue());
    }
    return true;
}

void FluxProcessor::toggleFavourite (const juce::String& name)
{
    if (favourites.erase (name) == 0) favourites.insert (name);
    juce::StringArray lines;
    for (const auto& f : favourites) lines.add (f);
    dataFolder.createDirectory();
    dataFolder.getChildFile ("favoritos.txt").replaceWithText (lines.joinIntoString ("\n"));
}

juce::AudioProcessorValueTreeState::ParameterLayout FluxProcessor::layout()
{
    using P = juce::AudioParameterFloat;
    return { std::make_unique<P> (juce::ParameterID { "volume", 1 }, "Volume",
                                  juce::NormalisableRange<float> (0.0f, 1.0f), 0.8f),
             std::make_unique<P> (juce::ParameterID { "pan", 1 }, "Pan",
                                  juce::NormalisableRange<float> (-1.0f, 1.0f), 0.0f),
             std::make_unique<P> (juce::ParameterID { "cutoff", 1 }, "Cutoff",
                                  juce::NormalisableRange<float> (-4.0f, 4.0f), 0.0f),
             std::make_unique<P> (juce::ParameterID { "reso", 1 }, "Resonance",
                                  juce::NormalisableRange<float> (-0.9f, 0.9f), 0.0f),
             std::make_unique<P> (juce::ParameterID { "envamt", 1 }, "Filter Env",
                                  juce::NormalisableRange<float> (-4.0f, 4.0f), 0.0f),
             std::make_unique<P> (juce::ParameterID { "pitch", 1 }, "Pitch",
                                  juce::NormalisableRange<float> (-12.0f, 12.0f, 1.0f), 0.0f) };
}

bool FluxProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void FluxProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate (sr);
    synth.allNotesOff (0, false);
    keyboardState.reset();
    load.reset (sr, samplesPerBlock);
    gainL.reset (sr, 0.02);
    gainR.reset (sr, 0.02);
    sustainSent = false;
    arp.reset();
}

void FluxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    juce::AudioProcessLoadMeasurer::ScopedTimer timer (load, buffer.getNumSamples());
    const int n = buffer.getNumSamples();
    buffer.clear();

    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    if (const bool s = sustain.load(); s != sustainSent)
    {
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, s ? 127 : 0), 0);
        sustainSent = s;
    }

    synth.setPolyphony (polyphony.load());
    {
        const juce::SpinLock::ScopedTryLockType lock (patchLock);
        if (lock.isLocked()) synth.setPatch (pending);
    }
    auto value = [this] (const char* id) { return params.getRawParameterValue (id)->load(); };
    synth.live = { value ("cutoff"), value ("reso"), value ("envamt"), value ("pitch") };

    const float beats = synth.patch[flux::arpBeats];
    const bool arpOn = beats > 0.0f;
    if (arpOn != arpWasOn)
    {
        synth.allNotesOff (0, true);
        arp.reset();
        arpWasOn = arpOn;
    }
    if (arpOn)
    {
        double bpm = 120.0;
        if (auto* head = getPlayHead())
            if (const auto pos = head->getPosition())
                if (const auto t = pos->getBpm()) bpm = juce::jlimit (30.0, 300.0, *t);
        arp.process (midi, n, getSampleRate() * 60.0 / bpm * beats,
                     (int) synth.patch[flux::arpMode], (int) synth.patch[flux::arpOct]);
    }
    synth.renderNextBlock (buffer, midi, 0, n);
    voiceCount = synth.activeVoices();

    const float vol = params.getRawParameterValue ("volume")->load();
    const float pan = params.getRawParameterValue ("pan")->load();
    gainL.setTargetValue (vol * juce::jmin (1.0f, 1.0f - pan));
    gainR.setTargetValue (vol * juce::jmin (1.0f, 1.0f + pan));

    if (buffer.getNumChannels() > 1)
    {
        for (int i = 0; i < n; ++i)
        {
            buffer.getWritePointer (0)[i] *= gainL.getNextValue();
            buffer.getWritePointer (1)[i] *= gainR.getNextValue();
        }
    }
    else
        buffer.applyGain (vol);

    // Limitador suave: por debajo de 0.8 no toca la senal.
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (auto* d = buffer.getWritePointer (ch), *e = d + n; d != e; ++d)
            if (std::abs (*d) > 0.8f)
                *d = std::copysign (0.8f + 0.19f * std::tanh ((std::abs (*d) - 0.8f) / 0.19f), *d);

    peakL = buffer.getMagnitude (0, 0, n);
    peakR = buffer.getMagnitude (buffer.getNumChannels() > 1 ? 1 : 0, 0, n);
    scope.push (buffer.getReadPointer (0), n);
}

void FluxProcessor::getStateInformation (juce::MemoryBlock& data)
{
    auto state = params.copyState();
    state.setProperty ("category", category.load(), nullptr);
    state.setProperty ("tab", tab.load(), nullptr);
    state.setProperty ("polyphony", polyphony.load(), nullptr);
    state.setProperty ("velocity", velocity.load(), nullptr);
    state.setProperty ("octave", octave.load(), nullptr);
    state.setProperty ("chord", chord.load(), nullptr);
    state.setProperty ("preset", currentName, nullptr);
    {
        const juce::SpinLock::ScopedLockType lock (patchLock);
        state.setProperty ("patch", flux::patchToString (pending), nullptr);
    }
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, data);
}

void FluxProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (params.state.getType())) return;
    const auto state = juce::ValueTree::fromXml (*xml);
    category  = juce::jlimit (0, 9, (int) state.getProperty ("category", 0));
    tab       = juce::jlimit (0, 4, (int) state.getProperty ("tab", 0));
    polyphony = juce::jlimit (1, 32, (int) state.getProperty ("polyphony", 16));
    velocity  = juce::jlimit (1, 100, (int) state.getProperty ("velocity", 100));
    octave    = juce::jlimit (-2, 2, (int) state.getProperty ("octave", 0));
    chord     = (bool) state.getProperty ("chord", false);
    params.replaceState (state);
    currentName = state.getProperty ("preset", currentName).toString();
    if (state.hasProperty ("patch")) setPatch (flux::patchFromString (state["patch"].toString()));
}

juce::AudioProcessorEditor* FluxProcessor::createEditor() { return new FluxEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()  { return new FluxProcessor(); }
