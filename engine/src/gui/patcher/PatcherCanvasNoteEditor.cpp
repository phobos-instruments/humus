// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/PatcherCanvas.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <utility>

#include "core/annotations/Annotations.h"
#include "gui/common/NoteText.h"
#include "gui/patcher/AnnotationPainter.h"
#include "gui/style/Contrast.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

juce::String withoutSoftBreaks(const juce::String& text) {
    return text.removeCharacters(juce::String::charToString(notetext::kSoftBreak));
}

juce::String firstChars(const juce::String& text, int count) {
    int end = 0;
    for (int taken = 0; end < text.length() && taken < count; ++end)
        if (text[end] != notetext::kSoftBreak) ++taken;
    return text.substring(0, end);
}

juce::String lastWordOf(const juce::String& text) {
    auto p = text.getCharPointer();
    auto wordStart = p;
    while (!p.isEmpty())
        if (juce::CharacterFunctions::isWhitespace(p.getAndAdvance())) wordStart = p;
    return juce::String(wordStart);
}

class NoteInput final : public juce::TextEditor::InputFilter {
public:
    float width = 1.0f;

    juce::String filterNewText(juce::TextEditor& ed, const juce::String& typed) override {
        const auto text = ed.getText();
        const auto chosen = ed.getHighlightedRegion();
        const int start = chosen.isEmpty() ? ed.getCaretPosition() : chosen.getStart();
        const float lead = juce::GlyphArrangement::getStringWidth(ed.getFont(), lastWordOf(text.substring(0, start)));
        const int kept = withoutSoftBreaks(text).length() - withoutSoftBreaks(text.substring(chosen.getStart(), chosen.getEnd())).length();
        const auto plain = typed.replace("\r\n", "\n").replaceCharacter(notetext::kSoftBreak, '\n');
        const auto broken = notetext::breakLongWords(plain, ed.getFont(), width, lead, notetext::kSoftBreak);
        return firstChars(broken, (int) annotation::kNoteMaxChars - kept);
    }
};

class NoteField final : public juce::TextEditor {
public:
    std::function<bool(const juce::KeyPress&)> onKey;
    NoteInput input;

    NoteField() { setInputFilter(&input, false); }

    bool keyPressed(const juce::KeyPress& key) override {
        if (onKey && onKey(key)) return true;
        return juce::TextEditor::keyPressed(key);
    }
};

class NoteGrip final : public juce::Component {
public:
    std::function<void()> onPress;
    std::function<void(juce::Point<int>)> onDrag;
    std::function<void()> onRelease;

    NoteGrip() {
        setWantsKeyboardFocus(false);
        setMouseClickGrabsKeyboardFocus(false);
        setMouseCursor(juce::MouseCursor::BottomRightCornerResizeCursor);
    }

    void paint(juce::Graphics& g) override {
        AnnotationPainter::drawGrip(g, getLocalBounds().toFloat().getCentre(), AnnotationPainter::kGripDrawn, 1.5f);
    }
    void mouseDown(const juce::MouseEvent&) override {
        if (onPress) onPress();
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (onDrag) onDrag(e.getScreenPosition() - e.getMouseDownScreenPosition());
    }
    void mouseUp(const juce::MouseEvent&) override {
        if (onRelease) onRelease();
    }
};

void rebreakAtItsWidth(NoteField& field) {
    const auto text = field.getText();
    const int caret = withoutSoftBreaks(text.substring(0, field.getCaretPosition())).length();
    const auto again = notetext::breakLongWords(withoutSoftBreaks(text), field.getFont(), field.input.width, 0.0f,
                                                notetext::kSoftBreak);
    if (again == text) return;
    field.setText(again, false);
    field.setCaretPosition(firstChars(again, caret).length());
}

template <typename T>
void releaseLater(std::unique_ptr<T>& held) {
    if (held == nullptr) return;
    if (auto* parent = held->getParentComponent()) parent->removeChildComponent(held.get());
    juce::MessageManager::callAsync([gone = std::shared_ptr<T>(std::move(held))] {});
}

}

