#include "PluginEditor.h"

VibeBoxEditor::VibeBoxEditor(VibeBoxProcessor& p)
    : AudioProcessorEditor(&p), proc(p) {
    setSize(750, 500);
    setLookAndFeel(&customLnf);

    const char* tabNames[4] = { "1. AK-47", "2. NO CAP", "3. AWP", "4. DOUBLE CUP" };
    const char* paramIds[4] = { "AK_ON", "CAP_ON", "AWP_ON", "CUP_ON" };

    for (int i = 0; i < 4; ++i) {
        tabBtns[i].setButtonText(tabNames[i]);
        tabBtns[i].onClick = [this, i] {
            activeTab = i;
            customLnf.accentColour = getTabAccent(i);
            updateVisibility();
            repaint();
        };
        addAndMakeVisible(tabBtns[i]);

        onBtns[i].setButtonText("ON");
        addAndMakeVisible(onBtns[i]);
        onAtts[i] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, paramIds[i], onBtns[i]);
    }

    auto setupSlider = [this](juce::Slider& s, const char* suffix) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 74, 20);
        s.setTextValueSuffix(suffix);
        addChildComponent(s);
    };

    setupSlider(akDriveSlider, "x");
    setupSlider(capThreshSlider, "");
    setupSlider(awpCutSlider, " Hz");
    setupSlider(awpResSlider, "");
    setupSlider(cupCutSlider, " Hz");
    setupSlider(cupMixSlider, " Mix");

    akDriveAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "AK_DRIVE", akDriveSlider);
    capThreshAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "CAP_THRESH", capThreshSlider);
    awpCutAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "AWP_CUTOFF", awpCutSlider);
    awpResAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "AWP_RES", awpResSlider);
    cupCutAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "CUP_CUTOFF", cupCutSlider);
    cupMixAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "CUP_MIX", cupMixSlider);

    resetCapsBtn.onClick = [this] { caps.clear(); capCount = 0; };
    addChildComponent(resetCapsBtn);

    customLnf.accentColour = getTabAccent(0);
    updateVisibility();
    startTimerHz(60);
}

VibeBoxEditor::~VibeBoxEditor() {
    setLookAndFeel(nullptr);
}

juce::Colour VibeBoxEditor::getTabAccent(int idx) const {
    if (idx == 0) return juce::Colour(0xffff7b00); // AK Оранжевый
    if (idx == 1) return juce::Colour(0xff2979ff); // Cap Синий
    if (idx == 2) return juce::Colour(0xff00e676); // AWP Зелёный
    return juce::Colour(0xffb538ff);               // Double Cup Неоново-фиолетовый
}

void VibeBoxEditor::updateVisibility() {
    akDriveSlider.setVisible(activeTab == 0);
    capThreshSlider.setVisible(activeTab == 1);
    resetCapsBtn.setVisible(activeTab == 1);
    awpCutSlider.setVisible(activeTab == 2);
    awpResSlider.setVisible(activeTab == 2);
    cupCutSlider.setVisible(activeTab == 3);
    cupMixSlider.setVisible(activeTab == 3);
}

void VibeBoxEditor::resized() {
    int tabW = getWidth() / 4;
    for (int i = 0; i < 4; ++i) {
        tabBtns[i].setBounds(i * tabW + 4, 6, tabW - 56, 36);
        onBtns[i].setBounds((i + 1) * tabW - 50, 6, 46, 36);
    }
    akDriveSlider.setBounds(35, 365, 105, 105);
    capThreshSlider.setBounds(35, 365, 105, 105);
    resetCapsBtn.setBounds(605, 425, 110, 34);
    awpCutSlider.setBounds(35, 365, 105, 105);
    awpResSlider.setBounds(150, 365, 105, 105);
    cupCutSlider.setBounds(35, 365, 105, 105);
    cupMixSlider.setBounds(150, 365, 105, 105);
}

void VibeBoxEditor::mouseDown(const juce::MouseEvent& e) {
    if (activeTab == 2 && e.y > 48) {
        if (e.mods.isRightButtonDown()) {
            awpScoped = !awpScoped;
        } else {
            proc.awpShotTrigger.store(true);
            boomFrames = 14;
        }
    }
}

