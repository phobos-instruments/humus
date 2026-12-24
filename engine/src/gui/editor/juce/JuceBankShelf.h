// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <utility>
#include <vector>

#include "core/app/AppPaths.h"
#include "core/library/BankLibrary.h"
#include "gui/bricks/BankBrowser.h"
#include "gui/editor/files/BankSlotModels.h"

namespace hum {

class JuceBankShelf : public files::BankShelf {
public:
    explicit JuceBankShelf(banks::Slot slot) : slot_(std::move(slot)) {}

    std::vector<files::BankRef> factory() const override {
        std::vector<files::BankRef> out;
        for (const auto& e : banks::factoryEntries(slot_)) out.push_back({e.ref, e.name});
        return out;
    }
    std::vector<files::BankRef> entries(const std::string& className) const override {
        return BankBrowser::entries(className, slot_);
    }
    std::string referenceFor(const std::string& path, const std::string& className) const override {
        return banks::referenceFor(juce::File(juce::String::fromUTF8(path.c_str())), slot_, className);
    }
    void remember(const std::string& ref, const std::string& className) override {
        BankBrowser::remember(ref, className);
    }
    std::string patterns() const override {
        return slot_.filter.empty() ? banks::kindFor(slot_).wildcard : slot_.filter;
    }
    std::vector<std::string> schemes() const override { return {kAssetScheme, banks::kLegacyPrefix}; }
    std::string kind() const override { return banks::kindFor(slot_).id; }
    Words emptyName() const override {
        return kind() == BankBrowser::kScalesKind ? files::kNoScale : files::kNoBank;
    }
    std::string keyFor(const std::string& ref, const std::string& className) const override {
        if (ref.empty()) return ref;
        for (const auto& e : banks::factoryEntries(slot_))
            if (e.ref == ref) return ref;
        return banks::resolve(ref, className);
    }
    bool available(const std::string& ref, const std::string& className) const override {
        if (ref.empty()) return true;
        for (const auto& e : banks::factoryEntries(slot_))
            if (e.ref == ref) return true;
        const auto path = banks::resolve(ref, className);
        return fileAt(path).exists();
    }

private:
    banks::Slot slot_;
};

}
