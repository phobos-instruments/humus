// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/style/Colours.h"
#include "gui/app/SetupWizard.h"

#include "gui/app/AppSettings.h"
#include "gui/settings/AudioSettingsPanel.h"
#include "gui/host/EngineHost.h"
#include "gui/style/LookAndFeel.h"
#include "gui/settings/MidiSettingsView.h"
#include "gui/patcher/PickerLauncher.h"
#include "gui/app/StartWindow.h"
#include "gui/app/Telemetry.h"
#include "gui/app/TelemetryEvents.h"
#include "gui/common/Localisation.h"
#include "gui/app/WizardText.h"

namespace hum {

namespace {
constexpr int kW = 760, kHeaderH = 64, kFooterH = 54;
constexpr int kContentH = 540;

void styleBrandButton(juce::TextButton& b) {
    b.setColour(juce::TextButton::buttonColourId, ink::brand::line);
    b.setColour(juce::TextButton::textColourOffId, ink::brand::ground);
}
}

class SetupWizard::ThemeGallery : public juce::Component {
public:
    std::function<void(int)> onPick;
    int selected = -1;

    ThemeGallery() {
        if (AppSettings::instance().getString("themeMode", "preset") == "preset")
            selected = AppSettings::instance().getInt("themeIndex", 0);
    }

    int idealHeight() const {
        return ((numThemes() + kCols - 1) / kCols) * (kCardH + kGap);
    }

    void paint(juce::Graphics& g) override {
        for (int i = 0; i < numThemes(); ++i) {
            const auto c = presetColours(i);
            const auto r = cardBounds(i).toFloat();
            g.setColour(c.panel);
            g.fillRoundedRectangle(r, 6.0f);
            g.setColour(i == selected ? Palette::accent
                                      : (i == hover_ ? c.text.withAlpha(alpha::dim) : c.border));
            g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, i == selected ? 2.0f : 1.0f);
            auto inner = cardBounds(i).reduced(10, 6);
            g.setColour(c.text);
            g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
            g.drawText(themeName(i), inner.removeFromTop(16), juce::Justification::centredLeft);
            inner.removeFromTop(4);
            auto strip = inner.removeFromTop(10);
            const juce::Colour chips[] = {c.background, c.panelLight, c.accent, c.cord, c.text};
            const int chipW = strip.getWidth() / 5;
            for (const auto& chip : chips) {
                g.setColour(chip);
                g.fillRoundedRectangle(strip.removeFromLeft(chipW).reduced(2, 0).toFloat(), 2.0f);
            }
        }
    }

    void mouseMove(const juce::MouseEvent& e) override {
        const int h = cardAt(e.getPosition());
        if (h != hover_) { hover_ = h; repaint(); }
    }
    void mouseExit(const juce::MouseEvent&) override { hover_ = -1; repaint(); }
    void mouseDown(const juce::MouseEvent& e) override {
        const int i = cardAt(e.getPosition());
        if (i < 0) return;
        selected = i;
        repaint();
        if (onPick) onPick(i);
    }

private:
    static constexpr int kCols = 3, kCardH = 46, kGap = 8;

    juce::Rectangle<int> cardBounds(int i) const {
        const int w = (getWidth() - (kCols - 1) * kGap) / kCols;
        return {(i % kCols) * (w + kGap), (i / kCols) * (kCardH + kGap), w, kCardH};
    }
    int cardAt(juce::Point<int> p) const {
        for (int i = 0; i < numThemes(); ++i)
            if (cardBounds(i).contains(p)) return i;
        return -1;
    }
    int hover_ = -1;
};

