// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

#include "gui/host/BrickHost.h"

namespace hum::grids::stepshape {

inline constexpr const char* kCountTarget = "Step Count";

bool hasRow(const std::string& cls);
int rateCount();
std::string rateLabel(int choice);
std::string rateUnit(int choice);
int rateChoiceOf(const std::string& resolution);

int stepCount(BrickHost& host, const std::string& name);
bool setStepCount(BrickHost& host, const std::string& name, int steps);
bool stepBy(BrickHost& host, const std::string& name, int by);
int rateChoice(BrickHost& host, const std::string& name);
bool setRate(BrickHost& host, const std::string& name, int choice);

}