PatcherCanvas::~PatcherCanvas() { closeNoteEditor(true); }

void PatcherCanvas::startNewNote(juce::Point<int> at) {
    AnnotationModel a;
    a.pod = scope_;
    a.x = at.x;
    a.y = at.y;
    a.w = annotation::kNoteDefaultWidth;
    a.card = true;
    openEditorFor(a);
}

void PatcherCanvas::openNoteEditor(const std::string& id) {
    const auto* a = annotation::find(host_.model().annotations, id);
    if (a == nullptr || !a->isNote()) return;
    openEditorFor(*a);
}

void PatcherCanvas::openEditorFor(const AnnotationModel& a) {
    closeNoteEditor(true);
    editing_ = a;
    editingNote_ = a.id;
    editingWasNew_ = a.id.empty();
    noteEdited_ = false;
    host_.beginUndoGroup();
    auto field = std::make_unique<NoteField>();
    field->setMultiLine(true, true);
    field->setReturnKeyStartsNewLine(true);
    field->setPopupMenuEnabled(false);
    field->setScrollbarsShown(false);
    field->setBorder({});
    const int pad = notetext::padding(a.card);
    field->setIndents(pad, pad);
    field->setFont(notetext::font(a.size));
    field->setJustification(notetext::justification(a.align));
    const auto over = a.card ? AnnotationPainter::cardFill(a.colour) : Palette::background;
    field->setColour(juce::TextEditor::backgroundColourId, over);
    field->setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    field->setColour(juce::TextEditor::focusedOutlineColourId, Palette::accent);
    field->setColour(juce::TextEditor::textColourId, contrast::lifted(over, AnnotationPainter::roleColour(a.colour)));
    field->input.width = notetext::textWidth(a);
    field->setSize(std::max(annotation::kNoteMinWidth, a.w), notetext::boxHeight(a));
    field->setText(notetext::breakLongWords(juce::String::fromUTF8(a.text.c_str()), notetext::font(a.size),
                                            notetext::textWidth(a), 0.0f, notetext::kSoftBreak),
                   false);
    field->onKey = [this](const juce::KeyPress& key) {
        if (key == juce::KeyPress::escapeKey) {
            closeNoteEditor(false);
            return true;
        }
        if (key.getKeyCode() == juce::KeyPress::returnKey && key.getModifiers().isCommandDown()) {
            closeNoteEditor(true);
            return true;
        }
        return false;
    };
    field->onTextChange = [this] { noteTyped(); };
    field->onFocusLost = [safe = juce::Component::SafePointer<PatcherCanvas>(this), gen = ++noteEditorGen_] {
        juce::MessageManager::callAsync([safe, gen] {
            if (safe != nullptr && safe->noteEditorGen_ == gen) safe->closeNoteEditor(true);
        });
    };
    noteField_ = std::move(field);
    addAndMakeVisible(*noteField_);
    auto grip = std::make_unique<NoteGrip>();
    grip->onPress = [this] {
        noteGripFrom_ = {editing_.x, editing_.y, std::max(annotation::kNoteMinWidth, editing_.w),
                         noteField_ != nullptr ? noteField_->getHeight() : notetext::boxHeight(editing_)};
    };
    grip->onDrag = [this](juce::Point<int> d) { resizeEditingNote(d); };
    grip->onRelease = [this] {
        if (auto* field = dynamic_cast<NoteField*>(noteField_.get())) rebreakAtItsWidth(*field);
        placeNoteEditor();
    };
    noteGrip_ = std::move(grip);
    addAndMakeVisible(*noteGrip_);
    updateContentSize();
    noteField_->grabKeyboardFocus();
    noteField_->moveCaretToEnd();
    refresh();
}