SetupWizard::SetupWizard(EngineHost& host, Callbacks cbs, bool firstBoot)
    : host_(host), cbs_(std::move(cbs)), firstBoot_(firstBoot) {
    themes_ = std::make_unique<ThemeGallery>();
    themes_->onPick = [this](int i) {
        applyTheme(i);
        auto& s = AppSettings::instance();
        s.beginBatch();
        s.set("themeMode", juce::String("preset"));
        s.set("themeIndex", i);
        s.endBatch();
        if (cbs_.onAppearanceChanged) cbs_.onAppearanceChanged();
        repaint();
    };
    addChildComponent(*themes_);

    hintLabel_.setText(tr("setup-wizard.custom-colours-live-in-settings",
                          "Custom colours, brightness and contrast live in Settings > Graphics & UI."),
                       juce::dontSendNotification);
    hintLabel_.setColour(juce::Label::textColourId, Palette::textDim);
    hintLabel_.setFont(juce::FontOptions(12.0f));
    addChildComponent(hintLabel_);

    if (firstBoot_ && AppSettings::instance().getString("menu.style", "").isEmpty())
        setModernMenus(true);
    menuStyleLabel_.setText(tr("setup-wizard.how-would-you-like-to", "How would you like to pick organisms when patching?"),
                            juce::dontSendNotification);
    addChildComponent(menuStyleLabel_);
    modernCard_.modern = true;
    classicCard_.selected = !modernMenusEnabled();
    modernCard_.selected = modernMenusEnabled();
    auto pickStyle = [this](bool modern) {
        setModernMenus(modern);
        classicCard_.selected = !modern;
        modernCard_.selected = modern;
        classicCard_.repaint();
        modernCard_.repaint();
    };
    classicCard_.onSelect = [pickStyle] { pickStyle(false); };
    modernCard_.onSelect = [pickStyle] { pickStyle(true); };
    addChildComponent(classicCard_);
    addChildComponent(modernCard_);

    updatesToggle_.setButtonText(tr("setup-wizard.check-for-updates-at-startup", "Check for updates at startup"));
    updatesToggle_.setToggleState(
        wizard::updatesStartTicked(AppSettings::instance().getInt("updates.auto", wizard::kNeverChosen)),
        juce::dontSendNotification);
    addChildComponent(updatesToggle_);
    telemetryToggle_.setButtonText(tr("setup-wizard.share-anonymous-usage-data", "Share anonymous usage data"));
    telemetryToggle_.setToggleState(
        AppSettings::instance().getInt("telemetry.enabled", 0) != 0,
        juce::dontSendNotification);
    addChildComponent(telemetryToggle_);

    for (auto* b : {&backBtn_, &nextBtn_, &skipBtn_}) {
        styleBrandButton(*b);
        addAndMakeVisible(*b);
    }
    backBtn_.setButtonText(tr("setup-wizard.back", "Back"));
    skipBtn_.setButtonText(firstBoot_ ? tr("setup-wizard.skip-setup", "Skip setup") : tr("setup-wizard.close", "Close"));
    backBtn_.onClick = [this] { setPage(wizard::back(page_)); };
    nextBtn_.onClick = [this] {
        if (wizard::isLast(page_)) finish();
        else setPage(wizard::next(page_));
    };
    skipBtn_.onClick = [this] { finish(); };

    setWantsKeyboardFocus(true);
    setSize(kW, kHeaderH + kContentH + kFooterH);
    setPage(wizard::kAudio);
}

SetupWizard::~SetupWizard() = default;

juce::Rectangle<int> SetupWizard::contentArea() const {
    return {0, kHeaderH, getWidth(), kContentH};
}

