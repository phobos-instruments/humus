// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <utility>

namespace hum {

class SharedString {
public:
    SharedString() = default;
    SharedString& operator=(std::string s) {
        p_ = std::make_shared<const std::string>(std::move(s));
        return *this;
    }
    bool empty() const { return p_ == nullptr || p_->empty(); }
    const std::string& str() const {
        static const std::string kEmpty;
        return p_ != nullptr ? *p_ : kEmpty;
    }
    operator const std::string&() const { return str(); }
    const void* identity() const { return p_.get(); }
    std::size_t sharedBytes() const {
        return p_ == nullptr ? 0 : p_->size() / (std::size_t) std::max<long>(1, p_.use_count());
    }
    bool operator==(const SharedString& o) const { return p_ == o.p_ || str() == o.str(); }
    bool operator!=(const SharedString& o) const { return !(*this == o); }

private:
    std::shared_ptr<const std::string> p_;
};

}
