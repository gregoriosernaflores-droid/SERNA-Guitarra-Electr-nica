#include "PluginEditor.h"
#include "BinaryData.h"

namespace {
const juce::Colour blue(0xff1e90ff), violet(0xff8a2be2), dark(0xff0c0c1c), chrome(0xffb8c0d0);
}

SernaLook::SernaLook()
{
    setColour(juce::ComboBox::backgroundColourId, dark);
    setColour(juce::ComboBox::outlineColourId, violet);
    setColour(juce::PopupMenu::backgroundColourId, dark);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, violet);
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1b1b2b));
    setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff1565e0));
    setColour(juce::Slider::textBoxBackgroundColourId, dark);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff33334d));
    setColour(juce::Slider::trackColourId, blue);
}

void SernaLook::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float position,
                                 float startAngle, float endAngle, juce::Slider&)
{
    const auto area = juce::Rectangle<int>(x, y, w, h).toFloat();
    const float radius = juce::jmin(area.getWidth(), area.getHeight()) * 0.5f - 4.0f;
    const auto c = area.getCentre();
    const float angle = startAngle + position * (endAngle - startAngle);

    juce::Path arc;
    arc.addCentredArc(c.x, c.y, radius, radius, 0, startAngle, angle, true);
    g.setColour(blue);
    g.strokePath(arc, juce::PathStrokeType(4.0f));

    const float r = radius - 6.0f;
    g.setGradientFill(juce::ColourGradient(chrome, c.x, c.y - r, juce::Colour(0xff08080c), c.x, c.y + r * 0.4f, false));
    g.fillEllipse(c.x - r, c.y - r, r * 2, r * 2);
    g.setColour(juce::Colour(0xff15151f));
    g.fillEllipse(c.x - r * 0.78f, c.y - r * 0.78f, r * 1.56f, r * 1.56f);
    g.setColour(juce::Colours::white);
    g.drawLine({ c.getPointOnCircumference(r * 0.35f, angle), c.getPointOnCircumference(r * 0.75f, angle) }, 3.0f);
}

void SernaLook::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&, bool over, bool down)
{
    const auto area = button.getLocalBounds().toFloat().reduced(2.0f);
    auto base = button.findColour(button.getToggleState() ? juce::TextButton::buttonOnColourId
                                                          : juce::TextButton::buttonColourId);
    if (over || down) base = base.brighter(0.2f);
    g.setGradientFill(juce::ColourGradient(base.brighter(0.25f), 0, area.getY(), base.darker(0.3f), 0, area.getBottom(), false));
    g.fillRoundedRectangle(area, 7.0f);
    g.setColour(button.getToggleState() ? blue.brighter(0.6f) : juce::Colour(0xff4a4a66));
    g.drawRoundedRectangle(area, 7.0f, button.getToggleState() ? 2.5f : 1.0f);
}