void PatcherCanvas::noteTyped() {
    if (noteField_ == nullptr) return;
    editing_.text = annotation::clampText(withoutSoftBreaks(noteField_->getText()).toStdString());
    if (editing_.id.empty()) {
        if (editing_.text.empty()) return;
        editing_.id = host_.annotations().add(editing_);
        editingNote_ = editing_.id;
        noteSelection_ = {editing_.id};
        noteEdited_ = true;
    } else if (const auto* now = annotation::find(host_.model().annotations, editing_.id);
               now != nullptr && now->text != editing_.text) {
        auto changed = *now;
        changed.text = editing_.text;
        host_.annotations().edit(changed);
        noteEdited_ = true;
    }
    placeNoteEditor();
}

void PatcherCanvas::placeNoteEditor() {
    if (noteField_ == nullptr) return;
    auto shown = editing_;
    shown.w = std::max(annotation::kNoteMinWidth, shown.w);
    if (auto* field = dynamic_cast<NoteField*>(noteField_.get())) field->input.width = notetext::textWidth(shown);
    noteField_->setSize(shown.w, std::max(1, noteField_->getHeight()));
    const int pad = notetext::padding(shown.card);
    const int oneLine = (int) std::ceil(notetext::font(shown.size).getHeight()) + 2 * pad;
    noteField_->setBounds(shown.x, shown.y, shown.w, std::max({shown.h, oneLine, noteField_->getTextHeight() + pad}));
    noteField_->setTransform(juce::AffineTransform::scale(zoom()));
    if (noteGrip_ == nullptr) return;
    const int side = (int) AnnotationPainter::kGripHit;
    noteGrip_->setBounds(juce::Rectangle<int>(side, side).withCentre(noteField_->getBoundsInParent().getBottomRight()));
}

void PatcherCanvas::resizeEditingNote(juce::Point<int> screenDelta) {
    if (noteField_ == nullptr || noteGripFrom_.isEmpty()) return;
    const float z = std::max(0.01f, zoom());
    const int w = std::clamp(noteGripFrom_.getWidth() + juce::roundToInt(screenDelta.x / z), annotation::kNoteMinWidth,
                             annotation::kNoteMaxWidth);
    const int h = std::clamp(noteGripFrom_.getHeight() + juce::roundToInt(screenDelta.y / z), 0,
                             annotation::kNoteMaxHeight);
    if (w == editing_.w && h == editing_.h) return;
    editing_.w = w;
    editing_.h = h;
    if (const auto* now = annotation::find(host_.model().annotations, editing_.id); now != nullptr) {
        auto changed = *now;
        changed.w = w;
        changed.h = h;
        host_.annotations().edit(changed);
        noteEdited_ = true;
    }
    placeNoteEditor();
    updateContentSize();
    refresh();
}

void PatcherCanvas::closeNoteEditor(bool keep) {
    if (noteField_ == nullptr) return;
    releaseLater(noteGrip_);
    noteGripFrom_ = {};
    auto field = std::move(noteField_);
    field->onFocusLost = nullptr;
    field->onTextChange = nullptr;
    ++noteEditorGen_;
    removeChildComponent(field.get());
    const auto id = editing_.id;
    editingNote_.clear();
    if (keep && editingWasNew_ && editing_.text.empty()) keep = false;
    if (keep && !id.empty() && editing_.text.empty()) {
        host_.annotations().remove({id});
        noteSelection_.erase(id);
    }
    host_.endUndoGroup();
    if (!keep && noteEdited_) {
        host_.undo();
        noteSelection_.clear();
    }
    noteEdited_ = false;
    editing_ = {};
    juce::MessageManager::callAsync([held = std::shared_ptr<juce::TextEditor>(std::move(field))] {});
    updateContentSize();
    refresh();
}

void PatcherCanvas::contentResized() { placeNoteEditor(); }

bool PatcherCanvas::keyWhileEditingNote(const juce::KeyPress& k) {
    if (!k.getModifiers().isCommandDown()) return true;
    const auto key = juce::CharacterFunctions::toLowerCase((juce::juce_wchar) k.getKeyCode());
    if (!juce::String("snoqw,").containsChar(key)) return true;
    closeNoteEditor(true);
    return false;
}

}
