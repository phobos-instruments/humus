// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <vector>

#include "gui/editor/files/BankRows.h"

namespace hum::files {

struct BankFavouriteStore {
    std::function<bool(const std::string& path)> has;
    std::function<void(const std::string& path, bool on)> set;
    bool ready() const { return has && set; }
};

inline BankFavouriteStore& bankFavourites() {
    static BankFavouriteStore store;
    return store;
}

inline bool bankRowHearted(const BankRow& row, const BankFavouriteStore& store) {
    return store.ready() && !row.file.empty() && !row.missing && row.source != BankSource::Factory;
}

inline void markBankFavourites(std::vector<BankRow>& rows, const BankFavouriteStore& store) {
    for (auto& row : rows) row.favourite = bankRowHearted(row, store) && store.has(row.file);
}

inline bool toggleBankFavourite(std::vector<BankRow>& rows, const std::string& ref, const BankFavouriteStore& store) {
    for (auto& row : rows) {
        if (row.ref != ref) continue;
        if (!bankRowHearted(row, store)) return false;
        row.favourite = !row.favourite;
        store.set(row.file, row.favourite);
        return true;
    }
    return false;
}

}
