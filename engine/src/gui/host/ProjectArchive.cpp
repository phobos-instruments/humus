// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/host/ProjectArchive.h"

#include <cstdint>
#include <string>

#include <juce_core/juce_core.h>

#include "core/app/AppPaths.h"
#include "core/project/ProjectFolder.h"
#include "hum/FileBytes.h"

namespace hum::share {

namespace {

constexpr int kStore = 0;
constexpr int kDeflate = 6;
constexpr const char* kMarkerText = "{ \"humus-project\": 1 }\n";

bool squeezes(const std::string& stored) {
    const auto ext = lowerExtension(stored);
    for (const char* e : {".wav", ".aif", ".aiff", ".mid", ".midi", ".kar", ".seq", ".syx", ".scl", ".kbm", ".frag",
                          ".fs", ".fsh", ".glsl", ".syn", ".cube", ".humpreset", ".opm", ".tfi", ".dmp"})
        if (ext == e) return true;
    return false;
}

juce::File plainFile(const juce::File& f) { return f.isSymbolicLink() ? f.getLinkedTarget() : f; }

juce::InputStream* textStream(const std::string& text) {
    return new juce::MemoryInputStream(text.data(), text.size(), true);
}

}

bool writeArchive(const ArchivePlan& plan, const std::string& target, std::string& error) {
    if (plan.bytes() > project::share::kMostBytes) {
        error = "the patch and its files come to more than "
                + std::to_string(project::share::kMostBytes / 1000000) + " MB, the most one zip can hold";
        return false;
    }
    const auto folder = juce::String(plan.folder) + "/";
    juce::ZipFile::Builder zip;
    const auto now = juce::Time::getCurrentTime();
    zip.addEntry(textStream(plan.patchText), kDeflate, folder + juce::String(plan.patchName), now);
    zip.addEntry(textStream(kMarkerText), kDeflate, folder + project::kMarker, now);
    for (const auto& f : plan.carried.files) {
        const auto source = plainFile(fileAt(f.source));
        if (!source.existsAsFile()) {
            error = "'" + f.source + "' is no longer there";
            return false;
        }
        zip.addFile(source, squeezes(f.stored) ? kDeflate : kStore, folder + juce::String(f.stored));
    }
    const auto out = fileAt(target);
    juce::TemporaryFile staging(out);
    {
        juce::FileOutputStream stream(staging.getFile());
        if (!stream.openedOk() || !zip.writeToStream(stream, nullptr)) {
            error = "could not write " + target;
            return false;
        }
        stream.flush();
        if (stream.getStatus().failed()) {
            error = "could not write " + target;
            return false;
        }
    }
    if (!staging.overwriteTargetFileWithTemporary()) {
        error = "could not write " + target;
        return false;
    }
    return true;
}

}
