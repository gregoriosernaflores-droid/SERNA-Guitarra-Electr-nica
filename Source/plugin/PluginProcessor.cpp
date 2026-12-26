#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

SernaProcessor::SernaProcessor()
    : AudioProcessor(BusesProperties().withOutput("Salida", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "SERNA", createLayout()) {}

APVTS::ParameterLayout SernaProcessor::createLayout()
{
    APVTS::ParameterLayout layout;
    auto addFloat = [&](const char* id, const char* name, float lo, float hi, float def, const char* unit) {
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { id, 1 }, U(name),
            juce::NormalisableRange<float>(lo, hi, 0.1f), def,
            juce::AudioParameterFloatAttributes().withLabel(unit)));
    };
    auto addChoice = [&](const char* id, const char* name, const juce::StringArray& list, int def) {
        layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { id, 1 }, U(name), list, def));
    };
    auto addBool = [&](const char* id, const char* name, bool def) {
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { id, 1 }, U(name), def));
    };

    juce::StringArray patterns, styles, keys;
    for (const auto& p : serna::strumPatterns) patterns.add(U(p.name));
    for (const auto& s : serna::leadStyles) styles.add(U(s.name));
    for (auto* k : { "Auto", "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" }) keys.add(k);

    addChoice("mode", "Modo", { "Solo Rasgueo", "Solo Punteo", "Rasgueo + Punteo", "Manual" }, 2);
    addChoice("pattern", "Patrón de rasgueo", patterns, 0);
    addChoice("style", "Estilo de punteo", styles, 0);
    addChoice("key", "Tonalidad", keys, 0);
    addBool("minor", "Tonalidad menor", true);
    addBool("hold", "Mantener acorde", false);
    addBool("sync", "Sincronizar con DAW", true);
    addFloat("bpm", "BPM", 60, 180, 96, "BPM");
    addFloat("speed", "Velocidad de rasgueo", 25, 200, 100, "%");
    addFloat("intensity", "Intensidad", 0, 100, 85, "%");
    addFloat("brightness", "Brillo", 0, 100, 70, "%");
    addFloat("tuning", "Afinación", -12, 12, 0, "st");
    addFloat("tone", "Tono", -12, 12, 0, "dB");
    addFloat("sustain", "Sustain", 0, 100, 70, "%");
    addFloat("leadvel", "Velocidad de punteo", 20, 100, 100, "%");
    addFloat("strumvol", "Volumen rasgueo", -36, 6, -1, "dB");
    addFloat("leadvol", "Volumen punteo", -36, 6, -1, "dB");
    addFloat("master", "Volumen general", -36, 12, 0, "dB");
    addFloat("reverb", "Reverb", 0, 100, 25, "%");
    addFloat("delay", "Delay", 0, 100, 20, "%");
    addFloat("chorus", "Chorus", 0, 100, 30, "%");
    addFloat("drive", "Distorsión", 0, 100, 10, "%");
    addFloat("vibrato", "Vibrato", 0, 100, 25, "%");
    addFloat("bass", "Graves", -12, 12, 0, "dB");
    addFloat("mid", "Medios", -12, 12, 0, "dB");
    return layout;
}

void SernaProcessor::prepareToPlay(double sampleRate, int)
{
    engine.prepare(sampleRate);
    reverb.setSampleRate(sampleRate);
    reverb.reset();
    if (sampleFolder.isNotEmpty()) loadSampleFolder(juce::File(sampleFolder));
}

bool SernaProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SernaProcessor::updateParams()
{
    auto& p = engine.params;
    auto gain = [](float db) { return juce::Decibels::decibelsToGain(db); };
    p.mode = (serna::Mode)(int)value("mode");
    p.pattern = (int)value("pattern");
    p.style = (int)value("style");
    p.key = (int)value("key");
    p.minorKey = value("minor") > 0.5f;
    p.hold = value("hold") > 0.5f;
    p.strumSpeed = value("speed") / 100.0f;
    p.intensity = value("intensity") / 100.0f;
    p.brightness = value("brightness") / 100.0f;
    p.tuning = value("tuning");
    p.trebleDb = value("tone");
    p.sustain = value("sustain") / 100.0f;
    p.leadVelocity = value("leadvel") / 100.0f;
    p.strumGain = gain(value("strumvol"));
    p.leadGain = gain(value("leadvol"));
    p.masterGain = gain(value("master"));
    p.delay = value("delay") / 100.0f;
    p.chorus = value("chorus") / 100.0f;
    p.drive = value("drive") / 100.0f;
    p.vibrato = value("vibrato") / 100.0f;
    p.bassDb = value("bass");
    p.midDb = value("mid");
    p.bpm = value("bpm");
}

void SernaProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    buffer.clear();
    keyboard.processNextMidiBuffer(midi, 0, total, true);
    updateParams();

    bool playing = false;
    if (value("sync") > 0.5f)
        if (auto* head = getPlayHead())
            if (auto pos = head->getPosition()) {
                if (auto bpm = pos->getBpm()) engine.params.bpm = *bpm;
                if (auto ppq = pos->getPpqPosition(); ppq && pos->getIsPlaying()) {
                    playing = true;
                    engine.syncTo(*ppq);
                }
            }
    shownBpm = engine.params.bpm;

    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getWritePointer(1);
    int done = 0;
    auto renderTo = [&](int end) {
        if (end > done) engine.render(left + done, right + done, end - done, playing);
        done = juce::jmax(done, end);
    };

    for (const auto metadata : midi) {
        renderTo(juce::jlimit(0, total, metadata.samplePosition));
        const auto m = metadata.getMessage();
        if (m.isNoteOn()) engine.noteOn(m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) engine.noteOff(m.getNoteNumber());
        else if (m.isSustainPedalOn()) engine.sustainPedal(true);
        else if (m.isSustainPedalOff()) engine.sustainPedal(false);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
        else if (m.isPitchWheel()) engine.pitchBend((float)(m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f);
        else if (m.isControllerOfType(1)) engine.modWheel((float)m.getControllerValue() / 127.0f);
    }
    renderTo(total);
    midi.clear();

    juce::Reverb::Parameters rp;
    const float amount = value("reverb") / 100.0f;
    rp.roomSize = 0.6f;
    rp.damping = 0.4f;
    rp.wetLevel = amount * 0.4f;
    rp.dryLevel = 0.5f;          // juce::Reverb multiplica la senal seca por 2
    rp.width = 1.0f;
    reverb.setParameters(rp);
    reverb.processStereo(left, right, total);

    peakLeft = buffer.getMagnitude(0, 0, total);
    peakRight = buffer.getMagnitude(1, 0, total);
}

bool SernaProcessor::loadSampleFolder(const juce::File& folder)
{
    if (!folder.isDirectory()) return false;
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    auto set = std::make_shared<serna::SampleSet>();

    for (const auto& file : folder.findChildFiles(juce::File::findFiles, false, "*.wav")) {
        const auto digits = file.getFileName().initialSectionContainingOnly("0123456789");
        const int root = digits.getIntValue();
        if (digits.isEmpty() || root < 24 || root > 100) continue;
        std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
        if (reader == nullptr || reader->sampleRate <= 0) continue;
        const int length = (int)juce::jmin<juce::int64>(reader->lengthInSamples, (juce::int64)(reader->sampleRate * 8));
        juce::AudioBuffer<float> data(1, length);
        reader->read(&data, 0, length, 0, true, false);
        set->push_back({ root, reader->sampleRate,
                         std::vector<float>(data.getReadPointer(0), data.getReadPointer(0) + length) });
    }
    if (set->empty()) return false;

    suspendProcessing(true);
    {
        const juce::ScopedLock lock(getCallbackLock());
        engine.setSamples(set);
        sampleFolder = folder.getFullPathName();
    }
    suspendProcessing(false);
    return true;
}

namespace {
struct Factory { const char* name; int mode, pattern, style; float bpm, drive, chorus, delay, reverb; };
const Factory factory[] = {
    { "Cumbia Sureña",       2, 0, 0, 96,  10, 30, 20, 25 },
    { "Sureña Tradicional",  2, 2, 4, 92,  5,  20, 10, 20 },
    { "Sureña Moderna",      2, 3, 5, 100, 25, 40, 30, 25 },
    { "Baile Rápido",        2, 1, 3, 108, 15, 30, 20, 18 },
    { "Punteo Romántico",    1, 0, 2, 88,  5,  35, 40, 40 },
    { "Manual (teclado)",    3, 0, 0, 96,  10, 25, 20, 25 },
};
}

int SernaProcessor::getNumPrograms() { return (int)std::size(factory); }
const juce::String SernaProcessor::getProgramName(int i) { return juce::isPositiveAndBelow(i, getNumPrograms()) ? U(factory[i].name) : juce::String(); }

void SernaProcessor::setCurrentProgram(int index)
{
    if (!juce::isPositiveAndBelow(index, getNumPrograms())) return;
    program = index;
    const auto& f = factory[index];
    auto set = [this](const char* id, float v) {
        if (auto* p = apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v));
    };
    set("mode", (float)f.mode);  set("pattern", (float)f.pattern);  set("style", (float)f.style);
    set("bpm", f.bpm);           set("drive", f.drive);             set("chorus", f.chorus);
    set("delay", f.delay);       set("reverb", f.reverb);
}

void SernaProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    auto state = apvts.copyState();
    state.setProperty("samples", sampleFolder, nullptr);
    state.setProperty("program", program, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, destination);
}

void SernaProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType())) {
            auto state = juce::ValueTree::fromXml(*xml);
            sampleFolder = state.getProperty("samples").toString();
            program = state.getProperty("program", 0);
            apvts.replaceState(state);
            if (sampleFolder.isNotEmpty() && getSampleRate() > 0) loadSampleFolder(juce::File(sampleFolder));
        }
}

juce::AudioProcessorEditor* SernaProcessor::createEditor() { return new SernaEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SernaProcessor(); }
