// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include <juce_core/juce_core.h>

namespace hum {

class FolderAsk {
public:
    using Done = std::function<void(juce::String)>;
    static constexpr int kAnswerWithinMs = 45000;

    ~FolderAsk();

    bool open() const { return open_; }
    void begin() { open_ = true; }
    std::optional<juce::String> takeKept() { return std::exchange(kept_, std::nullopt); }
    void wait(Done done, int withinMs);
    void settle(const juce::String& answer);

private:
    struct Waiter {
        Done done;
        bool answered = false;
    };

    static juce::String stillOpen();

    std::vector<std::shared_ptr<Waiter>> waiters_;
    std::optional<juce::String> kept_;
    bool open_ = false;
    std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
};

}
