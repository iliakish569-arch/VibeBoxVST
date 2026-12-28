#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class VibeBoxProcessor : public juce::AudioProcessor {
public:
    VibeBoxProcessor();
    ~VibeBoxProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VibeBox"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> currentPeak { 0.0f };
    std::atomic<float> gainReduction { 0.0f };
    std::atomic<bool> awpShotTrigger { false };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();
    juce::dsp::StateVariableTPTFilter<float> awpFilter;
    juce::dsp::StateVariableTPTFilter<float> cupFilter;
    float duckEnvelope = 1.0f;
    double currentSampleRate = 44100.0;
};
    float duckEnvelope = 1.0f;
    float holdSample[2] = { 0.0f, 0.0f };
    int holdCounter[2] = { 0, 0 };
    double currentSampleRate = 44100.0;
};

