// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/BounceWindow.h"

#include <algorithm>
#include <cstddef>
#include <initializer_list>

#include "gui/common/Localisation.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

constexpr float kLabelFont = 13.5f;
constexpr float kNoteFont = 12.5f;
constexpr int kTextX = 8;
constexpr int kRangeCounted = 4;
constexpr int kRangeLoop = 2;
constexpr int kRangeSelection = 3;
constexpr int kDefaultBars = 8;

juce::String songOf(const BounceOffer& offer) {
    return offer.song.isNotEmpty() ? offer.song : tr("bounce.untitled", "Untitled");
}

bool pictureOffered(const BounceOffer& offer) {
    return !offer.videoNodes.empty() && videoKindAvailable(VideoKind::H264);
}

juce::String whyNoPicture(const BounceOffer& offer) {
    if (!videoKindAvailable(VideoKind::H264)) return tr("bounce.why-no-encoder", "This build has no video encoder");
    if (offer.cameraOnly) return tr("bounce.why-camera", "A camera has no timeline to render");
    return tr("bounce.why-no-output", "No video output in this patch");
}

}

BounceWindow::BounceWindow(BounceOffer offer)
    : offer_(std::move(offer)),
      banner_(songOf(offer_).toStdString(), songOf(offer_), {}),
      audio_(tr("bounce.audio", "Audio")),
      video_(tr("bounce.video", "Video")),
      midi_(tr("bounce.midi", "MIDI")),
      quality_({tr("bounce.draft", "Draft"), tr("bounce.good", "Good"), tr("bounce.high", "High"),
                tr("bounce.highest", "Highest")}),
      choose_(tr("bounce.choose", "Choose..."), SheetButton::Weight::Quiet),
      stop_(tr("bounce.cancel", "Cancel")),
      go_(tr("bounce.bounce", "Bounce"), SheetButton::Weight::Lead),
      where_(offer_.folder) {
    addAndMakeVisible(banner_);
    setUpRows();
    setUpWhere();
    stop_.onClick = [this] { if (onCancel) onCancel(); };
    go_.onClick = [this] { if (onBounce) onBounce(wants()); };
    addAndMakeVisible(stop_);
    addAndMakeVisible(go_);
    setSize(kWidth, preferredHeight());
    refresh();
}

BounceWindow::~BounceWindow() = default;

void BounceWindow::setUpRows() {
    const bool picture = pictureOffered(offer_);
    tick(audio_, offer_.hasSound);
    tick(video_, picture);
    tick(midi_, offer_.hasNotes);
    audio_.setToggleState(offer_.hasSound, juce::dontSendNotification);
    video_.setToggleState(picture, juce::dontSendNotification);

    juce::StringArray sounds;
    for (const auto& kind : receipt::soundKinds()) sounds.add(kind.label);
    choice(sound_, sounds, 1);
    juce::StringArray rates;
    for (int i = 0; i < kMp3RateSteps; ++i) rates.add(receipt::mp3RateLabel(i));
    choice(mp3_, rates, 1);
    juce::StringArray outs;
    for (const auto& n : offer_.videoNodes) outs.add(juce::String(n));
    choice(out_, outs, 1);
    choice(size_, {"1920 x 1080", "1280 x 720", "960 x 540", "640 x 360"}, 2);
    choice(fps_, {"60 fps", "30 fps", "25 fps", "24 fps"}, 2);
    quality_.setChosen(2);
    quality_.onPick = [this](int index) {
        quality_.setChosen(index);
        refresh();
    };
    addAndMakeVisible(quality_);
    label(pictureLabel_, tr("bounce.picture", "Picture"));
    label(qualityLabel_, tr("bounce.quality", "Quality"));
    for (auto* c : std::initializer_list<juce::Component*>{&out_, &size_, &fps_, &quality_, &pictureLabel_, &qualityLabel_})
        c->setVisible(picture);

    note(audioNote_);
    note(videoNote_);
    note(midiNote_);
    videoNote_.setText(picture ? juce::String() : whyNoPicture(offer_), juce::dontSendNotification);
    videoNote_.setVisible(!picture);
    midiNote_.setText(offer_.hasNotes ? tr("receipt.notes", "The notes, as a MIDI file.")
                                      : tr("bounce.why-no-notes", "No notes to write"),
                      juce::dontSendNotification);
}

