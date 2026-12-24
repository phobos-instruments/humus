// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "core/cords/CordShape.h"

namespace hum::xml { class Element; }

namespace hum::cords {

CordShape read(const xml::Element& cord);
void write(xml::Element& cord, const CordShape& shape);

}
