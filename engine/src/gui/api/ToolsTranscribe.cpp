// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/assistant/SongUnits.h"
#include "core/integrations/Services.h"
#include "core/match/StereoAudio.h"
#include "core/transcribe/Transcription.h"
#include "gui/api/ToolInput.h"
#include "gui/match/ReferenceFile.h"
#include "hum/dsp/ChordTrack.h"

namespace hum {

namespace {

using toolinput::number;
using toolinput::object;
using toolinput::rounded;
using toolinput::wrong;

constexpr double kLongestSeconds = 120.0;
constexpr std::size_t kMostNotes = 400, kMostChords = 200;
constexpr int kLeastVoices = 2;
constexpr double kDefaultGrid = 0.25;
constexpr double kAssumedBpm = 120.0;
constexpr const char* kLegend =
    "Beats count from beat_zero_at, seconds into the file, a heard beat that need not start a bar. melody rows "
    "are [beat, pitch, length, velocity], as write_notes takes them: the single strongest line between low_note "
    "and high_note, snapped to grid. chords rows are [beat, length, name, notes], one row per change; a row "
    "with no name holds notes that make no common chord. It works best on one instrument or a stem; a whole "
    "mix gives its loudest line.";

struct Asked {
    std::string path;
    double from = 0.0, to = 0.0;
    transcribe::Options options;
};

struct Heard {
    std::string error;
    double from = 0.0, to = 0.0;
    bool cut = false;
    transcribe::Transcription result;
};

class TranscribeJob : public juce::Thread {
public:
    using Finished = std::function<void(Heard)>;

    TranscribeJob(Asked asked, Finished finished) : juce::Thread("transcribe"), asked_(std::move(asked)), finished_(std::move(finished)) {}

    void run() override {
        Heard heard;
        const auto abandon = [this] { return threadShouldExit(); };
        const auto audio = match::readReference(asked_.path, abandon);
        if (audio == nullptr) heard.error = "could not read the sound file - is it a sound, and under 10 minutes?";
        else heard = heardIn(*audio, abandon);
        finished_(std::move(heard));
    }

private:
    Heard heardIn(const match::StereoAudio& audio, const std::function<bool()>& abandon) const {
        Heard heard;
        heard.from = asked_.from;
        heard.to = asked_.to > 0.0 ? std::min(asked_.to, audio.seconds()) : audio.seconds();
        heard.cut = heard.to - heard.from > kLongestSeconds;
        heard.to = std::min(heard.to, heard.from + kLongestSeconds);
        const auto first = (std::size_t) (heard.from * audio.sampleRate), last = (std::size_t) (heard.to * audio.sampleRate);
        if (first >= last || last > audio.frames()) {
            heard.error = "the file is " + juce::String(audio.seconds(), 1).toStdString() + " seconds long - give a from inside it";
            return heard;
        }
        const bool stereo = audio.right.size() == audio.left.size();
        std::vector<float> mono(last - first);
        for (std::size_t i = 0; i < mono.size(); ++i)
            mono[i] = stereo ? 0.5f * (audio.left[first + i] + audio.right[first + i]) : audio.left[first + i];
        heard.result = transcribe::transcribe(mono, audio.sampleRate, asked_.options, abandon);
        return heard;
    }

