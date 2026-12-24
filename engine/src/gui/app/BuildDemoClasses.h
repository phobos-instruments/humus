// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <string>
#include <vector>

#include "gui/editor/SizeChoices.h"

namespace hum::builddemo {

std::string pickerClassFor(const std::string& savedClass);
bool isOutboard(const std::string& savedClass);
bool reachesBySize(const std::string& pickerClass, const std::string& savedClass);
std::vector<sizes::Pick> changedSizes(const std::string& pickerClass, const std::string& savedClass);

}
