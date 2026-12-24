// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

#include "core/app/AppPaths.h"
#include "core/json/Json.h"
#include "core/video/GlslIncludes.h"
#include "core/video/IsfParse.h"
#include "core/video/SceneControls.h"
#include "core/video/SceneControlsRead.h"
#include "core/video/ShkShim.h"
#include "core/video/SsfShim.h"
#include "gui/video/BuiltinScene.h"

namespace hum {

enum class SceneFormat { None, Folder, Isf, SsfFile, Shk, Plain };

struct SceneControlList {
    SceneFormat format = SceneFormat::None;
    std::vector<scenecontrols::Control> controls;
};

inline juce::Time sceneModified(const juce::File& f) {
    if (f.isDirectory())
        return juce::Time(juce::jmax(f.getChildFile("main.glsl").getLastModificationTime().toMilliseconds(),
                                     f.getChildFile("scene.json").getLastModificationTime().toMilliseconds(),
                                     f.getChildFile("script.js").getLastModificationTime().toMilliseconds()));
    return f.existsAsFile() ? f.getLastModificationTime() : juce::Time();
}

inline SceneControlList controlsOfText(const juce::String& text) {
    SceneControlList out;
    const auto src = text.toStdString();
    if (isf::looksLikeIsf(text)) {
        out.format = SceneFormat::Isf;
        out.controls = scenecontrols::fromIsf(scenecontrols::isfHeader(src));
    } else if (ssf::looksLikeSsf(text)) {
        out.format = SceneFormat::SsfFile;
        out.controls = scenecontrols::fromUniforms(src);
    } else if (shk::looksLikeShk(text)) {
        out.format = SceneFormat::Shk;
        out.controls = scenecontrols::knobsRead(src, true);
    } else {
        out.format = SceneFormat::Plain;
        out.controls = scenecontrols::knobsRead(src, false);
        for (auto& c : scenecontrols::fromUniforms(src)) out.controls.push_back(std::move(c));
    }
    return out;
}

inline SceneControlList controlsOfScene(const juce::String& path, const juce::File& f) {
    SceneControlList out;
    if (path.isEmpty()) {
        out = controlsOfText(builtinSceneSource());
        for (auto& c : out.controls)
            for (const auto& [name, knob] : builtinSceneFormerKnobs())
                if (c.name == name) c.formerParam = knob;
    } else if (f.isDirectory()) {
        out.format = SceneFormat::Folder;
        out.controls = scenecontrols::fromSceneJson(json::parseFile(pathOf(f.getChildFile("scene.json"))));
    } else if (f.existsAsFile()) {
        const auto expanded = glslinclude::expand(f.loadFileAsString().toStdString(), pathOf(f.getParentDirectory()));
        out = controlsOfText(juce::String(expanded.text));
    }
    scenecontrols::assignSlots(out.controls);
    return out;
}

}
