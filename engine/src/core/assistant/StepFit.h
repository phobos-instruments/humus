// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <optional>
#include <string>

namespace hum::harness {

template <typename Row>
struct FittedRow {
    Row row;
    std::string said;
};

template <typename Row>
bool repeatsOnePass(const Row& given, std::size_t steps) {
    if (given.size() % steps != 0) return false;
    for (std::size_t i = steps; i < given.size(); ++i)
        if (!(given[i] == given[i % steps])) return false;
    return true;
}

template <typename Row>
std::optional<FittedRow<Row>> fitRow(const Row& given, std::size_t steps, const typename Row::value_type& rest) {
    if (given.empty() || steps == 0) return std::nullopt;
    if (given.size() == steps) return FittedRow<Row>{given, {}};
    const auto sent = std::to_string(given.size());
    const auto wanted = std::to_string(steps);
    if (given.size() < steps && steps % given.size() == 0) {
        Row row;
        while (row.size() < steps) row.insert(row.end(), given.begin(), given.end());
        return FittedRow<Row>{row, "your " + sent + " steps were repeated to fill all " + wanted};
    }
    if (given.size() < steps) {
        Row row = given;
        row.resize(steps, rest);
        return FittedRow<Row>{row, "your " + sent + " steps were padded with " + std::to_string(steps - given.size())
                                       + " rests to " + wanted};
    }
    Row row(given.begin(), given.begin() + static_cast<std::ptrdiff_t>(steps));
    if (repeatsOnePass(given, steps))
        return FittedRow<Row>{row, "your " + sent + " steps repeat one pass of " + wanted + ", so that pass was written"};
    return FittedRow<Row>{row, "only the first " + wanted + " of your " + sent + " steps were written: a longer pattern goes "
                                   "one pass to a bank, with the box's bank choice (describe) automated over the bars"};
}

}
