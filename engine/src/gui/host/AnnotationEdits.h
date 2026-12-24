// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "core/annotations/Annotation.h"

namespace hum {

class AnnotationEdits {
public:
    virtual ~AnnotationEdits() = default;

    virtual std::string add(AnnotationModel a) = 0;
    virtual bool edit(const AnnotationModel& a) = 0;
    virtual int remove(const std::vector<std::string>& ids) = 0;
    virtual bool restack(const std::string& id, bool front) = 0;
    virtual bool place(const std::string& id, int x, int y, int w, int h) = 0;
};

}
