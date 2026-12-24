// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <functional>
#include <set>
#include <tuple>
#include <utility>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/assistant/TextSpan.h"
#include "gui/assistant/TranscriptLayout.h"
#include "gui/assistant/TranscriptPaint.h"
#include "gui/assistant/TranscriptLines.h"
#include "gui/common/Localisation.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

class AssistantTranscript : public juce::Component {
public:
    using Voice = transcript::Voice;
    using Say = transcript::Say;
    using Fold = transcript::Fold;
    using Room = transcript::Room;

    struct Caret {
        int say = 0, line = 0, ch = 0;
        bool operator<(const Caret& o) const {
            return std::tie(say, line, ch) < std::tie(o.say, o.line, o.ch);
        }
        bool operator==(const Caret& o) const {
            return std::tie(say, line, ch) == std::tie(o.say, o.line, o.ch);
        }
    };

    AssistantTranscript() {
        setWantsKeyboardFocus(true);
        setMouseCursor(juce::MouseCursor::IBeamCursor);
    }

    std::function<void(const juce::String&)> onCopy = [](const juce::String& text) {
        juce::SystemClipboard::copyTextToClipboard(text);
    };

    void say(const juce::String& role, const juce::String& text) {
        const auto trimmed = text.trimEnd();
        if (trimmed.isEmpty()) return;
        Say s;
        s.voice = transcript::voiceOf(role);
        s.raw = trimmed;
        s.lines = transcript::build(s.voice, trimmed);
        says_.push_back(std::move(s));
        layoutTo(getWidth());
    }

    void clear() {
        says_.clear();
        open_.clear();
        anchor_ = head_ = {};
        layoutTo(getWidth());
    }

    void setWorking(bool working) {
        if (working == working_) return;
        working_ = working;
        layoutTo(getWidth());
    }

    bool asked() const {
        return std::any_of(says_.begin(), says_.end(), [](const Say& s) { return s.voice == Voice::You; });
    }

    void layoutTo(int width) {
        folds_ = transcript::foldsOf(says_, open_, working_);
        const float tall = transcript::layOut(says_, folds_, (float) width);
        setSize(width, (int) std::max(tall, 10.0f));
        repaint();
    }

    void toggleFold(int index) {
        if (index < 0 || index >= (int) folds_.size()) return;
        const int first = folds_[(size_t) index].first;
        if (!open_.erase(first)) open_.insert(first);
        layoutTo(getWidth());
    }

    void resized() override {
        if (getWidth() != laidOutAt_) {
            laidOutAt_ = getWidth();
            layoutTo(getWidth());
        }
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(Palette::background);
        const auto from = std::min(anchor_, head_), to = std::max(anchor_, head_);
        for (const auto& f : folds_) transcript::paintFold(g, f, says_);
        for (int i = 0; i < (int) says_.size(); ++i) {
            const auto& s = says_[(size_t) i];
            if (s.hidden) continue;
            transcript::paintBox(g, s);
            for (int l = 0; l < (int) s.lines.size(); ++l) {
                const auto& line = s.lines[(size_t) l];
                const float wide = line.layout.getWidth();
                if (line.code) {
                    g.setColour(Palette::panelLight.withAlpha(alpha::mid));
                    g.fillRoundedRectangle(line.at.x - 4.0f, line.at.y - 2.0f, wide + 8.0f, line.height + 4.0f, 4.0f);
                }
                g.setColour(Palette::accent.withAlpha(alpha::mid));
                for (const auto& r : textspan::rectsOf(line.layout, chosenIn(i, l, from, to)))
                    g.fillRect(r.translated(line.at.x, line.at.y));
                line.layout.draw(g, {line.at.x, line.at.y, wide, line.height});
            }
        }
    }

    Caret caretAt(juce::Point<int> p) const {
        Caret c;
        const auto at = p.toFloat();
        for (int i = 0; i < (int) says_.size(); ++i) {
            const auto& s = says_[(size_t) i];
            if (s.hidden) continue;
            c.say = i;
            if (at.y > s.top + s.height && i + 1 < (int) says_.size()) continue;
            for (int l = 0; l < (int) s.lines.size(); ++l) {
                const auto& line = s.lines[(size_t) l];
                c.line = l;
                if (at.y > line.at.y + line.height && l + 1 < (int) s.lines.size()) continue;
                c.ch = textspan::charAt(line.layout, at - line.at);
                return c;
            }
            return c;
        }
        return c;
    }

    void select(Caret from, Caret to) {
        anchor_ = from;
        head_ = to;
        repaint();
    }

    void selectAll() {
        if (says_.empty()) return;
        const int last = (int) says_.size() - 1;
        const int lastLine = (int) says_[(size_t) last].lines.size() - 1;
        select({}, {last, lastLine, lengthOf(last, lastLine)});
    }

    bool hasSelection() const { return !(anchor_ == head_); }

    juce::String selectedText() const {
        const auto from = std::min(anchor_, head_), to = std::max(anchor_, head_);
        juce::StringArray bubbles;
        for (int i = from.say; i <= to.say && i < (int) says_.size(); ++i) {
            juce::StringArray lines;
            for (int l = 0; l < (int) says_[(size_t) i].lines.size(); ++l) {
                const auto chars = chosenIn(i, l, from, to);
                if (chars.isEmpty()) continue;
                lines.add(says_[(size_t) i].lines[(size_t) l].attr.getText().substring(
                    chars.getStart(), chars.getEnd()));
            }
            if (!lines.isEmpty()) bubbles.add(lines.joinIntoString("\n"));
        }
        return bubbles.joinIntoString("\n\n");
    }

