#include "PluginProcessor.h"
#include "PluginEditor.h"

VibeBoxProcessor::VibeBoxProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameters()) {}

juce::AudioProcessorValueTreeState::ParameterLayout VibeBoxProcessor::createParameters() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back(std::make_unique<juce::AudioParameterBool>("AK_ON", "AK On", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("AK_DRIVE", "AK Drive", 1.0f, 15.0f, 3.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("AK_GLITCH", "AK Glitch", 0.0f, 1.0f, 0.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterBool>("CAP_ON", "Cap On", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("CAP_THRESH", "Cap Threshold", 0.1f, 1.0f, 0.7f));
    
    params.push_back(std::make_unique<juce::AudioParameterBool>("AWP_ON", "AWP On", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("AWP_CUTOFF", "AWP Cutoff", 100.0f, 20000.0f, 12000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("AWP_RES", "AWP Res", 0.5f, 5.0f, 0.8f));
    
    params.push_back(std::make_unique<juce::AudioParameterBool>("CUP_ON", "Cup On", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("CUP_CUTOFF", "Cup Cutoff", 150.0f, 20000.0f, 600.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("CUP_MIX", "Cup Mix", 0.0f, 1.0f, 0.0f));
    return { params.begin(), params.end() };
}

void VibeBoxProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    currentSampleRate = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32)samplesPerBlock, 2 };
    awpFilter.prepare(spec);
    awpFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    cupFilter.prepare(spec);
    cupFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
}

void VibeBoxProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    bool akOn = *apvts.getRawParameterValue("AK_ON") > 0.5f;
    float drive = *apvts.getRawParameterValue("AK_DRIVE");
    float glitch = *apvts.getRawParameterValue("AK_GLITCH");
    
    bool capOn = *apvts.getRawParameterValue("CAP_ON") > 0.5f;
    float thresh = *apvts.getRawParameterValue("CAP_THRESH");
    
    bool awpOn = *apvts.getRawParameterValue("AWP_ON") > 0.5f;
    float awpCut = *apvts.getRawParameterValue("AWP_CUTOFF");
    float awpRes = *apvts.getRawParameterValue("AWP_RES");
    
    bool cupOn = *apvts.getRawParameterValue("CUP_ON") > 0.5f;
    float cupCut = *apvts.getRawParameterValue("CUP_CUTOFF");
    float cupMix = *apvts.getRawParameterValue("CUP_MIX");

    awpFilter.setCutoffFrequency(awpCut);
    awpFilter.setResonance(awpRes);
    cupFilter.setCutoffFrequency(cupCut);

    if (awpShotTrigger.exchange(false) && awpOn) duckEnvelope = 0.0f;

    float maxPeak = 0.0f;
    float maxGR = 0.0f;
    int crushFactor = (glitch > 0.02f) ? (1 + (int)(glitch * 22.0f)) : 1;
    float bitSteps = juce::jmax(3.0f, 32.0f - glitch * 28.0f);

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        auto* data = buffer.getWritePointer(ch);
        int cIdx = std::min(ch, 1);
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
            float x = data[i];
            if (akOn) {
                if (crushFactor > 1) {
                    if (++holdCounter[cIdx] >= crushFactor) {
                        holdCounter[cIdx] = 0;
                        holdSample[cIdx] = std::round(x * bitSteps) / bitSteps;
                    }
                    x = holdSample[cIdx];
                }
                x = std::tanh(x * drive);
                maxPeak = std::max(maxPeak, std::abs(x));
            }
            if (capOn && std::abs(x) > thresh) {
                maxGR = std::max(maxGR, std::abs(x) - thresh);
                x = (x > 0.0f ? 1.0f : -1.0f) * thresh;
            }
            if (awpOn) {
                x = awpFilter.processSample(ch, x) * duckEnvelope;
                if (ch == 0 && duckEnvelope < 1.0f)
                    duckEnvelope = std::min(1.0f, duckEnvelope + (1.0f / (float)(currentSampleRate * 0.3)));
            }
            if (cupOn) {
                float wetCup = cupFilter.processSample(ch, x);
                x = x * (1.0f - cupMix) + wetCup * cupMix;
            }
            data[i] = x;
        }
    }
    currentPeak.store(maxPeak);
    gainReduction.store(maxGR);
}

void VibeBoxProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void VibeBoxProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorEditor* VibeBoxProcessor::createEditor() {
    return new VibeBoxEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new VibeBoxProcessor();
}