void SetupWizard::setPage(wizard::Page p) {
    page_ = p;
    if (p == wizard::kAudio && !audio_) {
        audio_ = std::make_unique<AudioSettingsPanel>(&host_);
        audioScroll_.hold(*audio_);
        addChildComponent(audioScroll_);
    }
    if (p == wizard::kMidi && !midi_) {
        midi_ = std::make_unique<MidiSettingsView>(&host_);
        midiScroll_.hold(*midi_);
        addChildComponent(midiScroll_);
    }

    audioScroll_.setVisible(audio_ != nullptr && p == wizard::kAudio);
    midiScroll_.setVisible(midi_ != nullptr && p == wizard::kMidi);
    const bool appearance = p == wizard::kAppearance;
    themes_->setVisible(appearance);
    hintLabel_.setVisible(appearance);
    const bool menus = p == wizard::kMenuStyle;
    menuStyleLabel_.setVisible(menus);
    classicCard_.setVisible(menus);
    modernCard_.setVisible(menus);
    if (p == wizard::kTelemetry) sawPrivacyPage_ = true;
    updatesToggle_.setVisible(p == wizard::kTelemetry);
    telemetryToggle_.setVisible(p == wizard::kTelemetry);

    backBtn_.setEnabled(!wizard::isFirst(p));
    nextBtn_.setButtonText(wizard::isLast(p) ? tr("setup-wizard.finish", "Finish") : tr("setup-wizard.next", "Next"));
    skipBtn_.setVisible(!wizard::isLast(p));
    resized();
    repaint();
}

void SetupWizard::finish() {
    auto& st = AppSettings::instance();
    st.set("setup.completed", 1);
    st.set("telemetry.enabled", telemetryToggle_.getToggleState() ? 1 : 0);
    const int updates = wizard::updatesToStore(sawPrivacyPage_, updatesToggle_.getToggleState(),
                                               st.getInt("updates.auto", wizard::kNeverChosen));
    if (updates != wizard::kNeverChosen) st.set("updates.auto", updates);
    telemetrySyncConsent();
    telemetryCount(telemetry::kWizardCompleted);
    if (cbs_.onFinished) cbs_.onFinished();
}

void SetupWizard::resized() {
    auto content = contentArea().reduced(24, 18);
    audioScroll_.setBounds(contentArea());
    midiScroll_.setBounds(contentArea());

    auto ap = content;
    auto hintRow = ap.removeFromBottom(20);
    ap.removeFromBottom(10);
    themes_->setBounds(ap.withHeight(juce::jmin(ap.getHeight(), themes_->idealHeight())));
    hintLabel_.setBounds(hintRow);

    auto mp = content;
    menuStyleLabel_.setBounds(mp.removeFromTop(22));
    mp.removeFromTop(12);
    auto cards = mp.removeFromTop(juce::jmin(mp.getHeight(), 260));
    const int cw = (cards.getWidth() - 16) / 2;
    classicCard_.setBounds(cards.removeFromLeft(cw));
    cards.removeFromLeft(16);
    modernCard_.setBounds(cards.removeFromLeft(cw));

    updatesToggle_.setBounds(content.getX(), content.getY() + 320,
                             juce::jmin(content.getWidth(), 300), 26);
    telemetryToggle_.setBounds(content.getX(), content.getY() + 350,
                               juce::jmin(content.getWidth(), 300), 26);

    auto footer = getLocalBounds().removeFromBottom(kFooterH).reduced(24, 11);
    backBtn_.setBounds(footer.removeFromLeft(90));
    nextBtn_.setBounds(footer.removeFromRight(110));
    footer.removeFromRight(10);
    skipBtn_.setBounds(footer.removeFromRight(100));
}

