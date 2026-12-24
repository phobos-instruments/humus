// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace hum {

class ActionArgs {
public:
    void setNumber(const std::string& key, double value) { numbers_[key] = value; }
    void setText(const std::string& key, const std::string& text) { texts_[key] = text; }

    bool has(const std::string& key) const { return numbers_.count(key) > 0 || texts_.count(key) > 0; }
    double number(const std::string& key, double fallback = 0.0) const {
        const auto it = numbers_.find(key);
        return it == numbers_.end() ? fallback : it->second;
    }
    bool flag(const std::string& key, bool fallback = false) const {
        return has(key) ? number(key) >= 0.5 : fallback;
    }
    std::string text(const std::string& key, const std::string& fallback = {}) const {
        const auto it = texts_.find(key);
        return it == texts_.end() ? fallback : it->second;
    }

private:
    std::map<std::string, double> numbers_;
    std::map<std::string, std::string> texts_;
};

class ActionBox {
public:
    virtual ~ActionBox() = default;
    virtual double param(const std::string& name) const = 0;
};

struct ActionAnswer {
    std::string refused;
    std::string said;
    std::vector<std::pair<std::string, double>> setParams;
    std::vector<std::pair<std::string, double>> numbers;
    std::vector<std::pair<std::string, std::string>> texts;

    static ActionAnswer refuse(std::string why) {
        ActionAnswer a;
        a.refused = std::move(why);
        return a;
    }
    static ActionAnswer unknown(const std::string& name) { return refuse("no action named '" + name + "'"); }
};

class Actions {
public:
    virtual ~Actions() = default;
    virtual ActionAnswer runAction(const std::string& name, const ActionArgs& args, const ActionBox& box) = 0;
};

}
