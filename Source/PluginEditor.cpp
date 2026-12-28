#include "PluginEditor.h"

VibeBoxEditor::VibeBoxEditor(VibeBoxProcessor& p)
    : AudioProcessorEditor(&p), proc(p) {
    setSize(750, 520);
    setLookAndFeel(&retroLnf);

    const char* tabNames[4] = { "AK-47", "NO CAP", "AWP 1.6", "2X CUP" };
    const char* paramIds[4] = { "AK_ON", "CAP_ON", "AWP_ON", "CUP_ON" };

    for (int i = 0; i < 4; ++i) {
        tabBtns[i].setButtonText(tabNames[i]);
        tabBtns[i].onClick = [this, i] {
            activeTab = i;
            retroLnf.accentColour = getTabAccent(i);
            updateVisibility();
            repaint();
        };
        addAndMakeVisible(tabBtns[i]);

        addAndMakeVisible(onBtns[i]);
        onAtts[i] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, paramIds[i], onBtns[i]);
    }

    auto setupSlider = [this](juce::Slider& s, const char* suffix) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 18);
        s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::black);
        s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xff00ff41));
        s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::grey);
        s.setTextValueSuffix(suffix);
        addChildComponent(s);
    };

    setupSlider(akDriveSlider, "x");
    setupSlider(akGlitchSlider, "");
    setupSlider(capThreshSlider, "");
    setupSlider(awpCutSlider, "Hz");
    setupSlider(awpResSlider, "");
    setupSlider(cupCutSlider, "Hz");
    setupSlider(cupMixSlider, "");

    akDriveAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "AK_DRIVE", akDriveSlider);
    akGlitchAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "AK_GLITCH", akGlitchSlider);
    capThreshAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "CAP_THRESH", capThreshSlider);
    awpCutAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "AWP_CUTOFF", awpCutSlider);
    awpResAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "AWP_RES", awpResSlider);
    cupCutAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "CUP_CUTOFF", cupCutSlider);
    cupMixAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "CUP_MIX", cupMixSlider);

    resetCapsBtn.onClick = [this] { caps.clear(); capCount = 0; };
    addChildComponent(resetCapsBtn);

    retroLnf.accentColour = getTabAccent(0);
    updateVisibility();
    startTimerHz(60);
}

VibeBoxEditor::~VibeBoxEditor() {
    setLookAndFeel(nullptr);
}

juce::Colour VibeBoxEditor::getTabAccent(int idx) const {
    if (idx == 0) return juce::Colour(0xffff8f00);
    if (idx == 1) return juce::Colour(0xff2979ff);
    if (idx == 2) return juce::Colour(0xff00e676);
    return juce::Colour(0xffd500f9);
}

void VibeBoxEditor::updateVisibility() {
    akDriveSlider.setVisible(activeTab == 0);
    akGlitchSlider.setVisible(activeTab == 0);
    capThreshSlider.setVisible(activeTab == 1);
    resetCapsBtn.setVisible(activeTab == 1);
    awpCutSlider.setVisible(activeTab == 2);
    awpResSlider.setVisible(activeTab == 2);
    cupCutSlider.setVisible(activeTab == 3);
    cupMixSlider.setVisible(activeTab == 3);
}

void VibeBoxEditor::resized() {
    int tabW = (getWidth() - 16) / 4;
    for (int i = 0; i < 4; ++i) {
        tabBtns[i].setBounds(8 + i * tabW + 2, 32, tabW - 48, 32);
        onBtns[i].setBounds(8 + (i + 1) * tabW - 44, 32, 42, 32);
    }
    akDriveSlider.setBounds(30, 365, 95, 95);
    akGlitchSlider.setBounds(135, 365, 95, 95);
    capThreshSlider.setBounds(30, 365, 95, 95);
    resetCapsBtn.setBounds(635, 425, 85, 32);
    awpCutSlider.setBounds(30, 365, 95, 95);
    awpResSlider.setBounds(135, 365, 95, 95);
    cupCutSlider.setBounds(30, 365, 95, 95);
    cupMixSlider.setBounds(135, 365, 95, 95);
}

void VibeBoxEditor::mouseDown(const juce::MouseEvent& e) {
    if (activeTab == 2 && e.y > 70 && e.y < 480) {
        if (e.mods.isRightButtonDown()) {
            awpScoped = !awpScoped;
        } else {
            proc.awpShotTrigger.store(true);
            boomFrames = 14;
            awpAmmo = (awpAmmo > 1) ? awpAmmo - 1 : 10;
        }
    }
}

