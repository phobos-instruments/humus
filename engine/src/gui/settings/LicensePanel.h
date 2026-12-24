// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/net/LicenseCheck.h"
#include "gui/app/AppSettings.h"
#include "gui/style/Colours.h"
#include "gui/app/HubClient.h"
#include "gui/app/LicenseStore.h"
#include "gui/style/LookAndFeel.h"
#include "gui/app/Telemetry.h"
#include "gui/common/Localisation.h"
#include "gui/sheet/CardFlow.h"
#include "gui/sheet/SheetButton.h"
#include "gui/sheet/SheetCard.h"

namespace hum {

class LicensePanel : public juce::Component {
public:
    LicensePanel() {
        title_.setText(tr("settings-category.license", "License & Privacy"), juce::dontSendNotification);
        sheet::styleTitle(title_);
        addAndMakeVisible(title_);
        about_.setText(tr("license.about", "Your code, if you have one, and what Humus sends over the network."),
                       juce::dontSendNotification);
        sheet::styleNote(about_);
        about_.setJustificationType(juce::Justification::topLeft);
        addAndMakeVisible(about_);
        sheet::styleHead(status_);
        addAndMakeVisible(status_);
        sheet::styleNote(detail_);
        detail_.setJustificationType(juce::Justification::topLeft);
        addAndMakeVisible(detail_);

        code_.setTextToShowWhenEmpty("HUM-XXXXX-XXXXX-XXXXX",
                                     Palette::textDim.withAlpha(alpha::mid));
        code_.setFont(juce::FontOptions(14.0f));
        sheet::styleField(code_);
        code_.onTextChange = [this] { refreshCodeFeedback(); };
        code_.onReturnKey = [this] { if (activate_.isEnabled()) doActivate(); };
        addAndMakeVisible(code_);

        sheet::styleNote(feedback_);
        feedback_.getProperties().set("mayClip", true);
        addAndMakeVisible(feedback_);

        activate_.onClick = [this] { doActivate(); };
        addAndMakeVisible(activate_);

        remove_.onClick = [this] {
            LicenseStore::remove();
            refresh();
        };
        addChildComponent(remove_);

        privacyTitle_.setText(tr("license.privacy", "Privacy"), juce::dontSendNotification);
        sheet::styleHead(privacyTitle_);
        addAndMakeVisible(privacyTitle_);

        consent_.setButtonText(tr("license.share-anonymous-usage-data", "Share anonymous usage data"));
        consent_.setToggleState(
            AppSettings::instance().getInt("telemetry.enabled", 0) != 0,
            juce::dontSendNotification);
        consent_.onClick = [this] {
            AppSettings::instance().set("telemetry.enabled",
                                        consent_.getToggleState() ? 1 : 0);
            telemetrySyncConsent();
        };
        addAndMakeVisible(consent_);

        updates_.setButtonText(tr("license.check-for-updates-at-startup", "Check for updates at startup"));
        updates_.setToggleState(
            AppSettings::instance().getInt("updates.auto", 0) != 0,
            juce::dontSendNotification);
        updates_.onClick = [this] {
            AppSettings::instance().set("updates.auto",
                                        updates_.getToggleState() ? 1 : 0);
        };
        addAndMakeVisible(updates_);

        recap_.setText(tr("license.sharing-sends-anonymous-usage-counts",
           "The startup update check asks our server once per launch "
           "and sends the app version and the platform. Sharing sends "
           "anonymous usage counts (like which organisms you plant or "
           "how often you save) and whether the last session crashed. "
           "Both are tied to a random ID, not to you - no names, no "
           "emails, no patch contents, ever. With both off, Humus never "
           "touches the network except when you ask it to."),
                       juce::dontSendNotification);
        sheet::styleNote(recap_);
        recap_.setJustificationType(juce::Justification::topLeft);
        addAndMakeVisible(recap_);

        refresh();
    }

    void refresh() {
        const auto lic = LicenseStore::current();
        if (lic.valid) {
            const auto who = lic.name.empty() ? lic.plan : lic.name;
            status_.setText(tr("license.registered-to", "Registered to {name}", {{"name", juce::String(who)}}),
                            juce::dontSendNotification);
            status_.setColour(juce::Label::textColourId, Palette::accent);
            detail_.setText(tr("license.activated", "{plan}  -  activated {date}",
                               {{"plan", juce::String(lic.plan)},
                                {"date", juce::String(lic.issuedAt).upToFirstOccurrenceOf("T", false, false)}}),
                            juce::dontSendNotification);
        } else {
            status_.setText(tr("license.unregistered", "Unregistered"), juce::dontSendNotification);
            status_.setColour(juce::Label::textColourId, Palette::text);
            detail_.setText(tr("license.humus-is-fully-functional-either",
               "Humus is fully functional either way. Got a code? "
               "Make it official below."),
                            juce::dontSendNotification);
        }
        code_.setVisible(!lic.valid);
        feedback_.setVisible(!lic.valid);
        activate_.setVisible(!lic.valid);
        remove_.setVisible(lic.valid);
        refreshCodeFeedback();
        resized();
    }