void BounceWindow::setUpWhere() {
    choice(range_, {tr("bounce.whole-song", "Whole song"), tr("bounce.the-loop", "The loop"),
                    tr("bounce.the-selection", "The selection"), tr("bounce.from-the-start", "From the start")},
           1);
    range_.setItemEnabled(kRangeLoop, offer_.loopTo > offer_.loopFrom);
    range_.setItemEnabled(kRangeSelection, offer_.selectTo > offer_.selectFrom);
    if (offer_.loopTo <= offer_.loopFrom)
        range_.changeItemText(kRangeLoop, tr("bounce.the-loop", "The loop") + " - " + tr("bounce.no-loop", "none set"));
    if (offer_.selectTo <= offer_.selectFrom)
        range_.changeItemText(kRangeSelection, tr("bounce.the-selection", "The selection") + " - "
                                                   + tr("bounce.no-selection", "nothing selected"));

    field(bars_);
    bars_.setText(juce::String(kDefaultBars), juce::dontSendNotification);
    bars_.setInputRestrictions(3, "0123456789");
    bars_.setJustification(juce::Justification::centred);
    bars_.setIndents(0, 0);
    bars_.onTextChange = [this] { refresh(); };
    note(barsLabel_);
    barsLabel_.setText(tr("bounce.bars", "bars"), juce::dontSendNotification);

    field(folder_);
    folder_.setReadOnly(true);
    folder_.setCaretVisible(false);
    folder_.setText(where_.getFullPathName(), juce::dontSendNotification);
    folder_.setTooltip(where_.getFullPathName());
    choose_.onClick = [this] { pickFolder(); };
    addAndMakeVisible(choose_);

    field(name_);
    name_.setText(offer_.stem, juce::dontSendNotification);
    name_.onTextChange = [this] { refresh(); };
    note(extension_);
    extension_.setJustificationType(juce::Justification::centredRight);
    extension_.setInterceptsMouseClicks(false, false);

    label(rangeLabel_, tr("bounce.length", "Length"));
    label(folderLabel_, tr("bounce.save-to", "Save to"));
    label(nameLabel_, tr("bounce.name", "Name"));
}

BounceWants BounceWindow::wants() const {
    BounceWants w;
    w.audio = audio_.isEnabled() && audio_.getToggleState();
    w.video = video_.isEnabled() && video_.getToggleState();
    w.midi = midi_.isEnabled() && midi_.getToggleState();
    const auto kinds = receipt::soundKinds();
    w.soundKind = kinds[(size_t) juce::jlimit(0, (int) kinds.size() - 1, sound_.getSelectedItemIndex())].extension;
    w.mp3Rate = juce::jlimit(0, kMp3RateSteps - 1, mp3_.getSelectedItemIndex());
    if (!offer_.videoNodes.empty())
        w.videoNode = offer_.videoNodes[(size_t) juce::jlimit(0, (int) offer_.videoNodes.size() - 1,
                                                              out_.getSelectedItemIndex())];
    w.kind = VideoKind::H264;
    w.quality = kQualityCrf[juce::jlimit(0, kQualitySteps - 1, quality_.chosen())];
    const int wide[4] = {1920, 1280, 960, 640};
    const int tall[4] = {1080, 720, 540, 360};
    const int pick = juce::jlimit(0, 3, size_.getSelectedItemIndex());
    w.width = wide[pick];
    w.height = tall[pick];
    w.fps = fps_.getText().getDoubleValue();
    switch (range_.getSelectedId()) {
        case kRangeLoop: w.fromBeat = offer_.loopFrom; w.toBeat = offer_.loopTo; break;
        case kRangeSelection: w.fromBeat = offer_.selectFrom; w.toBeat = offer_.selectTo; break;
        case kRangeCounted:
            w.fromBeat = 0.0;
            w.toBeat = std::max(1.0, bars_.getText().getDoubleValue()) * 4.0;
            break;
        default: w.fromBeat = 0.0; w.toBeat = offer_.songEndBeat; break;
    }
    w.folder = where_;
    w.stem = name_.getText().trim();
    return w;
}

