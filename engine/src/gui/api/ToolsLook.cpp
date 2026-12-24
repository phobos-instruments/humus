// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/api/ToolInput.h"
#include "gui/video/VideoPreviewStore.h"
#include "gui/video/VideoRenderService.h"
#include "gui/video/VisualPlanBuilder.h"
#include "hum/caps/Video.h"

namespace hum {

namespace {

constexpr int kLookTickMs = 50;
constexpr int kSettleTicks = 6;
constexpr int kLookTicks = 60;
constexpr int kLookSeconds = kLookTicks * kLookTickMs / 1000;

std::string firstPictureOutput(AssistantHost& host) {
    for (const auto& cm : host.model().organisms)
        if (isVideoOutputNode(host, cm.name)) return cm.name;
    return {};
}

bool makesPictures(AssistantHost& host, const std::string& node) {
    const auto* v = dynamic_cast<const VideoNode*>(host.liveOrganism(node));
    return v != nullptr && (v->numVideoOutputs() > 0 || isVideoOutputNode(host, node));
}

std::string pngBase64(int w, int h, const std::vector<std::uint8_t>& rgba) {
    juce::Image img(juce::Image::RGB, w, h, false);
    {
        juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const auto* px = rgba.data() + ((std::size_t) y * (std::size_t) w + (std::size_t) x) * 4u;
                bd.setPixelColour(x, y, juce::Colour(px[0], px[1], px[2]));
            }
    }
    juce::MemoryOutputStream out;
    juce::PNGImageFormat().writeImageToStream(img, out);
    return juce::Base64::toBase64(out.getData(), out.getDataSize()).toStdString();
}

struct PictureWait {
    explicit PictureWait(std::string k) : key(std::move(k)) { VideoPreviewStore::instance().want(key, true); }
    ~PictureWait() { release(); }

    void release() {
        if (watching) VideoPreviewStore::instance().want(key, false);
        watching = false;
    }

    std::string key;
    unsigned seen = 0;
    int ticks = 0;
    bool watching = true;
};

juce::String lookRefusal(AssistantHost& host, const std::string& node) {
    if (node.empty())
        return "error: the patch has no video output - add VideoOut and cord a picture into it with connect video true, "
               "or give `name` of a box that makes pictures";
    if (!makesPictures(host, node))
        return "error: " + juce::String(node) + " makes no pictures - describe gives a box's video_outputs";
    if (VideoRenderService::previewSwitchedOff(host, node))
        return "error: " + juce::String(node) + "'s Preview is off - set_param Preview 1 to look at it";
    return {};
}

}

void ToolRunner::lookAsync(const ToolCall& c, Done done) {
    const auto asked = toolinput::text(c.input, "name");
    const auto node = asked.empty() ? firstPictureOutput(host_) : asked;
    if (!node.empty() && host_.model().byName(node) == nullptr) {
        done(unknownNode(c.input["name"]));
        return;
    }
    if (const auto refused = lookRefusal(host_, node); refused.isNotEmpty()) {
        done(refused);
        return;
    }
    auto wait = std::make_shared<PictureWait>(host_.videoKey(node));
    std::vector<std::uint8_t> ignored;
    int w = 0, h = 0;
    VideoPreviewStore::instance().takeRaw(wait->key, wait->seen, w, h, ignored);
    startTicker(kLookTickMs, kLookTicks, [this, node, done, wait] {
        if (!wait->watching) return;
        std::vector<std::uint8_t> rgba;
        int pw = 0, ph = 0;
        const bool fresh = VideoPreviewStore::instance().takeRaw(wait->key, wait->seen, pw, ph, rgba);
        if (++wait->ticks <= kSettleTicks || !fresh || pw <= 0 || ph <= 0) return;
        if (rgba.size() < (std::size_t) pw * (std::size_t) ph * 4u) return;
        wait->release();
        picture_ = pngBase64(pw, ph, rgba);
        done(juce::String(node) + " now, " + juce::String(pw) + " x " + juce::String(ph) + " pixels");
    }, [node, done, wait] {
        if (!wait->watching) return;
        wait->release();
        done("error: no picture came from " + juce::String(node) + " in " + juce::String(kLookSeconds)
             + " seconds - check its cords with list_patch; a scene that does not compile draws nothing");
    });
}

}