void SetupWizard::paint(juce::Graphics& g) {
    paintBrandPanel(g, getLocalBounds(), ink::brand::ground, ink::brand::line);
    g.setColour(Palette::background);
    g.fillRect(contentArea());

    drawHumusLogo(g, juce::Rectangle<float>(24.0f, 8.0f, 110.0f, (float) kHeaderH - 16.0f));
    g.setColour(ink::brand::line);
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText(tr("setup-wizard.setup", "Setup"), 150, 0, 200, kHeaderH, juce::Justification::centredLeft);
    g.setColour(ink::brand::line.withAlpha(alpha::strong));
    g.setFont(juce::FontOptions(13.0f));
    g.drawText(wizard::pageName(page_), 0, 0, getWidth() - 24, kHeaderH,
               juce::Justification::centredRight);

    const int n = wizard::kNumPages, dot = 8, gap = 14;
    const int x0 = (getWidth() - (n * dot + (n - 1) * (gap - dot))) / 2;
    const float cy = (float) getHeight() - kFooterH * 0.5f;
    for (int i = 0; i < n; ++i) {
        g.setColour(i == (int) page_ ? Palette::accent
                                     : ink::brand::line.withAlpha(i < (int) page_ ? 0.55f : 0.22f));
        g.fillEllipse((float) (x0 + i * gap), cy - dot * 0.5f, (float) dot, (float) dot);
    }

    const auto content = contentArea().reduced(24, 18);
    g.setColour(Palette::text);
    if (page_ == wizard::kTelemetry) {
        auto r = content;
        g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
        g.drawText(tr("setup-wizard.updates-and-privacy", "Updates and privacy"), r.removeFromTop(30),
                   juce::Justification::centredLeft);
        r.removeFromTop(14);
        g.setColour(Palette::textDim);
        g.setFont(juce::FontOptions(14.0f));
        const juce::String privacy =
            tr("setup-wizard.privacy-update-checks",
               "Checking for updates at startup asks our server once per launch. It sees a random ID, "
               "the app version and the platform, and nothing about your patches. It is ticked because "
               "a beta moves fast; untick it and Humus only checks when you ask.")
            + "\n\n"
            + tr("setup-wizard.privacy-usage-counts",
                 "If you opt in below, Humus also sends anonymous usage counts (like which organisms you "
                 "plant or how often you save) and whether the last session crashed, tied to the same "
                 "random ID - no names, no emails, no patch contents, ever.")
            + "\n\n"
            + tr("setup-wizard.privacy-both-off",
                 "With both off, Humus never touches the network except when you ask it to. Change either "
                 "any time in Settings > License & Privacy.");
        g.drawMultiLineText(privacy, r.getX(), r.getY() + 15, r.getWidth(), juce::Justification::left, 8.0f);
    } else if (page_ == wizard::kFinish) {
        auto r = content;
        g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
        g.drawText(tr("setup-wizard.all-set", "All set"), r.removeFromTop(30), juce::Justification::centredLeft);
        r.removeFromTop(14);
        g.setFont(juce::FontOptions(14.5f));
        for (const auto& line : summary()) {
            g.setColour(Palette::text);
            g.drawText(line, r.removeFromTop(24),
                       juce::Justification::centredLeft);
            r.removeFromTop(4);
        }
        r.removeFromTop(14);
        g.setColour(Palette::textDim);
        g.setFont(juce::FontOptions(12.5f));
        g.drawText(tr("setup-wizard.rerun-this-anytime", "Rerun this anytime from Help > Setup Wizard."),
                   r.removeFromTop(20), juce::Justification::centredLeft);
    }
}

std::vector<juce::String> SetupWizard::summary() const {
    std::string device;
    if (auto* d = host_.audioDevices().getCurrentAudioDevice())
        device = d->getName().toStdString();
    int midiIns = 0;
    for (int n = 1; n <= EngineHost::kMidiPorts; ++n)
        if (AppSettings::instance().getString("midi.in." + juce::String(n)).isNotEmpty())
            ++midiIns;
    std::string theme;
    const auto mode = AppSettings::instance().getString("themeMode", "preset");
    if (mode == "preset")
        theme = themeName(juce::jlimit(0, numThemes() - 1,
                                       AppSettings::instance().getInt("themeIndex", 0)));
    else if (mode == "user")
        theme = AppSettings::instance().getString("themeName").toStdString();
    else
        theme = tr("setup-wizard.custom-theme", "Custom").toStdString();
    return wizard::summaryText(device, midiIns, theme, modernMenusEnabled(),
                                telemetryToggle_.getToggleState(),
                                updatesToggle_.getToggleState());
}

bool SetupWizard::keyPressed(const juce::KeyPress& k) {
    if (k.getKeyCode() == juce::KeyPress::escapeKey) {
        finish();
        return true;
    }
    if (k.getKeyCode() == juce::KeyPress::returnKey) {
        nextBtn_.triggerClick();
        return true;
    }
    return false;
}

}
