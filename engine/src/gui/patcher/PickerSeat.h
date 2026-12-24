// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <optional>
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/packs/Categories.h"
#include "core/packs/ClassString.h"

namespace hum {

inline juce::Component::SafePointer<juce::Component>& openPickerSeat() {
    static juce::Component::SafePointer<juce::Component> seat;
    return seat;
}

class DrivablePicker {
public:
    virtual ~DrivablePicker() = default;
    virtual void typeQuery(const juce::String& text) = 0;
    virtual std::optional<juce::Rectangle<int>> resultScreenBounds(const std::string& savedClass) = 0;
    virtual bool pickClass(const std::string& savedClass) = 0;

    static void dismissOpen() {
        if (auto* c = openPickerSeat().getComponent())
            if (auto* box = c->findParentComponentOfClass<juce::CallOutBox>()) box->dismiss();
    }

    static bool sameClass(const std::string& pickerClass, const std::string& savedClass) {
        return canonicalClass(parseClassString(pickerClass).display) == canonicalClass(savedClass);
    }
};

inline DrivablePicker* openPicker() {
    return dynamic_cast<DrivablePicker*>(openPickerSeat().getComponent());
}

}