void VibeBoxEditor::mouseMove(const juce::MouseEvent& e) {
    if (activeTab == 2 && awpScoped && e.y > 48) {
        scopePos = e.position;
        float normX = juce::jlimit(0.0f, 1.0f, e.position.x / (float)getWidth());
        float normY = juce::jlimit(0.0f, 1.0f, 1.0f - (e.position.y - 48.0f) / (float)(getHeight() - 48));
        awpCutSlider.setValue(100.0 + normX * 19900.0, juce::sendNotificationSync);
        awpResSlider.setValue(0.5 + normY * 4.5, juce::sendNotificationSync);
    }
}

void VibeBoxEditor::timerCallback() {
    auto& rng = juce::Random::getSystemRandom();
    float peak = proc.currentPeak.load();
    float gr = proc.gainReduction.load();
    wavePhase += 0.08f;

    // 1. AK-47 физика
    if (peak > 0.6f && akRecoil < 6.0f) {
        akRecoil = 28.0f;
        muzzleFrames = 4;
        shells.push_back({ 360.0f, 210.0f, -2.5f - rng.nextFloat() * 3.0f, -6.0f - rng.nextFloat() * 3.0f, 0.0f, 0.25f });
        smoke.push_back({ 555.0f, 212.0f, 10.0f, 0.45f });
    }
    akRecoil *= 0.80f;
    if (muzzleFrames > 0) muzzleFrames--;
    for (auto& s : shells) { s.x += s.vx; s.y += s.vy; s.vy += 0.55f; s.angle += s.vAngle; }
    shells.erase(std::remove_if(shells.begin(), shells.end(), [](const Shell& s) { return s.y > 520; }), shells.end());
    for (auto& sm : smoke) { sm.y -= 1.2f; sm.x += 0.6f; sm.r += 0.7f; sm.alpha *= 0.94f; }
    smoke.erase(std::remove_if(smoke.begin(), smoke.end(), [](const SmokePuff& sm) { return sm.alpha < 0.02f; }), smoke.end());

    // 2. NO CAP физика
    if (gr > 0.015f && rng.nextFloat() < 0.35f) {
        caps.push_back({ 375.0f + (rng.nextFloat() - 0.5f) * 26.0f, 55.0f, 4.5f, rng.nextInt(4), false });
    }
    float stackTop = 335.0f - (float)capCount * 11.0f;
    for (auto& c : caps) {
        if (!c.landed) {
            c.y += c.vy;
            c.vy += 0.4f;
            if (c.y >= stackTop) { c.y = stackTop; c.landed = true; capCount++; }
        }
    }

    // 3. AWP таймер
    if (boomFrames > 0) boomFrames--;

    // 4. DOUBLE CUP физика
    float mix = (float)cupMixSlider.getValue();
    if (mix > 0.04f && rng.nextFloat() < mix * 0.85f) {
        bool ice = rng.nextFloat() < 0.22f;
        leanDrops.push_back({ 405.0f + mix * 50.0f, 210.0f + mix * 35.0f, 0.5f + rng.nextFloat() * 1.5f, 3.0f + rng.nextFloat() * 3.0f, ice ? 16.0f : 8.0f, rng.nextFloat() * 3.14f, ice });
    }
    for (auto& d : leanDrops) { d.x += d.vx; d.y += d.vy; d.vy += 0.28f; d.angle += 0.05f; }
    leanDrops.erase(std::remove_if(leanDrops.begin(), leanDrops.end(), [](const LeanDrop& d) { return d.y > 515; }), leanDrops.end());

    repaint();
}

