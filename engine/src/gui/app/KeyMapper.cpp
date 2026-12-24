// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/KeyMapper.h"

#include "core/net/KeyAddress.h"
#include "gui/app/QwertyPiano.h"
#include "gui/editor/KeyNames.h"

namespace hum {

KeyMapper& KeyMapper::instance() {
    static KeyMapper mapper;
    return mapper;
}

void KeyMapper::attach(BrickHost* host) {
    host_ = host;
    held_.clear();
}

bool KeyMapper::maps(const std::string& address) const {
    if (host_ == nullptr) return false;
    for (const auto& e : host_->osc().map().entries())
        if (e.address == address) return true;
    return false;
}

KeysByParam KeyMapper::keysOf(const std::string& organism) const {
    KeysByParam keys;
    if (host_ == nullptr) return keys;
    for (const auto& e : host_->osc().map().entries())
        if (e.organism == organism && isKeyAddress(e.address))
            keys[e.param].push_back(keyOfAddress(e.address));
    return keys;
}

bool KeyMapper::keyPressed(const juce::KeyPress& k) {
    if (host_ == nullptr || QwertyPiano::typingInTextEditor()) return false;
    const auto address = keyAddress(learnableKeyName(k));
    if (address.empty() || !maps(address)) return false;
    for (const auto& h : held_)
        if (h.address == address) return true;
    held_.push_back({k.getKeyCode(), address});
    host_->osc().deliver(address, 1.0);
    return true;
}

void KeyMapper::keyStateChanged() {
    if (host_ == nullptr) return;
    std::vector<std::string> released;
    std::vector<Held> still;
    for (auto& h : held_) {
        if (keyIsDown(h.keyCode)) still.push_back(std::move(h));
        else released.push_back(std::move(h.address));
    }
    held_.swap(still);
    for (const auto& address : released) host_->osc().deliver(address, 0.0);
}

void KeyMapper::releaseAll() {
    auto held = std::move(held_);
    held_.clear();
    if (host_ == nullptr) return;
    for (const auto& h : held) host_->osc().deliver(h.address, 0.0);
}

}
