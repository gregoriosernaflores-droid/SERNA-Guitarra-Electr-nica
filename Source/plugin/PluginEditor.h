#pragma once
#include "PluginProcessor.h"

// Aspecto oscuro y cromado, con luz azul y violeta
class SernaLook : public juce::LookAndFeel_V4 {
public:
    SernaLook();
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float position,
                          float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
};

// Lienzo de 1672 x 941 (las medidas de la imagen de referencia)
class SernaPanel : public juce::Component, private juce::Timer {
public:
    explicit SernaPanel(SernaProcessor&);
    ~SernaPanel() override;
    void paint(juce::Graphics&) override;

private:
    using SliderLink = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboLink = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonLink = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void addKnob(const char* id, const char* text, int centreX, int top, int size);
    void addCombo(const char* id, juce::Rectangle<int> area);
    void addToggle(const char* id, const char* text, juce::Rectangle<int> area);
    void addChoice(const char* id, int index, const char* text, juce::Rectangle<int> area);
    void showMenu();

    SernaProcessor& processor;
    juce::Image art;
    juce::MidiKeyboardComponent piano;
    juce::ComboBox presets;
    juce::Slider bpm;
    juce::TextButton menu;
    std::unique_ptr<juce::FileChooser> chooser;
    float meterL = 0, meterR = 0;

    juce::OwnedArray<juce::Slider> knobs;
    juce::OwnedArray<juce::Label> labels;
    juce::OwnedArray<juce::ComboBox> combos;
    juce::OwnedArray<juce::Button> buttons;
    std::vector<std::unique_ptr<SliderLink>> sliderLinks;
    std::vector<std::unique_ptr<ComboLink>> comboLinks;
    std::vector<std::unique_ptr<ButtonLink>> buttonLinks;
    std::vector<std::unique_ptr<juce::ParameterAttachment>> choiceLinks;
};

class SernaEditor : public juce::AudioProcessorEditor {
public:
    explicit SernaEditor(SernaProcessor&);
    ~SernaEditor() override;
    void resized() override;
private:
    SernaLook look;
    SernaPanel panel;
};
