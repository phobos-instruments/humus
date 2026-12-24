// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/lists/ItemList.h"

#include <algorithm>
#include <cstddef>
#include <set>
#include <utility>

namespace hum::items {

namespace {

bool inRange(const std::vector<json::Value>& rows, int index) {
    return index >= 0 && index < (int) rows.size();
}

int givenId(const json::Value& row) {
    return row[kIdKey].isNumber() ? row[kIdKey].integer() : 0;
}

void stampIds(std::vector<json::Value>& rows) {
    std::set<int> used;
    std::vector<bool> kept(rows.size(), false);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const int id = givenId(rows[i]);
        kept[i] = id > 0 && used.insert(id).second;
    }
    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (kept[i]) continue;
        const int place = (int) i + 1;
        const int id = used.count(place) == 0 ? place : *used.rbegin() + 1;
        used.insert(id);
        rows[i].set(std::string(kIdKey), json::Value::fromInt(id));
    }
}

int freshId(const std::vector<json::Value>& rows) {
    int highest = 0;
    for (const auto& row : rows) highest = std::max(highest, givenId(row));
    return highest + 1;
}

std::string cleanName(const std::string& name) {
    std::string out;
    for (const char c : name) out.push_back(c == '\n' || c == '\r' || c == '\t' ? ' ' : c);
    return out;
}

}

std::vector<json::Value> read(std::string_view text) {
    std::vector<json::Value> rows;
    const auto parsed = json::parse(text);
    if (!parsed.isArray()) return rows;
    for (const auto& item : parsed.items())
        if (item.isObject() && (int) rows.size() < kMaxItems) rows.push_back(item);
    stampIds(rows);
    return rows;
}

std::string write(const std::vector<json::Value>& rows) {
    return json::write(json::Value::fromItems(rows));
}

std::string nameOf(const json::Value& row) {
    return row[kNameKey].isString() ? row[kNameKey].text() : std::string{};
}

int noteOf(const json::Value& row) {
    if (!row[kNoteKey].isNumber()) return kNoNote;
    const int note = row[kNoteKey].integer();
    return note >= 0 && note <= kHighestNote ? note : kNoNote;
}

int idOf(const json::Value& row) { return givenId(row); }

std::vector<int> idsOf(std::string_view text) {
    std::vector<int> ids;
    for (const auto& row : read(text)) ids.push_back(idOf(row));
    return ids;
}

std::vector<int> newPlaces(const std::vector<int>& before, const std::vector<int>& after) {
    std::vector<int> places;
    for (const int id : before) {
        const auto at = std::find(after.begin(), after.end(), id);
        places.push_back(at == after.end() ? -1 : (int) (at - after.begin()));
    }
    return places;
}

int indexWithNote(std::string_view text, int note) {
    if (note < 0) return -1;
    const auto rows = read(text);
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (noteOf(rows[i]) == note) return (int) i;
    return -1;
}

std::string appended(std::string_view text, const std::string& name) {
    auto rows = read(text);
    if ((int) rows.size() >= kMaxItems) return std::string(text);
    json::Value row = json::Value::fromMembers({});
    row.set(std::string(kIdKey), json::Value::fromInt(freshId(rows)));
    row.set(std::string(kNameKey), json::Value::fromString(cleanName(name)));
    rows.push_back(std::move(row));
    return write(rows);
}

std::string removed(std::string_view text, int index) {
    auto rows = read(text);
    if (!inRange(rows, index)) return std::string(text);
    rows.erase(rows.begin() + index);
    return write(rows);
}

std::string moved(std::string_view text, int from, int to) {
    auto rows = read(text);
    if (!inRange(rows, from) || !inRange(rows, to) || from == to) return std::string(text);
    auto row = rows[(std::size_t) from];
    rows.erase(rows.begin() + from);
    rows.insert(rows.begin() + to, std::move(row));
    return write(rows);
}

std::string renamed(std::string_view text, int index, const std::string& name) {
    return withField(text, index, std::string(kNameKey), json::Value::fromString(cleanName(name)));
}

std::string withNote(std::string_view text, int index, int note) {
    auto rows = read(text);
    if (!inRange(rows, index)) return std::string(text);
    const bool clearing = note < 0 || note > kHighestNote;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const bool target = (int) i == index;
        if (target) rows[i].set(std::string(kNoteKey), clearing ? json::Value{} : json::Value::fromInt(note));
        else if (!clearing && noteOf(rows[i]) == note) rows[i].set(std::string(kNoteKey), json::Value{});
    }
    return write(rows);
}

std::string withField(std::string_view text, int index, const std::string& key, json::Value value) {
    auto rows = read(text);
    if (!inRange(rows, index)) return std::string(text);
    rows[(std::size_t) index].set(key, std::move(value));
    return write(rows);
}

}
