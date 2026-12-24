// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "core/annotations/Annotation.h"

namespace hum::annotation {

using List = std::vector<AnnotationModel>;

std::string nextId(const List& list, AnnotationKind kind);
AnnotationModel* find(List& list, const std::string& id);
const AnnotationModel* find(const List& list, const std::string& id);

void movePod(List& list, const std::string& from, const std::string& to);
void erasePod(List& list, const std::string& pod);
void rehomeOrphans(List& list, const std::function<bool(const std::string&)>& podExists);

bool restack(List& list, const std::string& id, bool front);
void fillAlone(List& list, const std::string& id);
void oneFillPerPod(List& list);
void renameSource(List& list, const std::string& from, const std::string& to);
int dropVideosWithout(List& list, const std::function<bool(const std::string&)>& nodeExists);
std::string clampText(const std::string& text);
std::string colourRole(const std::string& name);
std::pair<int, int> fitSize(int width, int height, int maxSide);
void normalise(AnnotationModel& a);

}
