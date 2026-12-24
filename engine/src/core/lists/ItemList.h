// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "core/json/Json.h"
#include "hum/dsp/DspMath.h"

namespace hum::items {

inline constexpr int kNoNote = -1;
inline constexpr int kMaxItems = 64;
inline constexpr int kHighestNote = kMidiMax;
inline constexpr std::string_view kNameKey = "name";
inline constexpr std::string_view kNoteKey = "note";
inline constexpr std::string_view kIdKey = "id";

std::vector<json::Value> read(std::string_view text);
std::string write(const std::vector<json::Value>& rows);

std::string nameOf(const json::Value& row);
int noteOf(const json::Value& row);
int indexWithNote(std::string_view text, int note);
int idOf(const json::Value& row);
std::vector<int> idsOf(std::string_view text);
std::vector<int> newPlaces(const std::vector<int>& before, const std::vector<int>& after);

std::string appended(std::string_view text, const std::string& name);
std::string removed(std::string_view text, int index);
std::string moved(std::string_view text, int from, int to);
std::string renamed(std::string_view text, int index, const std::string& name);
std::string withNote(std::string_view text, int index, int note);
std::string withField(std::string_view text, int index, const std::string& key, json::Value value);

}