SernaPanel::SernaPanel(SernaProcessor& p)
    : processor(p), piano(p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    art = juce::ImageCache::getFromMemory(BinaryData::arte_png, BinaryData::arte_pngSize);
    setSize(1672, 941);

    for (int i = 0; i < processor.getNumPrograms(); ++i) presets.addItem(processor.getProgramName(i), i + 1);
    presets.setSelectedId(processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presets.onChange = [this] { processor.setCurrentProgram(presets.getSelectedId() - 1); };
    presets.setBounds(30, 30, 300, 48);
    addAndMakeVisible(presets);

    bpm.setSliderStyle(juce::Slider::LinearBar);
    bpm.setBounds(355, 30, 152, 48);
    addAndMakeVisible(bpm);
    sliderLinks.push_back(std::make_unique<SliderLink>(processor.apvts, "bpm", bpm));
    addToggle("sync", "Sync DAW", { 30, 84, 150, 28 });
    addCombo("key", { 1290, 36, 100, 40 });
    addToggle("minor", "Menor", { 1394, 36, 82, 40 });
    addToggle("hold", "Mantener", { 1480, 36, 100, 40 });
    menu.setButtonText(U("Menú"));
    menu.onClick = [this] { showMenu(); };
    menu.setBounds(1584, 36, 74, 40);
    addAndMakeVisible(menu);

    // Rasgueo
    addCombo("pattern", { 40, 200, 350, 42 });
    addKnob("speed", "Velocidad", 76, 258, 100);
    addKnob("intensity", "Intensidad", 196, 258, 100);
    addKnob("brightness", "Brillo", 316, 258, 100);
    addKnob("tuning", "Afinación", 436, 258, 100);
    const char* variations[] = { "Normal", "Acentuado", "Trémolo", "Corto", "Largo", "Doble", "Arpegio", "Rápido", "Punteado" };
    const int patternIndex[] = { 4, 5, 9, 6, 7, 8, 10, 12, 11 };
    for (int i = 0; i < 9; ++i)
        addChoice("pattern", patternIndex[i], variations[i], { 30 + (i % 3) * 137, 482 + (i / 3) * 46, 132, 42 });

    // Punteo
    addCombo("style", { 1378, 200, 252, 42 });
    addKnob("tone", "Tono", 1335, 258, 100);
    addKnob("sustain", "Sustain", 1462, 258, 100);
    addKnob("leadvel", "Velocidad", 1590, 258, 100);
    const char* styleNames[] = { "Melódico", "Rítmico", "Suave", "Bailable", "Tradicional", "Moderno" };
    for (int i = 0; i < 6; ++i)
        addChoice("style", i, styleNames[i], { 1248 + (i % 3) * 137, 490 + (i / 3) * 58, 132, 50 });

    // Mezcla, efectos, modo y volumen
    addKnob("master", "Vol. general", 108, 678, 90);
    addKnob("strumvol", "Rasgueo", 236, 678, 90);
    addKnob("leadvol", "Punteo", 364, 678, 90);
    addKnob("vibrato", "Vibrato", 492, 678, 90);
    const char* fxIds[] = { "reverb", "delay", "chorus", "drive", "bass", "mid" };
    const char* fxNames[] = { "Reverb", "Delay", "Chorus", "Distorsión", "Graves", "Medios" };
    for (int i = 0; i < 6; ++i) addKnob(fxIds[i], fxNames[i], 600 + i * 70, 684, 68);
    addChoice("mode", 2, "Rasgueo + Punteo", { 990, 680, 200, 56 });
    addChoice("mode", 1, "Solo Punteo", { 1196, 680, 200, 56 });
    addChoice("mode", 0, "Solo Rasgueo", { 990, 740, 200, 56 });
    addChoice("mode", 3, "Manual", { 1196, 740, 200, 56 });
    addKnob("master", "Volumen", 1580, 672, 100);

    piano.setAvailableRange(36, 96);
    piano.setLowestVisibleKey(36);
    piano.setScrollButtonsVisible(false);
    piano.setKeyWidth(1632.0f / 36.0f);
    piano.setBounds(20, 812, 1632, 100);
    addAndMakeVisible(piano);
    startTimerHz(30);
}

SernaPanel::~SernaPanel() { stopTimer(); }

void SernaPanel::addKnob(const char* id, const char* text, int centreX, int top, int size)
{
    auto* k = knobs.add(new juce::Slider(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow));
    k->setTextBoxStyle(juce::Slider::TextBoxBelow, false, juce::jmin(size, 90), 22);
    k->setBounds(centreX - size / 2, top, size, size);
    addAndMakeVisible(k);
    sliderLinks.push_back(std::make_unique<SliderLink>(processor.apvts, id, *k));
    const auto unit = processor.apvts.getParameter(id)->getLabel();
    k->textFromValueFunction = [unit](double v) {
        return juce::String(v, unit == "%" ? 0 : 1) + " " + unit;
    };
    k->updateText();

    auto* l = labels.add(new juce::Label({}, U(text)));
    l->setJustificationType(juce::Justification::centred);
    l->setFont(juce::Font(juce::FontOptions(size < 80 ? 14.0f : 17.0f, juce::Font::bold)));
    l->setBounds(centreX - size / 2 - 10, top + size - 2, size + 20, 22);
    addAndMakeVisible(l);
}

void SernaPanel::addCombo(const char* id, juce::Rectangle<int> area)
{
    auto* box = combos.add(new juce::ComboBox());
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(processor.apvts.getParameter(id)))
        box->addItemList(choice->choices, 1);
    box->setBounds(area);
    addAndMakeVisible(box);
    comboLinks.push_back(std::make_unique<ComboLink>(processor.apvts, id, *box));
}

void SernaPanel::addToggle(const char* id, const char* text, juce::Rectangle<int> area)
{
    auto* b = buttons.add(new juce::TextButton(U(text)));
    b->setClickingTogglesState(true);
    b->setBounds(area);
    addAndMakeVisible(b);
    buttonLinks.push_back(std::make_unique<ButtonLink>(processor.apvts, id, *b));
}

void SernaPanel::addChoice(const char* id, int index, const char* text, juce::Rectangle<int> area)
{
    auto* b = buttons.add(new juce::TextButton(U(text)));
    b->setBounds(area);
    addAndMakeVisible(b);
    auto link = std::make_unique<juce::ParameterAttachment>(*processor.apvts.getParameter(id),
        [b, index](float v) { b->setToggleState(juce::roundToInt(v) == index, juce::dontSendNotification); });
    auto* raw = link.get();
    b->onClick = [raw, index] { raw->setValueAsCompleteGesture((float)index); };
    link->sendInitialUpdate();
    choiceLinks.push_back(std::move(link));
}

