// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <initializer_list>
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/net/ControlShape.h"
#include "core/net/KeyAddress.h"
#include "gui/editor/ControlDefaults.h"
#include "gui/host/BrickHost.h"

namespace hum {

inline bool keyIsAppShortcut(int keyCode) {
    using K = juce::KeyPress;
    for (const int taken : {K::spaceKey, K::returnKey, K::escapeKey, K::tabKey, K::backspaceKey,
                            K::deleteKey, K::insertKey, K::leftKey, K::rightKey, K::upKey,
                            K::downKey, K::homeKey, K::endKey, K::pageUpKey, K::pageDownKey,
                            K::F2Key, K::F3Key, K::F9Key})
        if (keyCode == taken) return true;
    return false;
}

inline std::string learnableKeyName(const juce::KeyPress& k) {
    const auto mods = k.getModifiers();
    if (mods.isCommandDown() || mods.isCtrlDown() || mods.isAltDown()) return {};
    const int code = k.getKeyCode();
    if (keyIsAppShortcut(code)) return {};
    const int first = juce::KeyPress::F1Key;
    const int function = code >= first && code < first + kMaxFunctionKey ? code - first + 1 : 0;
    auto character = (char32_t) k.getTextCharacter();
    if (character == 0 && code > 0 && (char32_t) code <= kLastPrintableKey) character = (char32_t) code;
    return keyNameFor(character, function, mods.isShiftDown());
}

inline ControlShape keyShapeFor(BrickHost& host, const std::string& organism, const std::string& param) {
    ControlShape shape;
    shape.type = ControlType::Button;
    shape.button = paramIsMomentary(host, organism, param) ? ButtonMode::Hold : ButtonMode::Toggle;
    return shape;
}

inline std::string mapKey(BrickHost& host, const std::string& key, const std::string& organism,
                          const std::string& param, double min, double max, bool steal) {
    const auto address = keyAddress(key);
    if (address.empty()) return {};
    const auto stolen = host.osc().mapAddress(address, organism, param, min, max, steal);
    host.osc().setShape(address, organism, param, keyShapeFor(host, organism, param));
    return stolen;
}

}