void VibeBoxEditor::paint(juce::Graphics& g) {
    // Тёмный градиентный фон
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff101016), 0, 0, juce::Colour(0xff1b1b26), 0, 500, false));
    g.fillAll();

    // Верхний рэк вкладок (ShaperBox style)
    g.setColour(juce::Colour(0xff0b0b0f));
    g.fillRect(0, 0, getWidth(), 48);
    g.setColour(juce::Colours::white.withAlpha(0.1f));
    g.drawHorizontalLine(48, 0.0f, (float)getWidth());

    int tabW = getWidth() / 4;
    for (int i = 0; i < 4; ++i) {
        bool isOn = onBtns[i].getToggleState();
        if (isOn) {
            g.setColour(getTabAccent(i).withAlpha(0.22f));
            g.fillRoundedRectangle(i * tabW + 3.0f, 4.0f, tabW - 6.0f, 40.0f, 6.0f);
        }
        if (i == activeTab) {
            g.setColour(getTabAccent(i));
            g.drawRoundedRectangle(i * tabW + 3.0f, 4.0f, tabW - 6.0f, 40.0f, 6.0f, 2.0f);
        }
    }

    bool activeModuleOn = onBtns[activeTab].getToggleState();

    if (activeTab == 0) {
        // === 1. AK-47 ===
        g.setColour(juce::Colour(0xffff7b00).withAlpha(0.05f));
        for (int x = 0; x < getWidth(); x += 30) g.drawVerticalLine(x, 49, 500);
        for (int y = 49; y < getHeight(); y += 30) g.drawHorizontalLine(y, 0, 750);

        float rx = 210.0f - akRecoil;
        // Деревянный приклад
        juce::Path stock;
        stock.startNewSubPath(rx, 215); stock.lineTo(rx + 85, 212); stock.lineTo(rx + 85, 238); stock.lineTo(rx, 255); stock.closeSubPath();
        g.setColour(juce::Colour(0xff8c4318)); g.fillPath(stock);
        // Деревянное цевьё и накладка
        g.setColour(juce::Colour(0xffa3501d));
        g.fillRoundedRectangle(rx + 190.0f, 206.0f, 75.0f, 24.0f, 4.0f);
        // Пистолетная рукоятка
        juce::Path grip;
        grip.startNewSubPath(rx + 100, 238); grip.lineTo(rx + 122, 238); grip.lineTo(rx + 112, 275); grip.lineTo(rx + 90, 275); grip.closeSubPath();
        g.setColour(juce::Colour(0xff5e2c0d)); g.fillPath(grip);
        // Ствольная коробка, крышка и затвор
        g.setColour(juce::Colour(0xff2c3038));
        g.fillRoundedRectangle(rx + 82.0f, 206.0f, 110.0f, 32.0f, 3.0f);
        g.setColour(juce::Colours::silver);
        g.fillRect(rx + 135.0f - akRecoil * 0.6f, 214.0f, 28.0f, 8.0f); // Подвижный затвор
        // Ствол, газовая трубка и мушка
        g.setColour(juce::Colour(0xff22252b));
        g.fillRect(rx + 265.0f, 214.0f, 85.0f, 7.0f);
        g.fillRect(rx + 265.0f, 206.0f, 55.0f, 5.0f);
        g.fillRect(rx + 335.0f, 198.0f, 5.0f, 16.0f); // Мушка
        // Фирменный изогнутый рожок АК
        juce::Path mag;
        mag.startNewSubPath(rx + 152.0f, 238.0f);
        mag.quadraticTo(rx + 158.0f, 290.0f, rx + 192.0f, 315.0f);
        mag.lineTo(rx + 166.0f, 324.0f);
        mag.quadraticTo(rx + 132.0f, 292.0f, rx + 128.0f, 238.0f);
        mag.closeSubPath();
        g.setColour(juce::Colour(0xffc85a17)); g.fillPath(mag);

        // Дым и вспышка выстрела
        for (const auto& sm : smoke) {
            g.setColour(juce::Colours::lightgrey.withAlpha(sm.alpha));
            g.fillEllipse(sm.x - sm.r, sm.y - sm.r, sm.r * 2.0f, sm.r * 2.0f);
        }
        if (muzzleFrames > 0) {
            g.setColour(juce::Colours::orangered.withAlpha(0.7f));
            g.fillEllipse(rx + 345.0f, 185.0f, 65.0f, 65.0f);


    std::vector<LeanDrop> leanDrops;
};