void SernaPanel::showMenu()
{
    juce::PopupMenu m;
    m.addItem(1, "Guardar preset...");
    m.addItem(2, "Cargar preset...");
    m.addItem(3, "Cargar carpeta de muestras WAV...");
    m.addSeparator();
    m.addItem(4, "SERNA Guitarra Electronica 1.0", false);
    juce::Component::SafePointer<SernaPanel> safe(this);

    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(menu), [safe](int result) {
        if (safe == nullptr || result < 1 || result > 3) return;
        const int flags = result == 1 ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                        : result == 2 ? juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                      : juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories;
        safe->chooser = std::make_unique<juce::FileChooser>("SERNA",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), result == 3 ? "" : "*.serna");
        safe->chooser->launchAsync(flags, [safe, result](const juce::FileChooser& fc) {
            const auto file = fc.getResult();
            if (safe == nullptr || file == juce::File()) return;
            if (result == 1) {
                juce::MemoryBlock block;
                safe->processor.getStateInformation(block);
                file.withFileExtension("serna").replaceWithData(block.getData(), block.getSize());
            } else if (result == 2) {
                juce::MemoryBlock block;
                if (file.loadFileAsData(block)) safe->processor.setStateInformation(block.getData(), (int)block.getSize());
            } else if (!safe->processor.loadSampleFolder(file)) {
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "SERNA",
                    "No se encontraron archivos WAV con nombre de nota MIDI (ejemplo: 40.wav).");
            }
        });
    });
}

void SernaPanel::timerCallback()
{
    meterL = juce::jmax(processor.peakLeft.load(), meterL * 0.85f);
    meterR = juce::jmax(processor.peakRight.load(), meterR * 0.85f);
    repaint(1430, 660, 70, 140);
    bpm.setTooltip(juce::String(processor.shownBpm.load(), 1) + " BPM");
    repaint(190, 84, 200, 28);
}

void SernaPanel::paint(juce::Graphics& g)
{
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff05050f), 0, 0, juce::Colour(0xff17103a), 836, 941, false));
    g.fillAll();
    if (art.isValid()) g.drawImage(art, juce::Rectangle<float>(500, 0, 762, 632));

    auto panel = [&g](juce::Rectangle<int> r, const char* title) {
        g.setColour(dark.withAlpha(0.9f));
        g.fillRoundedRectangle(r.toFloat(), 14.0f);
        g.setGradientFill(juce::ColourGradient(violet, (float)r.getX(), (float)r.getY(), blue, (float)r.getRight(), (float)r.getBottom(), false));
        g.drawRoundedRectangle(r.toFloat(), 14.0f, 2.5f);
        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
        g.drawText(U(title), r.withHeight(34), juce::Justification::centred);
    };
    panel({ 15, 116, 485, 308 }, "RASGUEO");
    panel({ 15, 438, 430, 188 }, "Variaciones");
    panel({ 1270, 116, 390, 308 }, "PUNTEO");
    panel({ 1240, 444, 420, 170 }, "Estilos de punteo");
    panel({ 15, 640, 540, 164 }, "MEZCLA");
    panel({ 562, 640, 415, 164 }, "EFECTOS");
    panel({ 983, 640, 425, 164 }, "MODO DE TRABAJO");
    panel({ 1416, 640, 244, 164 }, "");

    g.setColour(chrome);
    g.setFont(juce::Font(juce::FontOptions(17.0f)));
    g.drawText("Tipo de rasgueo", 40, 168, 300, 26, juce::Justification::centredLeft);
    g.drawText("Tipo de punteo", 1378, 168, 250, 26, juce::Justification::centredLeft);
    g.drawText("Tempo: " + juce::String(processor.shownBpm.load(), 1) + " BPM", 190, 84, 200, 28, juce::Justification::centredLeft);

    const float levels[] = { meterL, meterR };
    for (int ch = 0; ch < 2; ++ch) {
        const float db = juce::Decibels::gainToDecibels(levels[ch], -48.0f);
        const int lit = juce::roundToInt(juce::jmap(db, -48.0f, 0.0f, 0.0f, 18.0f));
        for (int i = 0; i < 18; ++i) {
            const auto colour = i > 14 ? juce::Colours::orangered : i > 10 ? juce::Colours::yellow : juce::Colours::lime;
            g.setColour(i < lit ? colour : colour.withAlpha(0.15f));
            g.fillRect(1440 + ch * 28, 782 - i * 7, 20, 5);
        }
    }

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(20.0f, juce::Font::italic)));
    g.drawText(U("“La mejor guitarra para tu Cumbia Sureña”"), 0, 914, 1672, 26, juce::Justification::centred);
}

SernaEditor::SernaEditor(SernaProcessor& p) : AudioProcessorEditor(p), panel(p)
{
    setLookAndFeel(&look);
    panel.setLookAndFeel(&look);
    addAndMakeVisible(panel);
    setResizable(true, true);
    setResizeLimits(836, 471, 1672, 941);
    getConstrainer()->setFixedAspectRatio(1672.0 / 941.0);
    setSize(1254, 706);
}

SernaEditor::~SernaEditor()
{
    panel.setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

void SernaEditor::resized()
{
    panel.setTransform(juce::AffineTransform::scale((float)getWidth() / 1672.0f));
}
