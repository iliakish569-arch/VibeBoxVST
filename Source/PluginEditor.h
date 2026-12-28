#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

struct Shell { float x, y, vx, vy, angle, vAngle; };
struct FallingCap { float x, y, vy; int colorIdx; bool landed; };
struct LeanDrop { float x, y, vx, vy, size; bool isIce; };

class RetroLookAndFeel : public juce::LookAndFeel_V4 {
public:
    juce::Colour accentColour = juce::Colour(0xffff8f00);

    void drawButtonBackground(juce::Graphics& g, juce::Button& btn, const juce::Colour&, bool isHighlighted, bool isDown) override {
        auto b = btn.getLocalBounds().toFloat();
        g.setColour(isDown ? juce::Colour(0xff808080) : (isHighlighted ? juce::Colour(0xffd4d4d4) : juce::Colour(0xffc0c0c0)));
        g.fillRect(b);

        g.setColour(isDown ? juce::Colour(0xff404040) : juce::Colours::white);
        g.fillRect(b.getX(), b.getY(), b.getWidth(), 2.0f);
        g.fillRect(b.getX(), b.getY(), 2.0f, b.getHeight());

        g.setColour(isDown ? juce::Colours::white : juce::Colour(0xff404040));
        g.fillRect(b.getX(), b.getBottom() - 2.0f, b.getWidth(), 2.0f);
        g.fillRect(b.getRight() - 2.0f, b.getY(), 2.0f, b.getHeight());

        g.setColour(juce::Colours::black);
        g.drawRect(b, 1.5f);
    }

    void drawButtonText(juce::Graphics& g, juce::TextButton& btn, bool, bool) override {
        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::bold));
        g.setColour(juce::Colours::black);
        g.drawText(btn.getButtonText(), btn.getLocalBounds(), juce::Justification::centred);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& btn, bool, bool) override {
        auto b = btn.getLocalBounds().toFloat();
        bool on = btn.getToggleState();
        g.setColour(on ? juce::Colour(0xff00c853) : juce::Colour(0xff3a3a42));
        g.fillRect(b);
        g.setColour(juce::Colours::black);
        g.drawRect(b, 2.0f);

        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::bold));
        g.setColour(on ? juce::Colours::black : juce::Colours::lightgrey);
        g.drawText(on ? "ON" : "OFF", b, juce::Justification::centred);
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override {
        auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(6.0f);
        auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
        auto centre = bounds.getCentre();
        auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        g.setColour(juce::Colour(0xff2a2a32));
        g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
        g.setColour(juce::Colours::black);
        g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 2.5f);

        juce::Path arc;
        arc.addCentredArc(centre.x, centre.y, radius - 4.0f, radius - 4.0f, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(accentColour);
        g.strokePath(arc, juce::PathStrokeType(4.0f));

        juce::Path pointer;
        pointer.addRectangle(-2.5f, -radius + 3.0f, 5.0f, radius * 0.55f);
        pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
        g.setColour(juce::Colours::white);
        g.fillPath(pointer);
        g.setColour(juce::Colours::black);
        g.strokePath(pointer, juce::PathStrokeType(1.2f));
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
    void drawRetroFrame(juce::Graphics& g, juce::Rectangle<float> area, bool sunken = true);
    void drawAK47(juce::Graphics& g, float rx, float ry, float recoil, bool isGlitchGhost, juce::Colour ghostCol);
    juce::Colour getTabAccent(int idx) const;

    VibeBoxProcessor& proc;
    RetroLookAndFeel retroLnf;
    int activeTab = 0;
    float wavePhase = 0.0f;
    float akSpinAngle = 0.0f;

    juce::TextButton tabBtns[4];
    juce::ToggleButton onBtns[4];
    juce::TextButton resetCapsBtn { "RESET" };

    juce::Slider akDriveSlider, akGlitchSlider, capThreshSlider, awpCutSlider, awpResSlider, cupCutSlider, cupMixSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> akDriveAtt, akGlitchAtt, capThreshAtt, awpCutAtt, awpResAtt, cupCutAtt, cupMixAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAtts[4];

    float akRecoil = 0.0f;
    int muzzleFrames = 0;
    int shotsFired = 0;
    std::vector<Shell> shells;

    std::vector<FallingCap> caps;
    int capCount = 0;

    bool awpScoped = false;
    int boomFrames = 0;
    int awpAmmo = 10;
    juce::Point<float> scopePos { 375.0f, 250.0f };

    std::vector<LeanDrop> leanDrops;
};

