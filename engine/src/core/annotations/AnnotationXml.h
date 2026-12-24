// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <vector>

#include "core/annotations/Annotation.h"

namespace hum::xml { class Element; }

namespace hum::annotation {

void read(const xml::Element& root, std::vector<AnnotationModel>& out);
void write(xml::Element& root, const std::vector<AnnotationModel>& list);

}