void BounceWindow::refresh() {
    const auto w = wants();
    for (auto* c : std::initializer_list<juce::Component*>{&out_, &size_, &fps_, &quality_, &pictureLabel_, &qualityLabel_})
        c->setEnabled(w.video);
    const bool inside = w.video && w.audio;
    sound_.setVisible(audio_.isEnabled() && !inside);
    sound_.setEnabled(w.audio);
    mp3_.setVisible(sound_.isVisible() && w.audio && w.soundKind == "mp3");
    audioNote_.setText(!audio_.isEnabled() ? tr("bounce.why-no-sound", "Nothing in this patch reaches the master")
                       : inside            ? tr("bounce.audio-inside", "Goes inside the video")
                                           : juce::String(),
                       juce::dontSendNotification);
    audioNote_.setVisible(!sound_.isVisible());
    const bool counted = range_.getSelectedId() == kRangeCounted;
    bars_.setVisible(counted);
    barsLabel_.setVisible(counted);
    juce::StringArray extensions;
    for (const auto& file : receipt::summarise(w, offer_.tempo).files)
        extensions.add(juce::File(file.file).getFileExtension());
    extension_.setText(extensions.joinIntoString(" + "), juce::dontSendNotification);
    sayState(w);
    resized();
    repaint();
}

void BounceWindow::sayState(const BounceWants& w) {
    const auto made = receipt::summarise(w, offer_.tempo);
    banner_.setAbout(made.files.empty()
                         ? tr("bounce.tick-something", "Tick what to make below.")
                         : tr("bounce.summary", "{length}, {size}, takes about {time} to make.",
                              {{"length", made.duration}, {"size", made.size}, {"time", made.time}}));
    juce::String trouble;
    if (w.nothingChosen()) trouble = tr("bounce.state-nothing", "Nothing ticked");
    else if (w.stem.isEmpty()) trouble = tr("bounce.state-no-name", "Needs a name");
    else if (w.toBeat <= w.fromBeat) trouble = tr("bounce.state-no-length", "No length");
    banner_.setMood(trouble.isEmpty() ? SheetBanner::Mood::Ready : SheetBanner::Mood::Needs,
                    trouble.isEmpty() ? tr("bounce.state-ready", "Ready to bounce") : trouble);
    go_.setEnabled(trouble.isEmpty());
}

void BounceWindow::pickFolder() {
    chooser_ = std::make_unique<juce::FileChooser>(tr("bounce.save-to", "Save to"), where_);
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this](const juce::FileChooser& fc) {
                              if (fc.getResult() == juce::File()) return;
                              where_ = fc.getResult();
                              folder_.setText(where_.getFullPathName(), juce::dontSendNotification);
                              folder_.setTooltip(where_.getFullPathName());
                              refresh();
                          });
}

void BounceWindow::tick(juce::ToggleButton& b, bool live) {
    b.setEnabled(live);
    b.onClick = [this] { refresh(); };
    addAndMakeVisible(b);
}

void BounceWindow::choice(juce::ComboBox& c, const juce::StringArray& items, int selected) {
    c.addItemList(items, 1);
    c.setSelectedItemIndex(juce::jlimit(0, std::max(0, items.size() - 1), selected - 1), juce::dontSendNotification);
    c.onChange = [this] { refresh(); };
    addAndMakeVisible(c);
}

void BounceWindow::label(juce::Label& l, const juce::String& text) {
    l.setText(text, juce::dontSendNotification);
    l.setFont(juce::FontOptions(kLabelFont));
    l.setColour(juce::Label::textColourId, Palette::text);
    l.setBorderSize({});
    addAndMakeVisible(l);
}

void BounceWindow::note(juce::Label& l) {
    l.setFont(juce::FontOptions(kNoteFont));
    l.setColour(juce::Label::textColourId, Palette::textDim);
    l.setBorderSize({});
    l.setMinimumHorizontalScale(1.0f);
    addAndMakeVisible(l);
}

void BounceWindow::field(juce::TextEditor& e) {
    e.setJustification(juce::Justification::centredLeft);
    e.setIndents(kTextX, 0);
    e.setColour(juce::TextEditor::backgroundColourId, Palette::background);
    e.setColour(juce::TextEditor::outlineColourId, Palette::border);
    addAndMakeVisible(e);
}

}