    void resized() override { arrange(getWidth(), true); }

    void paint(juce::Graphics& g) override { shapes_.paint(g); }

    void lookAndFeelChanged() override {
        sheet::recolour(*this);
        refresh();
        repaint();
    }

    bool showsAllForTest() const { return sheet::showsAllIn(*this); }
    bool registeredForTest() const { return remove_.isVisible(); }

private:
    static constexpr int kCodeW = 300;
    static constexpr int kGap = 10;

    int arrange(int width, bool apply) {
        sheet::CardFlow flow(width, apply, &shapes_);
        flow.title(title_, &about_);
        flow.open();
        flow.head(status_);
        flow.note(detail_);
        flow.rule();
        const auto row = flow.take(sheet::kRowH).withSizeKeepingCentre(flow.inner(), sheet::kControlH);
        if (apply) {
            auto r = row;
            if (remove_.isVisible()) {
                remove_.setBounds(r.removeFromLeft(remove_.bestWidth()));
            } else {
                const int buttonW = activate_.bestWidth();
                code_.setBounds(r.removeFromLeft(std::min(kCodeW, r.getWidth() - kGap - buttonW)));
                r.removeFromLeft(kGap);
                activate_.setBounds(r.removeFromLeft(buttonW));
            }
        }
        if (feedback_.isVisible()) {
            const auto line = flow.take(sheet::kNoteLineH + kGap);
            if (apply) feedback_.setBounds(line.withHeight(sheet::kNoteLineH));
        }
        flow.close();
        flow.open();
        flow.head(privacyTitle_);
        for (auto* tick : {&updates_, &consent_}) {
            const auto line = flow.take(sheet::kRowH).withSizeKeepingCentre(flow.inner(), sheet::kControlH);
            if (apply) tick->setBounds(line);
            flow.rule();
        }
        flow.note(recap_);
        flow.close();
        return flow.end();
    }

    void refreshCodeFeedback() {
        const auto raw = code_.getText().toStdString();
        if (raw.empty()) {
            feedback_.setText({}, juce::dontSendNotification);
            activate_.setEnabled(false);
            return;
        }
        const bool ok = licensecheck::checksumOk(raw);
        activate_.setEnabled(ok);
        feedback_.setText(ok ? tr("license.code-looks-good", "code looks good") : tr("license.keep-typing-that-doesn-t", "keep typing - that doesn't scan yet"),
                          juce::dontSendNotification);
        feedback_.setColour(juce::Label::textColourId,
                            ok ? Palette::accent : Palette::textDim);
    }

    void doActivate() {
        activate_.setEnabled(false);
        feedback_.setText(tr("license.activating", "activating..."), juce::dontSendNotification);
        HubClient::activate(
            code_.getText().toStdString(), {},
            [safe = juce::Component::SafePointer<LicensePanel>(this)](
                hubproto::ActivateResult r) {
                if (safe == nullptr) return;
                if (!r.ok) {
                    safe->feedback_.setText(friendlyError(r.error),
                                            juce::dontSendNotification);
                    safe->feedback_.setColour(juce::Label::textColourId,
                                              Palette::textDim);
                    safe->activate_.setEnabled(true);
                    return;
                }
                const auto lic = LicenseStore::save(r.payloadB64, r.sigB64);
                if (!lic.valid) {
                    safe->feedback_.setText(
                        tr("license.did-not-verify", "that license did not verify - try again, or ping us"),
                        juce::dontSendNotification);
                    safe->activate_.setEnabled(true);
                    return;
                }
                safe->refresh();
            });
    }

    static juce::String friendlyError(const std::string& e) {
        if (e == "unknown_code") return tr("license.unknown-code", "the hub does not know that code");
        if (e == "code_revoked") return tr("license.code-revoked", "that code has been retired");
        if (e == "activation_limit") return tr("license.activation-limit", "that code has used all its activations");
        return tr("license.could-not-reach-hub", "could not reach the hub - check your connection and try again");
    }

    juce::Label title_, about_, status_, detail_, feedback_, privacyTitle_, recap_;
    juce::TextEditor code_;
    SheetButton activate_{tr("license.activate", "Activate"), SheetButton::Weight::Framed};
    SheetButton remove_{tr("license.remove-license", "Remove License"), SheetButton::Weight::Framed};
    SheetTick consent_{{}}, updates_{{}};
    sheet::CardShapes shapes_;
};

}