    juce::String conversationText() const {
        juce::StringArray parts;
        for (const auto& s : says_) parts.add(transcript::spoken(s));
        return parts.joinIntoString("\n\n");
    }

    void copySelection() { if (onCopy && hasSelection()) onCopy(selectedText()); }
    void copyConversation() { if (onCopy) onCopy(conversationText()); }

    void mouseDown(const juce::MouseEvent& e) override {
        grabKeyboardFocus();
        if (e.mods.isPopupMenu()) { showMenu(); return; }
        for (int f = 0; f < (int) folds_.size(); ++f)
            if (folds_[(size_t) f].row.contains(e.position)) { toggleFold(f); return; }
        const auto at = caretAt(e.getPosition());
        if (e.getNumberOfClicks() >= 2) { selectBubble(at.say); return; }
        select(e.mods.isShiftDown() ? anchor_ : at, at);
    }

    void mouseMove(const juce::MouseEvent& e) override {
        const bool onFold = std::any_of(folds_.begin(), folds_.end(), [&e](const Fold& f) { return f.row.contains(e.position); });
        setMouseCursor(onFold ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::IBeamCursor);
    }

    void mouseDrag(const juce::MouseEvent& e) override {
        if (e.mods.isPopupMenu()) return;
        select(anchor_, caretAt(e.getPosition()));
        if (auto* view = findParentComponentOfClass<juce::Viewport>()) {
            const auto inView = e.getEventRelativeTo(view).getPosition();
            view->autoScroll(inView.x, inView.y, 24, 12);
        }
    }

    bool keyPressed(const juce::KeyPress& k) override {
        if (k == juce::KeyPress('c', juce::ModifierKeys::commandModifier, 0)) {
            copySelection();
            return true;
        }
        if (k == juce::KeyPress('a', juce::ModifierKeys::commandModifier, 0)) {
            selectAll();
            return true;
        }
        return false;
    }

    int countForTest() const { return (int) says_.size(); }
    int linesForTest(int index) const {
        return index >= 0 && index < (int) says_.size() ? (int) says_[(size_t) index].lines.size()
                                                        : 0;
    }
    bool codeForTest(int index, int line) const {
        if (index < 0 || index >= (int) says_.size()) return false;
        const auto& lines = says_[(size_t) index].lines;
        return line >= 0 && line < (int) lines.size() && lines[(size_t) line].code;
    }
    juce::String textForTest(int index, int line) const {
        if (index < 0 || index >= (int) says_.size()) return {};
        const auto& lines = says_[(size_t) index].lines;
        return line >= 0 && line < (int) lines.size() ? lines[(size_t) line].attr.getText()
                                                      : juce::String();
    }
    juce::Point<int> lineOriginForTest(int index, int line) const {
        return says_[(size_t) index].lines[(size_t) line].at.roundToInt();
    }
    bool hiddenForTest(int index) const { return says_[(size_t) index].hidden; }
    juce::Rectangle<int> boxForTest(int index) const { return says_[(size_t) index].box.toNearestInt(); }
    int foldsForTest() const { return (int) folds_.size(); }
    juce::String foldTextForTest(int index) const { return transcript::foldWords(folds_[(size_t) index], says_); }
    juce::Rectangle<int> foldRowForTest(int index) const { return folds_[(size_t) index].row.toNearestInt(); }

private:
    int lengthOf(int say, int line) const {
        return says_[(size_t) say].lines[(size_t) line].attr.getText().length();
    }

    juce::Range<int> chosenIn(int say, int line, Caret from, Caret to) const {
        if (says_[(size_t) say].hidden) return {};
        const Caret start{say, line, 0}, end{say, line, lengthOf(say, line)};
        if (end < from || to < start) return {};
        return {from < start ? 0 : from.ch, to < end ? to.ch : end.ch};
    }

    void selectBubble(int say) {
        if (say < 0 || say >= (int) says_.size()) return;
        const int lastLine = (int) says_[(size_t) say].lines.size() - 1;
        select({say, 0, 0}, {say, lastLine, lengthOf(say, lastLine)});
    }

    void showMenu() {
        if (says_.empty()) return;
        juce::PopupMenu menu;
        menu.addItem(1, tr("assistant-transcript.copy", "Copy"), hasSelection());
        menu.addItem(2, tr("assistant-transcript.select-all", "Select all"));
        menu.addItem(3, tr("assistant-transcript.copy-all", "Copy the conversation"));
        juce::Component::SafePointer<AssistantTranscript> safe(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withMousePosition(), [safe](int picked) {
            if (safe == nullptr) return;
            if (picked == 1) safe->copySelection();
            if (picked == 2) safe->selectAll();
            if (picked == 3) safe->copyConversation();
        });
    }

    std::vector<Say> says_;
    std::vector<Fold> folds_;
    std::set<int> open_;
    bool working_ = false;
    Caret anchor_, head_;
    int laidOutAt_ = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AssistantTranscript)
};

}