void VibeBoxEditor::mouseMove(const juce::MouseEvent& e) {
    if (activeTab == 2 && awpScoped && e.y > 70 && e.y < 480) {
        scopePos = e.position;
        float normX = juce::jlimit(0.0f, 1.0f, (e.position.x - 12.0f) / (float)(getWidth() - 24));
        float normY = juce::jlimit(0.0f, 1.0f, 1.0f - (e.position.y - 72.0f) / 400.0f);
        awpCutSlider.setValue(100.0 + normX * 19900.0, juce::sendNotificationSync);
        awpResSlider.setValue(0.5 + normY * 4.5, juce::sendNotificationSync);
    }
}

void VibeBoxEditor::timerCallback() {
    auto& rng = juce::Random::getSystemRandom();
    float peak = proc.currentPeak.load();
    float gr = proc.gainReduction.load();
    wavePhase += 0.12f;

    akSpinAngle += 0.035f + peak * 0.08f;

    if (peak > 0.6f && akRecoil < 6.0f) {
        akRecoil = 22.0f;
        muzzleFrames = 4;
        shotsFired++;
        shells.push_back({ 375.0f, 250.0f, (rng.nextFloat() - 0.5f) * 6.0f, -6.0f - rng.nextFloat() * 3.0f, 0.0f, 0.25f });
    }
    akRecoil *= 0.80f;
    if (muzzleFrames > 0) muzzleFrames--;
    for (auto& s : shells) { s.x += s.vx; s.y += s.vy; s.vy += 0.55f; s.angle += s.vAngle; }
    shells.erase(std::remove_if(shells.begin(), shells.end(), [](const Shell& s) { return s.y > 475; }), shells.end());

    if (gr > 0.015f && rng.nextFloat() < 0.35f) {
        caps.push_back({ 375.0f + (rng.nextFloat() - 0.5f) * 20.0f, 80.0f, 4.5f, rng.nextInt(4), false });
    }
    float stackTop = 345.0f - (float)capCount * 11.0f;
    for (auto& c : caps) {
        if (!c.landed) {
            c.y += c.vy;
            c.vy += 0.4f;
            if (c.y >= stackTop) { c.y = stackTop; c.landed = true; capCount++; }
        }
    }

    if (boomFrames > 0) boomFrames--;

    float mix = (float)cupMixSlider.getValue();
    if (mix > 0.04f && rng.nextFloat() < mix * 0.85f) {
        bool ice = rng.nextFloat() < 0.22f;
        leanDrops.push_back({ 405.0f + mix * 50.0f, 225.0f + mix * 35.0f, 0.5f + rng.nextFloat() * 1.5f, 3.0f + rng.nextFloat() * 3.0f, ice ? 14.0f : 8.0f, ice });
    }
    for (auto& d : leanDrops) { d.x += d.vx; d.y += d.vy; d.vy += 0.28f; }
    leanDrops.erase(std::remove_if(leanDrops.begin(), leanDrops.end(), [](const LeanDrop& d) { return d.y > 475; }), leanDrops.end());

    repaint();
}

void VibeBoxEditor::drawRetroFrame(juce::Graphics& g, juce::Rectangle<float> area, bool sunken) {
    g.setColour(sunken ? juce::Colour(0xff404040) : juce::Colours::white);
    g.fillRect(area.getX(), area.getY(), area.getWidth(), 2.0f);
    g.fillRect(area.getX(), area.getY(), 2.0f, area.getHeight());
    g.setColour(sunken ? juce::Colours::white : juce::Colour(0xff404040));
    g.fillRect(area.getX(), area.getBottom() - 2.0f, area.getWidth(), 2.0f);
    g.fillRect(area.getRight() - 2.0f, area.getY(), 2.0f, area.getHeight());
}

