// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/assistant/TurnWords.h"

#include <cstddef>

#include "gui/common/Localisation.h"

namespace hum {

namespace {

using harness::ChangeKind;

juce::String said(const harness::Change& c) {
    const juce::String box(c.box), other(c.other), detail(c.detail);
    switch (c.kind) {
        case ChangeKind::Added: return tr("assistant-outcome.added", "Added {box}.", {{"box", box}});
        case ChangeKind::Removed: return tr("assistant-outcome.removed", "Removed {box}.", {{"box", box}});
        case ChangeKind::Renamed: return tr("assistant-outcome.renamed", "Renamed {box} to {name}.", {{"box", box}, {"name", other}});
        case ChangeKind::Replaced: return tr("assistant-outcome.replaced", "Turned {box} into a {class}.", {{"box", box}, {"class", other}});
        case ChangeKind::Resized: return tr("assistant-outcome.resized", "Resized {box}.", {{"box", box}});
        case ChangeKind::Connected:
            return tr("assistant-outcome.connected", "Connected {from} to {to}.", {{"from", box}, {"to", other}});
        case ChangeKind::Disconnected:
            return tr("assistant-outcome.disconnected", "Disconnected {from} from {to}.", {{"from", box}, {"to", other}});
        case ChangeKind::Set:
            return detail.isEmpty() ? tr("assistant-outcome.set-text", "Set {param} on {box}.", {{"box", box}, {"param", other}})
                                    : tr("assistant-outcome.set", "Set {param} on {box} to {value}.",
                                         {{"box", box}, {"param", other}, {"value", detail}});
        case ChangeKind::Tempo: return tr("assistant-outcome.tempo", "Set the tempo to {bpm} BPM.", {{"bpm", detail}});
        case ChangeKind::Notes: return tr("assistant-outcome.notes", "Wrote notes for {box}.", {{"box", box}});
        case ChangeKind::Steps: return tr("assistant-outcome.steps", "Wrote steps for {box}.", {{"box", box}});
        case ChangeKind::Mixed: return tr("assistant-outcome.mixed", "Put {box} in the mix.", {{"box", box}});
        case ChangeKind::Balanced: return tr("assistant-outcome.balanced", "Balanced the mix.");
        case ChangeKind::Preset: return tr("assistant-outcome.preset", "Loaded {preset} on {box}.", {{"box", box}, {"preset", other}});
        case ChangeKind::Muted: return tr("assistant-outcome.muted", "Changed mute or solo on {box}.", {{"box", box}});
        case ChangeKind::Automation: return tr("assistant-outcome.automation", "Changed the automation of {box}.", {{"box", box}});
        case ChangeKind::Song: return tr("assistant-outcome.song", "Changed the song.");
        case ChangeKind::Other: return tr("assistant-outcome.other", "Ran {tool}.", {{"tool", detail}});
    }
    return {};
}

}

juce::String outcomeLine(const std::vector<harness::Change>& changes, const std::vector<std::string>& made) {
    juce::StringArray lines;
    for (const auto& m : made) lines.add(tr("assistant-outcome.made", "Made {file}.", {{"file", juce::String(m)}}));
    if (changes.empty()) {
        lines.add(made.empty() ? tr("assistant-outcome.nothing", "Nothing changed.") : tr("assistant-outcome.patch-as-it-was", "The patch is as it was."));
        return lines.joinIntoString("\n");
    }
    lines.add(tr("assistant-outcome.changed", "Changed, as one Undo step:"));
    for (std::size_t i = 0; i < changes.size() && i < harness::kMostChangesNamed; ++i) lines.add(said(changes[i]));
    if (changes.size() > harness::kMostChangesNamed) {
        const auto more = (long long) (changes.size() - harness::kMostChangesNamed);
        lines.add(trn("assistant-outcome.more", "And {count} more change.", "And {count} more changes.", more, {{"count", juce::String(more)}}));
    }
    return lines.joinIntoString("\n");
}

juce::String cannotReply(const harness::CannotDo& c) {
    const juce::String asked(c.asked), nearest(c.nearest);
    if (c.reason == harness::Reason::NeedsTarget)
        return nearest.contains("?") ? nearest
                                     : tr("assistant-cannot.needs-target",
                                          "What should it sound like when it is done? Give me a target and I will measure, then change it in numbers.");
    const auto why = c.reason == harness::Reason::NeedsIntegration
                         ? tr("assistant-cannot.needs-integration",
                              "Humus can't do that yet: {asked}. Nothing switched on makes it; an integration under Settings > Integrations may add it.",
                              {{"asked", asked}})
                         : tr("assistant-cannot.not-in-humus", "Humus can't do that here: {asked}.", {{"asked", asked}});
    if (nearest.isEmpty()) return why;
    return why + " " + tr("assistant-cannot.nearest", "What I can do instead: {nearest}", {{"nearest", nearest}});
}

}
