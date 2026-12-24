// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <string>

#include "core/app/AppPaths.h"
#include "core/project/PatchName.h"
#include "core/project/ProjectFolder.h"
#include "gui/api/ToolInput.h"
#include "gui/host/PatchSaver.h"
#include "io/PatchFormat.h"

namespace hum {

namespace {

juce::String savedAnswer(const std::string& file) {
    return toolinput::jsonText(toolinput::object({
        {"file", juce::String(file)},
        {"name", fileAt(file).getFileNameWithoutExtension()},
    }));
}

bool samePatch(const std::string& a, const std::string& b) {
    return !a.empty() && !b.empty() && fileAt(a) == fileAt(b);
}

}

juce::String ToolRunner::saveTool(const juce::var& in) {
    auto* saver = host_.patchSaver();
    if (saver == nullptr)
        return "error: saving is not available here; the program Humus runs inside saves this patch with its own project";
    const auto name = in["name"].toString().trim().toStdString();
    const auto open = saver->openPatchFile();
    std::string error;
    if (name.empty()) {
        if (open.empty()) return "error: this patch has never been saved; give it a name";
        if (!saver->saveOpenPatch(error)) return "error: " + juce::String(error);
        return savedAnswer(open);
    }
    if (const auto problem = project::patchNameProblem(name); !problem.empty())
        return toolinput::wrong("name", problem);
    const auto chosen = pathOf(userPatchesDir().getChildFile(juce::String(name) + "." + kPatchExt));
    const auto landing = project::landingFor(chosen);
    if (samePatch(landing, open)) {
        if (!saver->saveOpenPatch(error)) return "error: " + juce::String(error);
        return savedAnswer(open);
    }
    if (fileAt(landing).existsAsFile())
        return "error: the Patches folder already has a patch named " + juce::String(name)
               + "; saving never replaces another patch, so choose another name";
    std::string landed;
    if (!saver->savePatchAt(chosen, landed, error)) return "error: " + juce::String(error);
    return savedAnswer(landed);
}

}