void VibeBoxEditor::drawAK47(juce::Graphics& g, float rx, float ry, float recoil, bool isGlitchGhost, juce::Colour ghostCol) {
    float x = rx - recoil;
    juce::Path stock;
    stock.startNewSubPath(x, ry); stock.lineTo(x + 85, ry - 3); stock.lineTo(x + 85, ry + 23); stock.lineTo(x, ry + 43); stock.closeSubPath();
    g.setColour(isGlitchGhost ? ghostCol : juce::Colour(0xff9c4a1a)); g.fillPath(stock);
    if (!isGlitchGhost) { g.setColour(juce::Colours::black); g.strokePath(stock, juce::PathStrokeType(2.5f)); }

    juce::Path grip;
    grip.startNewSubPath(x + 100, ry + 23); grip.lineTo(x + 122, ry + 23); grip.lineTo(x + 112, ry + 61); grip.lineTo(x + 90, ry + 61); grip.closeSubPath();
    g.setColour(isGlitchGhost ? ghostCol : juce::Colour(0xff6e3210)); g.fillPath(grip);
    if (!isGlitchGhost) { g.setColour(juce::Colours::black); g.strokePath(grip, juce::PathStrokeType(2.5f)); }

    g.setColour(isGlitchGhost ? ghostCol : juce::Colour(0xffb85820));
    g.fillRect(x + 192.0f, ry - 9.0f, 75.0f, 24.0f);
    if (!isGlitchGhost) { g.setColour(juce::Colours::black); g.drawRect(x + 192.0f, ry - 9.0f, 75.0f, 24.0f, 2.5f); }

    g.setColour(isGlitchGhost ? ghostCol : juce::Colour(0xff383e47));
    g.fillRect(x + 82.0f, ry - 9.0f, 112.0f, 32.0f);
    if (!isGlitchGhost) {
        g.setColour(juce::Colours::black); g.drawRect(x + 82.0f, ry - 9.0f, 112.0f, 32.0f, 2.5f);
        g.setColour(juce::Colours::lightgrey); g.fillRect(x + 135.0f - recoil * 0.5f, ry - 1.0f, 28.0f, 8.0f);
    }

    g.setColour(isGlitchGhost ? ghostCol : juce::Colour(0xff252930));
    g.fillRect(x + 267.0f, ry - 1.0f, 85.0f, 8.0f);
    g.fillRect(x + 267.0f, ry - 10.0f, 55.0f, 6.0f);
    g.fillRect(x + 336.0f, ry - 19.0f, 6.0f, 18.0f);

    juce::Path mag;
    mag.startNewSubPath(x + 152.0f, ry + 23.0f);
    mag.quadraticTo(x + 158.0f, ry + 75.0f, x + 192.0f, ry + 101.0f);
    mag.lineTo(x + 166.0f, ry + 110.0f);
    mag.quadraticTo(x + 132.0f, ry + 77.0f, x + 128.0f, ry + 23.0f);
    mag.closeSubPath();
    g.setColour(isGlitchGhost ? ghostCol : juce::Colour(0xffd4621c)); g.fillPath(mag);
    if (!isGlitchGhost) { g.setColour(juce::Colours::black); g.strokePath(mag, juce::PathStrokeType(2.5f)); }
}

