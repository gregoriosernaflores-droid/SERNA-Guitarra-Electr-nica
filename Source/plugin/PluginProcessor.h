#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "../core/Engine.h"

inline juce::String U(const char* text) { return juce::String::fromUTF8(text); }

class SernaProcessor : public juce::AudioProcessor {
public:
    SernaProcessor();

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SERNA Guitarra Electronica"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    bool loadSampleFolder(const juce::File& folder);   // WAV nombrados por nota MIDI: 40.wav, 45.wav...

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboard;
    std::atomic<float> peakLeft { 0.0f }, peakRight { 0.0f };
    std::atomic<double> shownBpm { 96.0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float value(const char* id) const { return apvts.getRawParameterValue(id)->load(); }
    void updateParams();

    serna::Engine engine;
    juce::Reverb reverb;
    juce::String sampleFolder;
    int program = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SernaProcessor)
};
