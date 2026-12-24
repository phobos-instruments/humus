// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

namespace hum {

namespace {

using Call = const ToolCall&;
using Done = ToolRunner::Done;

constexpr auto kMoment = ToolRunner::Wait::Moment;
constexpr auto kRender = ToolRunner::Wait::Render;
constexpr auto kProgram = ToolRunner::Wait::Program;

}

const std::vector<ToolRunner::Binding>& ToolRunner::bindings() {
    static const std::vector<Binding> table{
        {"list_patch", [](ToolRunner& t, Call) { return t.patchJson(); }, nullptr, kMoment},
        {"list_classes", [](ToolRunner& t, Call c) { return t.classesJson((bool) c.input["about"]); }, nullptr, kMoment},
        {"describe", [](ToolRunner& t, Call c) { return t.describeJson(c.input["name"].toString().toStdString(), c.input["filter"].toString()); }, nullptr, kMoment},
        {"levels", nullptr, [](ToolRunner& t, Call, Done d) { t.levelsAsync(std::move(d)); }, kMoment},
        {"spectrum", nullptr, [](ToolRunner& t, Call, Done d) { t.spectrumAsync(std::move(d)); }, kMoment},
        {"automix", nullptr, [](ToolRunner& t, Call, Done d) { t.automixAsync(std::move(d)); }, kMoment},
        {"add", [](ToolRunner& t, Call c) { return t.addTool(c.input); }, nullptr, kMoment},
        {"remove", [](ToolRunner& t, Call c) { return t.removeTool(c.input); }, nullptr, kMoment},
        {"rename", [](ToolRunner& t, Call c) { return t.renameTool(c.input); }, nullptr, kMoment},
        {"replace", [](ToolRunner& t, Call c) { return t.replaceTool(c.input); }, nullptr, kMoment},
        {"resize", [](ToolRunner& t, Call c) { return t.resizeTool(c.input); }, nullptr, kMoment},
        {"make_pod", [](ToolRunner& t, Call c) { return t.makePodTool(c.input); }, nullptr, kMoment},
        {"ungroup_pod", [](ToolRunner& t, Call c) { return t.ungroupPodTool(c.input); }, nullptr, kMoment},
        {"connect", [](ToolRunner& t, Call c) { return t.connectTool(c); }, nullptr, kMoment},
        {"disconnect", [](ToolRunner& t, Call c) { return t.connectTool(c); }, nullptr, kMoment},
        {"set_param", [](ToolRunner& t, Call c) { return t.setParamTool(c); }, nullptr, kMoment},
        {"set_param_text", [](ToolRunner& t, Call c) { return t.setParamTool(c); }, nullptr, kMoment},
        {"set_tempo", [](ToolRunner& t, Call c) { return t.setTempoTool(c.input); }, nullptr, kMoment},
        {"transport", nullptr, [](ToolRunner& t, Call c, Done d) { t.transportAsync(c, std::move(d)); }, kMoment},
        {"song", [](ToolRunner& t, Call) { return t.songJson(); }, nullptr, kMoment},
        {"set_song", [](ToolRunner& t, Call c) { return t.setSong(c.input); }, nullptr, kMoment},
        {"insert_bars", [](ToolRunner& t, Call c) { return t.insertBars(c.input); }, nullptr, kMoment},
        {"auto_arrange", [](ToolRunner& t, Call c) { return t.autoArrangeTool(c.input); }, nullptr, kMoment},
        {"look", nullptr, [](ToolRunner& t, Call c, Done d) { t.lookAsync(c, std::move(d)); }, kMoment},
        {"presets", [](ToolRunner& t, Call c) { return t.presetsTool(c.input); }, nullptr, kMoment},
        {"load_preset", [](ToolRunner& t, Call c) { return t.loadPresetTool(c.input); }, nullptr, kMoment},
        {"measure", nullptr, [](ToolRunner& t, Call c, Done d) { t.measureAsync(c, std::move(d)); }, kRender},
        {"compare", nullptr, [](ToolRunner& t, Call c, Done d) { t.compareAsync(c, std::move(d)); }, kRender},
        {"transcribe", nullptr, [](ToolRunner& t, Call c, Done d) { t.transcribeAsync(c, std::move(d)); }, kMoment},
        {"analyse", nullptr, [](ToolRunner& t, Call c, Done d) { t.analyseAsync(c, std::move(d)); }, kRender},
        {"undo", [](ToolRunner& t, Call) { return t.undoTool(); }, nullptr, kMoment},
        {"write_notes", [](ToolRunner& t, Call c) { return t.writeNotes(c.input); }, nullptr, kMoment},
        {"read_notes", [](ToolRunner& t, Call c) { return t.readNotes(c.input); }, nullptr, kMoment},
        {"steps", [](ToolRunner& t, Call c) { return t.readSteps(c.input); }, nullptr, kMoment},
        {"set_steps", [](ToolRunner& t, Call c) { return t.writeSteps(c.input); }, nullptr, kMoment},
        {"set_step_length", [](ToolRunner& t, Call c) { return t.setStepLength(c.input); }, nullptr, kMoment},
        {"annotate", [](ToolRunner& t, Call c) { return t.annotate(c.input); }, nullptr, kMoment},
        {"save", [](ToolRunner& t, Call c) { return t.saveTool(c.input); }, nullptr, kMoment},
        {"remove_clips", [](ToolRunner& t, Call c) { return t.removeClips(c.input); }, nullptr, kMoment},
        {"add_to_mix", [](ToolRunner& t, Call c) { return t.addToMixTool(c.input); }, nullptr, kMoment},
        {"mute", [](ToolRunner& t, Call c) { return t.muteTool(c.input); }, nullptr, kMoment},
        {"solo", [](ToolRunner& t, Call c) { return t.soloTool(c.input); }, nullptr, kMoment},
        {"automate", [](ToolRunner& t, Call c) { return t.automate(c.input); }, nullptr, kMoment},
        {"clear_automation", [](ToolRunner& t, Call c) { return t.clearAutomation(c.input); }, nullptr, kMoment},
        {"switch_automation", [](ToolRunner& t, Call c) { return t.switchAutomation(c.input); }, nullptr, kMoment},
        {"get", [](ToolRunner& t, Call c) { return t.getTool(c.input); }, nullptr, kMoment},
        {"hear", nullptr, [](ToolRunner& t, Call c, Done d) { t.hearAsync(c, std::move(d)); }, kMoment},
        {"make_sound", nullptr, [](ToolRunner& t, Call c, Done d) { t.makeSoundAsync(c, std::move(d)); }, kProgram},
        {"find_files", [](ToolRunner& t, Call c) { return t.findFilesTool(c.input); }, nullptr, kMoment},
        {"request_folder", nullptr, [](ToolRunner& t, Call c, Done d) { t.requestFolderAsync(c, std::move(d)); }, kProgram},
        {"batch", [](ToolRunner& t, Call c) { return t.batchTool(c.input); }, nullptr, kMoment},
        {"plugins", [](ToolRunner& t, Call c) { return t.pluginsJson(c.input); }, nullptr, kMoment},
        {"actions", [](ToolRunner& t, Call c) { return t.actionsTool(c.input); }, nullptr, kMoment},
        {"run_action", [](ToolRunner& t, Call c) { return t.runActionTool(c.input); }, nullptr, kMoment},
        {"commands", [](ToolRunner& t, Call) { return t.commandsTool(); }, nullptr, kMoment},
        {"run_command", nullptr, [](ToolRunner& t, Call c, Done d) { t.runCommandAsync(c, std::move(d)); }, kProgram},
    };
    return table;
}

const ToolRunner::Binding* ToolRunner::binding(const juce::String& name) {
    for (const auto& b : bindings())
        if (name == b.name) return &b;
    return nullptr;
}

}
