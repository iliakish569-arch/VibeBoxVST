#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

struct Shell { float x, y, vx, vy, angle, vAngle; };
struct SmokePuff { float x, y, r, alpha; };
struct FallingCap { float x, y, vy; int colorIdx; bool landed; };
struct LeanDrop { float x, y, vx, vy, size, angle; bool isIce; };

class VibeLookAndFeel : public juce::LookAndFeel_V4 {
public:
    juce::Colour accentColour = juce::Colours::orange;
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override {
        auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(8.0f);
        auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
        auto centre = bounds.getCentre();
        auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        g.setColour(juce::Colour(0xff1e1e26));
        g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.15f));
        g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.5f);

        juce::Path arc;
        arc.addCentredArc(centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(accentColour);
        g.strokePath(arc, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path pointer;
        pointer.addRectangle(-2.0f, -radius + 5.0f, 4.0f, radius * 0.45f);
        pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
        g.setColour(juce::Colours::white);
        g.fillPath(pointer);
    }
};

class VibeBoxEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit VibeBoxEditor(VibeBoxProcessor&);
    ~VibeBoxEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void updateVisibility();
    juce::Colour getTabAccent(int idx) const;

    VibeBoxProcessor& proc;
    VibeLookAndFeel customLnf;
    int activeTab = 0;
    float wavePhase = 0.0f;

    juce::TextButton tabBtns[4];
    juce::ToggleButton onBtns[4];
    juce::TextButton resetCapsBtn { "CLEAR CAPS" };

    juce::Slider akDriveSlider, capThreshSlider, awpCutSlider, awpResSlider, cupCutSlider, cupMixSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> akDriveAtt, capThreshAtt, awpCutAtt, awpResAtt, cupCutAtt, cupMixAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAtts[4];

    float akRecoil = 0.0f;
    int muzzleFrames = 0;
    std::vector<Shell> shells;
    std::vector<SmokePuff> smoke;

    std::vector<FallingCap> caps;
    int capCount = 0;

    bool awpScoped = false;
    int boomFrames = 0;
    juce::Point<float> scopePos { 375.0f, 250.0f };

    std::vector<LeanDrop> leanDrops;
};
