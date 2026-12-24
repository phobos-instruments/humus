// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "core/annotations/Annotations.h"
#include "gui/host/AnnotationEdits.h"

namespace hum {

class BrickHost;
class HostDocument;

class AnnotationDesk final : public AnnotationEdits {
public:
    AnnotationDesk(BrickHost& host, HostDocument& doc) : host_(host), doc_(doc) {}

    std::string add(AnnotationModel a) override;
    bool edit(const AnnotationModel& a) override;
    int remove(const std::vector<std::string>& ids) override;
    bool restack(const std::string& id, bool front) override;
    bool place(const std::string& id, int x, int y, int w, int h) override;
    void tidy();

private:
    annotation::List& list();
    BrickHost& host_;
    HostDocument& doc_;
};

}
