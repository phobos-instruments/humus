// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/editor/juce/BankStep.h"

#include "gui/editor/BankSlotSpec.h"
#include "gui/editor/BrickBindings.h"
#include "gui/editor/juce/JuceBankShelf.h"

namespace hum::banksteps {

bool step(ModelHost& host, const std::string& organism, const std::string& param, int direction) {
    const auto* cm = host.model().byName(organism);
    if (cm == nullptr || direction == 0) return false;
    const auto spec = layoutSpecFor(cm->displayClass);
    for (const auto& c : spec.controls) {
        if (!isSteppedBank(c) || c.param != param) continue;
        JuceBankShelf shelf(steppedBankSlot(c));
        files::BankSlotModel bank(host, shelf, organism, param, Bindings(spec, c).assignment(bind::kSelect));
        return bank.step(direction);
    }
    return false;
}

}