void VibeBoxEditor::paint(juce::Graphics& g) {
    auto mono = juce::Font(juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::bold);
    g.setFont(mono);

    g.fillAll(juce::Colour(0xffc0c0c0));
    drawRetroFrame(g, getLocalBounds().toFloat(), false);

    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff000080), 6, 6, juce::Colour(0xff1084d0), 744, 6, false));
    g.fillRect(6, 6, getWidth() - 12, 22);
    g.setColour(juce::Colours::white);
    g.drawText("  VIBEBOX_VST3.EXE - [MULTI-FX RACK]", 8, 6, 450, 22, juce::Justification::centredLeft);
    g.drawText("[_][X] ", getWidth() - 75, 6, 65, 22, juce::Justification::centredRight);

    int tabW = (getWidth() - 16) / 4;
    g.setColour(getTabAccent(activeTab));
    g.fillRect(8 + activeTab * tabW, 65, tabW, 4);

    juce::Rectangle<float> screen(10.0f, 70.0f, (float)getWidth() - 20.0f, 412.0f);
    g.setColour(juce::Colour(0xff11131a));
    g.fillRect(screen);
    drawRetroFrame(g, screen, true);

    g.saveState();
    g.reduceClipRegion(screen.reduced(2.0f).toNearestInt());

    bool activeModuleOn = onBtns[activeTab].getToggleState();

    if (activeTab == 0) {
        auto& rng = juce::Random::getSystemRandom();
        float glitchAmt = (float)akGlitchSlider.getValue();

        g.setColour(juce::Colour(0xffff8f00).withAlpha(0.08f));
        for (int x = 12; x < 740; x += 24) g.drawVerticalLine(x, 72, 480);
        for (int y = 72; y < 480; y += 24) g.drawHorizontalLine(y, 12, 740);

        {
            juce::Graphics::ScopedSaveState spinState(g);
            g.addTransform(juce::AffineTransform::rotation(akSpinAngle, 375.0f, 250.0f));

            if (glitchAmt > 0.05f && rng.nextFloat() < glitchAmt * 0.85f) {
                float gx = (rng.nextFloat() - 0.5f) * 32.0f * glitchAmt;
                float gy = (rng.nextFloat() - 0.5f) * 24.0f * glitchAmt;
                drawAK47(g, 200.0f + gx, 235.0f + gy, akRecoil, true, juce::Colours::cyan.withAlpha(0.55f));
                drawAK47(g, 200.0f - gx, 235.0f - gy, akRecoil, true, juce::Colours::magenta.withAlpha(0.55f));
            }

            drawAK47(g, 200.0f, 235.0f, akRecoil, false, juce::Colours::white);

            if (muzzleFrames > 0) {
                float fx = 200.0f - akRecoil + 352.0f;
                g.setColour(juce::Colours::orangered);
                g.fillRect(fx, 210.0f, 44.0f, 44.0f);
                g.setColour(juce::Colours::yellow);
                g.fillRect(fx + 4.0f, 220.0f, 26.0f, 26.0f);
            }
        }

        if (glitchAmt > 0.08f) {
            int numBars = 1 + (int)(glitchAmt * 8.0f);
            for (int b = 0; b < numBars; ++b) {
                if (rng.nextFloat() < glitchAmt * 0.7f) {
                    float by = 80.0f + rng.nextFloat() * 380.0f;
                    float bh = 3.0f + rng.nextFloat() * 9.0f;
                    g.setColour((b % 2 == 0 ? juce::Colours::cyan : juce::Colour(0xffff8f00)).withAlpha(0.4f));
                    g.fillRect(14.0f + rng.nextFloat() * 40.0f, by, 680.0f, bh);
                }
            }
        }

        for (const auto& s : shells) {
            g.setColour(juce::Colours::gold);
            g.fillRect(s.x - 6.0f, s.y - 3.0f, 12.0f, 6.0f);
            g.setColour(juce::Colours::black);
            g.drawRect(s.x - 6.0f, s.y - 3.0f, 12.0f, 6.0f, 1.5f);
        }

        g.setColour(juce::Colour(0xffff8f00));
        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 20.0f, juce::Font::bold));
        g.drawText("ROUNDS FIRED: " + juce::String(shotsFired), 420, 82, 300, 26, juce::Justification::right);
        g.setFont(mono);
        g.setColour(juce::Colours::white);
        g.drawText("DRIVE", 30, 345, 95, 18, juce::Justification::centred);
        g.drawText("GLITCH", 135, 345, 95, 18, juce::Justification::centred);
    }
    else if (activeTab == 1) {
        float redness = juce::jlimit(0.0f, 1.0f, (float)capCount / 14.0f);
        float shake = (capCount > 7) ? (juce::Random::getSystemRandom().nextFloat() - 0.5f) * 5.0f : 0.0f;

        g.setColour(juce::Colour(0xff2979ff).darker(0.4f));
        g.fillRoundedRectangle(305.0f + shake, 422.0f, 140.0f, 70.0f, 16.0f);
        g.setColour(juce::Colours::black);
        g.drawRoundedRectangle(305.0f + shake, 422.0f, 140.0f, 70.0f, 16.0f, 2.5f);

        g.setColour(juce::Colour::fromRGB(245, (uint8_t)(205 * (1.0f - redness * 0.78f)), (uint8_t)(175 * (1.0f - redness * 0.78f))));
        g.fillEllipse(338.0f + shake, 350.0f, 74.0f, 78.0f);
        g.setColour(juce::Colours::black);
        g.drawEllipse(338.0f + shake, 350.0f, 74.0f, 78.0f, 2.5f);

        g.fillRect(344.0f + shake, 374.0f, 26.0f, 12.0f);
        g.fillRect(380.0f + shake, 374.0f, 26.0f, 12.0f);
        g.fillRect(370.0f + shake, 377.0f, 10.0f, 4.0f);
        g.drawLine(362.0f + shake, 408.0f, 388.0f + shake, 408.0f - redness * 8.0f, 3.0f);

        juce::Colour capCols[4] = { juce::Colour(0xff2979ff), juce::Colour(0xffe53935), juce::Colour(0xff00c853), juce::Colour(0xff212121) };
        for (const auto& c : caps) {
            g.setColour(capCols[c.colorIdx]);
            g.fillRoundedRectangle(c.x - 27.0f + shake, c.y, 54.0f, 15.0f, 6.0f);
            g.setColour(juce::Colours::black);
            g.drawRoundedRectangle(c.x - 27.0f + shake, c.y, 54.0f, 15.0f, 6.0f, 2.0f);

            g.setColour(capCols[c.colorIdx].darker(0.3f));
            g.fillRect(c.x + shake, c.y + 10.0f, 45.0f, 5.0f);
            g.setColour(juce::Colours::black);
            g.drawRect(c.x + shake, c.y + 10.0f, 45.0f, 5.0f, 1.8f);

            g.setColour(juce::Colours::white);
            g.fillRect(c.x - 6.0f + shake, c.y + 3.0f, 10.0f, 6.0f);
        }

        g.setColour(juce::Colour(0xff2979ff));
        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 22.0f, juce::Font::bold));
        g.drawText("CAP STACK: " + juce::String(capCount), 480, 82, 240, 28, juce::Justification::right);
        g.setFont(mono);
        g.setColour(juce::Colours::white);
        g.drawText("THRESH", 30, 345, 95, 18, juce::Justification::centred);
    }
    else if (activeTab == 2) {
        if (!awpScoped) {
            g.setColour(juce::Colour(0xff356842));
            juce::Path body;
            body.startNewSubPath(410, 480); body.lineTo(505, 315); body.lineTo(715, 225); body.lineTo(740, 255); body.lineTo(565, 480);
            body.closeSubPath();
            g.fillPath(body);
            g.setColour(juce::Colours::black);
            g.strokePath(body, juce::PathStrokeType(3.0f));

            g.setColour(juce::Colour(0xff202429));
            g.fillRoundedRectangle(495.0f, 272.0f, 115.0f, 24.0f, 4.0f);
            g.setColour(juce::Colours::black);
            g.drawRoundedRectangle(495.0f, 272.0f, 115.0f, 24.0f, 4.0f, 2.5f);

            g.setColour(juce::Colour(0xffff9800));
            g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 26.0f, juce::Font::bold));
            g.drawText(juce::String(awpAmmo) + " | 30", 540, 435, 180, 32, juce::Justification::right);

            if (boomFrames > 0) {
                g.setColour(juce::Colours::yellow.withAlpha(0.35f));
                g.fillRect(screen);
                g.setColour(juce::Colour(0xffff3d00));
                g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 56.0f, juce::Font::bold));
                g.drawText("HEADSHOT!", 180, 140, 390, 70, juce::Justification::centred);
            }
            g.setFont(mono);
            g.setColour(juce::Colour(0xff00e676));
            g.drawText("[LMB] FIRE DUCK   [RMB] ZOOM SCOPE", 260, 82, 460, 22, juce::Justification::right);
            g.setColour(juce::Colours::white);
            g.drawText("CUTOFF", 30, 345, 95, 18, juce::Justification::centred);
            g.drawText("RES", 135, 345, 95, 18, juce::Justification::centred);
        } else {
            g.fillAll(juce::Colours::black);
            g.setColour(juce::Colour(0xff14261a));
            g.fillEllipse(scopePos.x - 180, scopePos.y - 180, 360, 360);
            g.setColour(juce::Colour(0xff00e676));
            g.drawEllipse(scopePos.x - 180, scopePos.y - 180, 360, 360, 2.5f);

            g.setColour(juce::Colours::black);
            g.drawHorizontalLine((int)scopePos.y, scopePos.x - 180, scopePos.x + 180);
            g.drawVerticalLine((int)scopePos.x, scopePos.y - 180, scopePos.y + 180);
            for (int d = -120; d <= 120; d += 30) {
                if (d == 0) continue;
                g.fillRect(scopePos.x + d - 2.0f, scopePos.y - 5.0f, 4.0f, 10.0f);
                g.fillRect(scopePos.x - 5.0f, scopePos.y + d - 2.0f, 10.0f, 4.0f);
            }
            g.setColour(juce::Colours::red);
            g.fillRect(scopePos.x - 3.0f, scopePos.y - 3.0f, 6.0f, 6.0f);

            g.setColour(juce::Colour(0xff00e676));
            g.drawText(juce::String((int)awpCutSlider.getValue()) + " Hz / Q:" + juce::String(awpResSlider.getValue(), 1),
                       (int)scopePos.x - 100, (int)scopePos.y + 135, 200, 22, juce::Justification::centred);
            g.drawText("[RMB] EXIT SCOPE", 530, 82, 190, 22, juce::Justification::right);
        }
    }
    else if (activeTab == 3) {
        float mix = (float)cupMixSlider.getValue();
        float cutNorm = 1.0f - (float)((cupCutSlider.getValue() - 150.0) / 19850.0);
        juce::Colour leanCol = juce::Colour::fromRGB((uint8_t)(205 - cutNorm * 85), 25, (uint8_t)(255 - cutNorm * 55));

        float puddleH = mix * 80.0f;
        if (puddleH > 2.0f) {
            for (float x = 12.0f; x < 740.0f; x += 16.0f) {
                float wy = 480.0f - puddleH + std::sin(x * 0.04f + wavePhase) * 6.0f;
                g.setColour(leanCol);
                g.fillRect(x, wy, 16.0f, 480.0f - wy);
                g.setColour(juce::Colours::black);
                g.fillRect(x, wy, 16.0f, 2.5f);
            }
        }

        {
            juce::Graphics::ScopedSaveState state(g);
            g.addTransform(juce::AffineTransform::rotation(mix * 1.18f, 380.0f, 240.0f));

            g.setColour(juce::Colour(0xfffafaff));
            g.fillRoundedRectangle(338.0f, 175.0f, 84.0f, 115.0f, 6.0f);
            g.setColour(juce::Colours::black);
            g.drawRoundedRectangle(338.0f, 175.0f, 84.0f, 115.0f, 6.0f, 2.5f);

            g.setColour(juce::Colour(0xffe2e2ea));
            g.fillRoundedRectangle(334.0f, 232.0f, 92.0f, 68.0f, 6.0f);
            g.setColour(leanCol);
            g.fillRect(336.0f, 246.0f, 88.0f, 10.0f);
            g.setColour(juce::Colours::black);
            g.drawRoundedRectangle(334.0f, 232.0f, 92.0f, 68.0f, 6.0f, 2.5f);

            g.setColour(leanCol);
            g.fillEllipse(342.0f, 170.0f, 76.0f, 18.0f);
            g.setColour(juce::Colours::white);
            g.fillRect(358.0f, 173.0f, 14.0f, 10.0f);
            g.fillRect(382.0f, 175.0f, 13.0f, 9.0f);
            g.setColour(juce::Colours::black);
            g.drawRect(358.0f, 173.0f, 14.0f, 10.0f, 1.5f);
            g.drawRect(382.0f, 175.0f, 13.0f, 9.0f, 1.5f);
        }

        for (const auto& d : leanDrops) {
            if (d.isIce) {
                g.setColour(juce::Colours::white);
                g.fillRect(d.x, d.y, d.size, d.size);
                g.setColour(juce::Colours::black);
                g.drawRect(d.x, d.y, d.size, d.size, 2.0f);
            } else {
                g.setColour(leanCol);
                g.fillRect(d.x, d.y, d.size, d.size * 1.6f);
                g.setColour(juce::Colours::black);
                g.drawRect(d.x, d.y, d.size, d.size * 1.6f, 1.5f);
            }
        }
        g.setColour(juce::Colours::white);
        g.drawText("LP FREQ", 30, 345, 95, 18, juce::Justification::centred);
        g.drawText("POUR MIX", 135, 345, 95, 18, juce::Justification::centred);
    }

    if (!activeModuleOn) {
        g.setColour(juce::Colour(0xffc0c0c0));
        g.fillRect(245, 80, 260, 26);
        g.setColour(juce::Colours::black);
        g.drawRect(245, 80, 260, 26, 2);
        g.drawText("STATUS: OFF (CLICK 'ON')", 245, 80, 260, 26, juce::Justification::centred);
    }

    g.restoreState();

    juce::Rectangle<float> statusBar(10.0f, 488.0f, (float)getWidth() - 20.0f, 24.0f);
    drawRetroFrame(g, statusBar, true);
    g.setColour(juce::Colours::black);
    g.drawText(" READY | VST3 64-BIT", 14, 488, 220, 24, juce::Justification::centredLeft);

    float meterW = juce::jlimit(0.0f, 1.0f, proc.currentPeak.load()) * 180.0f;
    g.setColour(juce::Colour(0xff202020));
    g.fillRect(550.0f, 492.0f, 182.0f, 16.0f);
    g.setColour(getTabAccent(activeTab));
    g.fillRect(551.0f, 493.0f, meterW, 14.0f);
}