    Asked asked_;
    Finished finished_;
};

std::optional<int> noteIn(const juce::var& in, const char* key, int fallback, juce::String& error) {
    if (!in.hasProperty(key)) return fallback;
    const auto& v = in[key];
    const auto asNumber = number(in, key);
    const auto pitch = v.isString() && !asNumber ? songunits::pitchOf(v.toString().trim().toStdString())
                                                 : asNumber ? std::optional<int>((int) *asNumber) : std::nullopt;
    if (!pitch || *pitch < 0 || *pitch > kMidiMax) {
        error = wrong(key, "must be a note: a name such as E1, or a MIDI number");
        return std::nullopt;
    }
    return pitch;
}

bool rangeIn(const juce::var& in, transcribe::Options& o, juce::String& error) {
    const auto low = noteIn(in, "low_note", transcribe::kLowestNote, error);
    const auto high = low ? noteIn(in, "high_note", transcribe::kHighestNote, error) : std::nullopt;
    if (!high) return false;
    if (*high <= *low) {
        error = wrong("high_note", "must be above low_note");
        return false;
    }
    o.lowNote = *low;
    o.highNote = *high;
    return true;
}

bool optionsIn(const juce::var& in, transcribe::Options& o, juce::String& error) {
    if (in.hasProperty("tempo")) {
        const auto tempo = number(in, "tempo");
        if (!tempo || !integrations::tempoPlausible(*tempo)) {
            error = wrong("tempo", "must be beats per minute, 20 to 300");
            return false;
        }
        o.tempo = *tempo;
    }
    o.gridBeats = number(in, "grid").value_or(kDefaultGrid);
    if (o.gridBeats < 0.0) {
        error = wrong("grid", "must be beats to snap to, or 0 for none");
        return false;
    }
    const auto voices = number(in, "voices").value_or(transcribe::kDefaultChordVoices);
    if (voices < kLeastVoices || voices > ChordTracker::kMaxVoices) {
        error = wrong("voices", "must be 2 to 6 notes");
        return false;
    }
    o.chordVoices = (int) voices;
    return rangeIn(in, o, error);
}

std::optional<Asked> askedOf(const juce::var& in, double songTempo, const browser::SharedPlaces& shared, juce::String& error) {
    Asked a;
    const auto path = toolinput::soundFile(in, "file", shared, error);
    if (!path) return std::nullopt;
    a.path = *path;
    a.from = number(in, "from").value_or(0.0);
    a.to = number(in, "to").value_or(0.0);
    if (a.from < 0.0) error = wrong("from", "must be seconds from 0");
    else if (in.hasProperty("to") && a.to <= a.from) error = wrong("to", "must be later than from");
    if (error.isNotEmpty()) return std::nullopt;
    a.options.fallbackTempo = songTempo > 0.0 ? songTempo : kAssumedBpm;
    if (!optionsIn(in, a.options, error)) return std::nullopt;
    return a;
}

juce::String noteNames(const std::vector<int>& notes) {
    juce::StringArray names;
    for (const int n : notes) names.add(songunits::nameOfPitch(n));
    return names.joinIntoString(" ");
}

juce::var melodyRows(const std::vector<NoteEvent>& notes) {
    juce::Array<juce::var> rows;
    for (std::size_t i = 0; i < notes.size() && i < kMostNotes; ++i) {
        const auto& n = notes[i];
        rows.add(juce::Array<juce::var>{rounded(songunits::beatsOfTicks(n.tick)), juce::String(songunits::nameOfPitch(n.pitch)),
                                        rounded(songunits::beatsOfTicks(n.lengthTicks)), n.velocity});
    }
    return rows;
}

juce::var chordRows(const std::vector<transcribe::Chord>& chords) {
    juce::Array<juce::var> rows;
    for (std::size_t i = 0; i < chords.size() && i < kMostChords; ++i)
        rows.add(juce::Array<juce::var>{chords[i].beat, chords[i].beats, juce::String(chords[i].name), noteNames(chords[i].notes)});
    return rows;
}

const char* tempoFromText(transcribe::TempoFrom from) {
    switch (from) {
        case transcribe::TempoFrom::Given: return "given";
        case transcribe::TempoFrom::Heard: return "heard";
        case transcribe::TempoFrom::Assumed: break;
    }
    return "assumed: no steady beat was heard, so the song's tempo counts the beats - give tempo";
}

juce::String transcribedJson(const Heard& h, const juce::String& file) {
    const auto& r = h.result;
    auto answer = object({{"file", file}, {"from", rounded(h.from)}, {"to", rounded(h.to)}, {"tempo", rounded(r.tempo)},
                          {"tempo_from", tempoFromText(r.tempoFrom)}, {"beat_zero_at", rounded(h.from + r.beatZeroSeconds)}});
    auto* o = answer.getDynamicObject();
    if (r.key.pitchClass >= 0) o->setProperty("key", juce::String(r.key.name));
    o->setProperty("melody", melodyRows(r.melody));
    o->setProperty("chords", chordRows(r.chords));
    const auto notesLeft = r.melody.size() - std::min(r.melody.size(), kMostNotes);
    const auto chordsLeft = r.chords.size() - std::min(r.chords.size(), kMostChords);
    if (notesLeft + chordsLeft > 0)
        o->setProperty("left_out", juce::String((int) notesLeft) + " notes and " + juce::String((int) chordsLeft)
                                       + " chords at the end - give from and to for a shorter span");
    if (h.cut) o->setProperty("cut", "transcribed 120 seconds from `from` - give from and to for the rest");
    o->setProperty("legend", kLegend);
    return toolinput::jsonText(answer);
}

}

void ToolRunner::transcribeAsync(const ToolCall& c, Done done) {
    if (rendering()) { done("error: busy - a render is still running, try again when it answers"); return; }
    done = answeringJob(std::move(done));
    juce::String error;
    const auto asked = askedOf(c.input, host_.tempo(), sharedPlaces(), error);
    if (!asked) { done(error); return; }
    auto finished = [done, file = toolinput::fileName(asked->path), alive = alive_](Heard heard) {
        juce::MessageManager::callAsync([=] {
            if (!*alive) return;
            if (!heard.error.empty()) { done("error: " + juce::String(heard.error)); return; }
            done(transcribedJson(heard, file));
        });
    };
    startJob(std::make_unique<TranscribeJob>(*asked, std::move(finished)));
}

}
