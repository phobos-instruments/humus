// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "core/json/Json.h"
#include "gui/editor/Words.h"
#include "gui/editor/lists/ItemRunner.h"
#include "gui/host/BrickHost.h"

namespace hum::lists {

inline constexpr Words kNewItem{"item-list.new-item", "{name} {number}"};
inline constexpr Words kDefaultItem{"item-list.item", "Item"};
inline constexpr Words kNextItem{"item-list.next-item", "{number}  {name}"};
inline constexpr Words kEndOfList{"item-list.end", "End of the list"};
inline constexpr Words kNothingYet{"item-list.nothing-yet", "Nothing yet"};

struct ListSetup {
    std::string organism;
    std::string listParam;
    std::string viewParam;
    std::string itemWord;
};

class ItemListModel {
public:
    ItemListModel(BrickHost& host, ListSetup setup, std::unique_ptr<ItemRunner> runner)
        : host_(host), setup_(std::move(setup)), runner_(std::move(runner)), selected_(remembered()) {}

    std::string text() const { return host_.liveParamText(setup_.organism, setup_.listParam); }
    std::vector<json::Value> rows() const;
    int count() const { return (int) rows().size(); }
    std::string name(int item) const;
    int note(int item) const;
    std::string noteLabel(int item) const;

    int selected() const;
    void select(int item);

    bool hasView() const { return !setup_.viewParam.empty(); }
    bool padsShown() const;
    void showPads(bool pads);

    void add();
    void rename(int item, const std::string& name);
    void remove(int item);
    void move(int from, int to);
    void clearNote(int item);

    ItemRunner* runner() const { return runner_.get(); }
    bool isNext(int item) const { return runner_ != nullptr && runner_->next() == item; }
    bool isLearning(int item) const { return runner_ != nullptr && runner_->learning() == item; }
    double progress(int item) const { return runner_ != nullptr ? runner_->progress(item) : -1.0; }
    bool isFlashing(int item) const { return runner_ != nullptr && runner_->flashing(item); }
    std::string target(int item) const { return runner_ != nullptr ? runner_->target(item) : std::string(); }
    std::string nextLine() const;
    const std::string& itemWord() const { return setup_.itemWord; }
    void fire(int item) { if (runner_ != nullptr) runner_->fire(item); }
    void learn(int item);

    const std::string& organism() const { return setup_.organism; }

private:
    void write(const std::string& text);
    std::string freshName() const;
    int remembered() const;

    BrickHost& host_;
    ListSetup setup_;
    std::unique_ptr<ItemRunner> runner_;
    int selected_ = 0;
};

}
