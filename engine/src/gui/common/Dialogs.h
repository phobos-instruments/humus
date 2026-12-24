// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace hum::dialogs {

inline constexpr const char* kMainWindowId = "humus-main-window";

inline juce::Component* mainWindow() {
    auto& desktop = juce::Desktop::getInstance();
    for (int i = 0; i < desktop.getNumComponents(); ++i)
        if (auto* c = desktop.getComponent(i); c != nullptr && c->getComponentID() == kMainWindowId && c->isShowing())
            return c;
    return nullptr;
}

inline juce::Component* over(juce::Component* from) {
    if (from != nullptr && from->isShowing()) return from->getTopLevelComponent();
    return mainWindow();
}

inline juce::AlertWindow* alert(const juce::String& title, const juce::String& message,
                                juce::MessageBoxIconType icon, juce::Component* from) {
    return new juce::AlertWindow(title, message, icon, over(from));
}

inline void message(juce::MessageBoxIconType icon, const juce::String& title, const juce::String& text,
                    juce::Component* from) {
    juce::AlertWindow::showMessageBoxAsync(icon, title, text, {}, over(from));
}

inline void okCancel(juce::MessageBoxIconType icon, const juce::String& title, const juce::String& text,
                     const juce::String& ok, const juce::String& cancel, juce::Component* from,
                     juce::ModalComponentManager::Callback* done) {
    juce::AlertWindow::showOkCancelBox(icon, title, text, ok, cancel, over(from), done);
}

inline void yesNoCancel(juce::MessageBoxIconType icon, const juce::String& title, const juce::String& text,
                        const juce::String& yes, const juce::String& no, const juce::String& cancel,
                        juce::Component* from, juce::ModalComponentManager::Callback* done) {
    juce::AlertWindow::showYesNoCancelBox(icon, title, text, yes, no, cancel, over(from), done);
}

inline juce::DialogWindow* launch(juce::DialogWindow::LaunchOptions& options, juce::Component* from) {
    options.componentToCentreAround = over(from);
    return options.launchAsync();
}

}
