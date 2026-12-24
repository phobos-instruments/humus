// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/video/VisualPlanBuilder.h"
#include "gui/video/SceneErrorStore.h"
#include "hum/dsp/DspMath.h"
#include "hum/caps/Audio.h"
#include "hum/caps/Files.h"
#include "hum/caps/Video.h"

#include <cmath>
#include <cstdint>

namespace hum {

void VisualPlanBuilder::buildSceneStep(const std::string& node, visual::Step& s, float dt, bool pollMtime) {
    auto& st = scenes_[node];

    const auto path = paramText(node, "Scene");
    if (!st.loaded || path != st.path || pollMtime) {
        const juce::File f = resolvePath(path);
        const juce::Time mtime = sceneModified(f);
        if (!st.loaded || path != st.path || mtime != st.mtime) {
            st.loaded = true;
            st.path = path;
            st.mtime = mtime;
            adoptScene(st, f.exists() ? assembleSceneFile(f)
                                      : assembleScene(juce::String()));
            const auto scene = path.toStdString();
            auto controls = controlsOfScene(path, f).controls;
            keepSavedSlots(host_, node, scene, controls);
            st.feed.reset(std::move(controls));
            if (const auto source = sceneSourceOf(host_, node, scene); source != scenecontrols::Source::Knobs)
                adoptSceneControls(host_, node, st.feed.controls(), source, scene);
            st.spec.label = path.isEmpty() ? juce::String() : f.getFileName();
            if (st.parseError.isNotEmpty())
                SceneErrorStore::instance().report(host_.videoKey(node), st.spec.label, st.parseError);
            SceneErrorStore::instance().report(host_.videoKey(node), st.spec.label,
                                               st.package.scriptError(),
                                               SceneErrorStore::Part::Script);
        }
    }
    s.scene = st.spec;

    visual::Bands next;
    if (auto* vs = dynamic_cast<VisualSource*>(host_.liveOrganism(node))) {
        float wave[visual::kFft];
        const int n = vs->readVisualTap(wave, visual::kFft);
        for (int i = n; i < visual::kFft; ++i) wave[i] = 0.0f;
        float fftBuf[visual::kFft * 2] = {};
        for (int i = 0; i < n; ++i) {
            const float hann = 0.5f - 0.5f * std::cos(2.0f * juce::MathConstants<float>::pi
                                                      * (float) i / (float) (visual::kFft - 1));
            fftBuf[i] = wave[i] * hann;
        }
        fft_.performFrequencyOnlyForwardTransform(fftBuf);
        const float scale = 4.0f / (float) visual::kFft;
        for (int i = 0; i < visual::kFft / 2; ++i) fftBuf[i] *= scale;
        next = visual::fold(fftBuf, visual::kFft / 2, host_.sampleRate(), wave, n);
        for (int i = 0; i < visual::kWaveTex; ++i)
            s.wave[i] = 0.5f + 0.5f * wave[visual::kFft - visual::kWaveTex + i];
        for (int i = 0; i < visual::kFftTex; ++i) s.fft[i] = fftBuf[i];
    }
    visual::smooth(st.bands, next, dt, 0.03f, 0.25f);
    s.bands = st.bands;

    const double beat = addressed_ ? atBeat_ : host_.positionBeats();
    s.beat = (float) beat;
    s.bpm = (float) (addressed_ ? atTempo_ : host_.tempo());
    const double frac = beat - std::floor(beat);
    s.onBeat = (float) std::exp(-frac * 6.0);
    st.time += dt * (float) host_.liveParamValue(node, "Speed");
    s.time = st.time;
    s.timeDelta = dt;
    s.brightness = (float) host_.liveParamValue(node, "Brightness");
    for (int k = 0; k < 4; ++k)
        s.knob[k] = (float) host_.liveParamValue(node, "Knob" + std::to_string(k + 1));
    {
        const auto now = juce::Time::getCurrentTime();
        s.date[0] = (float) now.getYear();
        s.date[1] = (float) (now.getMonth() + 1);
        s.date[2] = (float) now.getDayOfMonth();
        s.date[3] = (float) (now.getHours() * 3600 + now.getMinutes() * 60
                             + now.getSeconds());
    }

    st.feed.fill(s, st.ssf ? &st.package : nullptr,
                 sceneSourceOf(host_, node, path.toStdString()),
                 [this, &node](const std::string& param) { return (double) paramOr(node, param.c_str(), 0.0f); });

    if (st.ssf && st.package.fill(s, dt))
        SceneErrorStore::instance().report(host_.videoKey(node), st.spec.label, st.package.scriptError(),
                                           SceneErrorStore::Part::Script);

    if (st.shk) {
        const auto push = [&s](const char* n, int comps, float a, float bb = 0.0f,
                               float c = 0.0f, float d = 0.0f) {
            visual::UniformValue u;
            juce::String(n).copyToUTF8(u.name, sizeof(u.name));
            u.comps = comps; u.v[0] = a; u.v[1] = bb; u.v[2] = c; u.v[3] = d;
            s.extra.push_back(u);
        };
        const float k1 = s.knob[0], k2 = s.knob[1], k3 = s.knob[2], k4 = s.knob[3];
        push("u_time", 1, s.time);
        push("u_strength", 1, k1 * 10.0f);
        push("u_speed", 1, k2 * 5.0f);
        push("u_frequency", 1, k3 * 30.0f);
        push("u_density", 1, k3 * 16.0f);
        push("u_width", 1, 1.0f + k4 * 9.0f);
        push("u_brightness", 1, s.brightness * 3.0f);
        push("u_rows", 1, std::floor(2.0f + k3 * 18.0f));
        push("u_cols", 1, std::floor(2.0f + k3 * 18.0f));
        push("u_red", 1, k4);
        push("u_group_size", 1, 1.0f + k4 * 7.0f);
        push("u_center", 2, 0.5f, 0.5f);
        const auto c1 = juce::Colour::fromHSV(k2, 0.8f, 1.0f, 1.0f);
        const auto c2 = juce::Colour::fromHSV(std::fmod(k2 + 0.33f, 1.0f), 0.8f, 1.0f, 1.0f);
        push("u_color", 4, c1.getFloatRed(), c1.getFloatGreen(), c1.getFloatBlue(), 1.0f);
        push("u_first_color", 4, c1.getFloatRed(), c1.getFloatGreen(), c1.getFloatBlue(), 1.0f);
        push("u_second_color", 4, c2.getFloatRed(), c2.getFloatGreen(), c2.getFloatBlue(), 1.0f);
    }

    s.sceneOpacity = paramOr(node, "SceneOpacity", 1.0f);
    s.sceneBlend = (int) paramOr(node, "SceneBlend", 0.0f);
}

void VisualPlanBuilder::buildCameraStep(CamPreviewSource& cam, DeckState& d, visual::Step& s) {
    const unsigned gen = cam.camGeneration();
    if (gen != d.camGen || !d.camSeen) {
        d.camGen = gen;
        d.camSeen = true;
        const auto src = cam.camFrame();
        if (src.width > 0 && src.height > 0
            && src.rgba.size() >= (size_t) src.width * (size_t) src.height * 4) {
            auto f = std::make_shared<VideoLayer::Frame>();
            f->width = src.width;
            f->height = src.height;
            f->bgra.resize(src.rgba.size());
            const size_t px = (size_t) src.width * (size_t) src.height;
            for (size_t i = 0; i < px; ++i) {
                const auto* in = src.rgba.data() + i * 4;
                auto* out = f->bgra.data() + i * 4;
                out[0] = in[2]; out[1] = in[1]; out[2] = in[0]; out[3] = 255;
            }
            d.camFrame = std::move(f);
            d.hadFrame = true;
        }
    }
    s.frame = d.camFrame;
    s.active = d.hadFrame && cam.camActive();
}

void VisualPlanBuilder::buildFxStep(const std::string& node, visual::Step& s) {
    auto& f = s.fx;
    f.posX = paramOr(node, "PosX", 0.0f);
    f.posY = paramOr(node, "PosY", 0.0f);
    f.scale = paramOr(node, "Scale", 1.0f);
    f.rotate = paramOr(node, "Rotate", 0.0f) * juce::MathConstants<float>::pi / 180.0f;
    f.brightness = paramOr(node, "Brightness", 1.0f);
    f.contrast = paramOr(node, "Contrast", 1.0f);
    f.saturation = paramOr(node, "Saturation", 1.0f);
    f.hue = paramOr(node, "Hue", 0.0f) * juce::MathConstants<float>::pi / 180.0f;
    f.invert = paramOr(node, "Invert", 0.0f) >= 0.5f ? 1.0f : 0.0f;
    f.pixelate = paramOr(node, "Pixelate", 0.0f);
    f.mirror = (int) paramOr(node, "Mirror", 0.0f);
    f.lut = loadLut(paramText(node, "LUT"));
    f.lutMix = juce::jlimit(0.0f, 1.0f, paramOr(node, "LUTMix", 1.0f));
    if (auto* flash = dynamic_cast<VideoFlashSource*>(host_.liveOrganism(node))) {
        f.flashCount = flash->flashCount();
        f.flashSeconds = std::max(0.0f, flash->flashSeconds());
        f.flashStrength = juce::jlimit(0.0f, 1.0f, flash->flashStrength());
        flash->flashColour(f.flashR, f.flashG, f.flashB);
    }
    s.active = true;
}

std::shared_ptr<VideoLayer> VisualPlanBuilder::openDeck(DeckState& d, const std::string& key, const juce::String& path) {
    if (path != d.path) {
        d.path = path;
        d.hadFrame = false;
        d.shownPts = -1.0;
        d.sourceStep = 0.0;
        const auto file = resolvePath(path);
        d.layer = path.isEmpty() || file == juce::File()
                      ? nullptr
                      : VideoDeckPool::instance().open(host_.videoKey(poolPrefix_ + key),
                                                       file.getFullPathName(), exact_);
    }
    return d.layer;
}

bool VisualPlanBuilder::padOutletWired(const std::string& node, int slot) const {
    for (const auto& c : host_.model().videoConnections)
        if (c.src == node && c.srcOutlet == slot + 1) return true;
    return false;
}

void VisualPlanBuilder::buildClipsStep(const std::string& node, VideoPadSource& clips, visual::Step& s, visual::Plan& p, std::set<std::string>& live, std::map<std::string, int>& stepOf) {
    const auto st = clips.clipState();
    auto& launch = decks_[node];
    launch.owner = node;
    const bool launched = launch.trigSeen && st.launches != launch.lastTrig;
    launch.trigSeen = true;
    launch.lastTrig = st.launches;
    const float rate = paramOr(node, "Rate", 1.0f);
    auto* heads = dynamic_cast<ClipPlayhead*>(host_.liveOrganism(node));
    const double lag = exact_ || heads == nullptr
                           ? 0.0
                           : pictureLagSeconds(host_.blockSize(), host_.outputLatencySamples(),
                                               host_.sampleRate());
    for (int slot = 0; slot < clips.clipCount(); ++slot) {
        const auto n = std::to_string(slot + 1);
        const auto key = node + "/" + n;
        const auto path = paramText(node, "File" + n);
        if (path.isEmpty()) continue;
        live.insert(key);
        auto& d = decks_[key];
        d.owner = node;
        auto layer = openDeck(d, key, path);
        if (layer == nullptr) continue;
        VideoLayer::LoopRange r;
        r.in = paramOr(node, ("In" + n).c_str(), 0.0f);
        r.out = paramOr(node, ("Out" + n).c_str(), 0.0f);
        r.loop = paramOr(node, ("Loop" + n).c_str(), 1.0f) >= 0.5f;
        if (r.in != d.range.in || r.out != d.range.out || r.loop != d.range.loop) {
            d.range = r;
            layer->setLoopRange(r);
        }
        const double heard = heads != nullptr ? heads->clipSeconds(slot) : -1.0;
        if (heard >= 0.0) {
            followPlayhead(d, std::max(0.0, heard - lag), rate);
        } else if (std::abs(rate - d.lastRate) > 1.0e-3f) {
            d.lastRate = rate;
            layer->setRate(rate);
        }
        clips.noteClipLength(slot, layer->lengthSeconds());
        const bool wired = padOutletWired(node, slot);
        const bool onStage = slot == st.active || slot == st.outgoing || wired;
        if (launched && slot == st.active && heads == nullptr) layer->restart();
        if (d.staged != (onStage ? 1 : 0)) {
            d.staged = onStage ? 1 : 0;
            layer->setPaused(!onStage);
        }
        if (!onStage) continue;
        visual::Step ds;
        ds.kind = visual::Step::Deck;
        ds.node = key;
        auto f = layer->latestFrame();
        if (f != nullptr) d.hadFrame = true;
        ds.frame = std::move(f);
        ds.active = d.hadFrame;
        const int idx = (int) p.steps.size();
        p.steps.push_back(std::move(ds));
        if (wired) stepOf[node + "#" + n] = idx;
        if (slot == st.active) s.mixB = idx;
        else if (slot == st.outgoing) s.mixA = idx;
    }
    if (paramOr(node, "Mute", 0.0f) >= 0.5f) s.mixA = s.mixB = -1;
    s.mixFade = juce::jlimit(0.0f, 1.0f, st.phase);
}

int VisualPlanBuilder::stageTrackClip(const std::string& node, const VideoTimelineSource& track, const VideoTimelineSource::Cue& cue, bool wantFrame, visual::Plan& p, std::set<std::string>& live, int depth) {
    const auto tape = track.cueFile(cue.clip);
    if (auto* reel = dynamic_cast<VideoTimelineSource*>(host_.liveOrganism(tape));
        reel != nullptr && depth < kMaxReelDepth) {
        const double tempo = addressed_ ? atTempo_ : host_.model().clock.tempo;
        const double beat = cue.seconds * std::max(1.0, tempo) / kSecondsPerMinute;
        auto inner = reel->cueAt(beat, tempo);
        if (inner.clip < 0) return -1;
        inner.rolling = cue.rolling;
        inner.level *= cue.level;
        return stageTrackClip(node + "/c" + std::to_string(cue.clip), *reel, inner,
                              wantFrame, p, live, depth + 1);
    }
    const auto key = node + "/c" + std::to_string(cue.clip);
    live.insert(key);
    auto& d = decks_[key];
    d.owner = node;
    auto layer = openDeck(d, key, juce::String(tape));
    if (layer == nullptr) return -1;
    layer->chase(cue.seconds, exact_ ? 0.0 : cue.rolling ? cue.rate : 0.0);
    if (!wantFrame) return -1;
    if (exact_) settle(*layer, cue.seconds, d);
    visual::Step ds;
    ds.kind = visual::Step::Deck;
    ds.node = key;
    auto f = layer->latestFrame();
    if (f != nullptr) d.hadFrame = true;
    ds.frame = std::move(f);
    ds.active = d.hadFrame;
    const int idx = (int) p.steps.size();
    p.steps.push_back(std::move(ds));
    return idx;
}

bool VisualPlanBuilder::trackShowsInput(const std::string& node, const VideoTimelineSource& track) {
    if (addressed_) return false;
    const int monitor = (int) paramOr(node, "Monitor", 1.0f);
    const bool armed = paramOr(node, "Record", 0.0f) >= 0.5f;
    return monitor == 0 || (monitor == 1 && (armed || !host_.isPlaying()));
}

void VisualPlanBuilder::buildTrackStep(const std::string& node, const VideoTimelineSource& track, visual::Step& s, visual::Plan& p, std::set<std::string>& live, int input) {
    s.mixA = input;
    s.mixB = -1;
    s.mixFade = 0.0f;
    const auto cue = addressed_ ? track.cueAt(atBeat_, atTempo_) : track.cue();
    if (cue.clip >= 0) {
        const int deck = stageTrackClip(node, track, cue, input < 0, p, live);
        if (input < 0) {
            s.mixB = deck;
            s.mixFade = deck >= 0 ? cue.level : 0.0f;
        }
    }
    const auto next = addressed_ ? track.upcomingAt(atBeat_, atTempo_) : track.upcoming();
    if (next.clip >= 0 && next.clip != cue.clip) stageTrackClip(node, track, next, false, p, live);
}

void VisualPlanBuilder::followPlayhead(DeckState& d, double seconds, double rate) {
    const auto step = followStep(d.lastSeek, d.lastRate, seconds, (float) (exact_ ? 0.0 : rate));
    if (!step.chase) return;
    d.lastSeek = step.seconds;
    d.lastRate = step.rate;
    d.layer->chase(step.seconds, step.rate);
    if (exact_) settle(*d.layer, step.seconds, d);
}

void VisualPlanBuilder::buildDeckStep(const std::string& node, visual::Step& s) {
    const bool wantsStamp = paramOr(node, "Timestamp", 0.0f) >= 0.5f;
    auto& d = decks_[node];
    d.owner = node;
    auto* org = host_.liveOrganism(node);
    if (auto* cam = dynamic_cast<CamPreviewSource*>(org))
        return buildCameraStep(*cam, d, s);
    auto* deck = dynamic_cast<DeckControl*>(org);
    double at = 0.0, slipAt = 0.0;
    bool slipping = false;
    if (deck != nullptr) {
        const double sr = deck->playbackSampleRate();
        const double lag = exact_ ? 0.0
                                  : pictureLagSeconds(host_.blockSize(),
                                                      host_.outputLatencySamples(),
                                                      host_.sampleRate());
        const double ahead = sr > 0.0 ? (double) deck->playbackPositionSamples() / sr : 0.0;
        const double trim = (double) paramOr(node, "PictureSync", 0.0f) * 0.001;
        const double shift = trim - lag * std::abs(deck->playbackSpeed());
        at = std::max(0.0, ahead + shift);
        std::int64_t slip = 0;
        if (const auto* slipper = dynamic_cast<SlipPlayhead*>(org);
            !exact_ && sr > 0.0 && slipper != nullptr && slipper->slipPositionSamples(slip)) {
            slipping = true;
            slipAt = std::max(0.0, (double) slip / sr + shift);
        }
        if (wantsStamp) s.stamps.push_back({node, at});
    }
    const auto* held = dynamic_cast<LoadedPicture*>(org);
    if (openDeck(d, node, held != nullptr ? juce::String(held->loadedPicture())
                                          : paramText(node, "File")) == nullptr) return;
    if (deck != nullptr) {
        followPlayhead(d, slipping ? slipAt : at, deck->playbackSpeed());
    } else if (paramOr(node, "Follow", 0.0f) >= 0.5f) {
        const double span = d.layer->lengthSeconds();
        if (span > 0.0) followPlayhead(d, (double) paramOr(node, "Position", 0.0f) * span, 0.0);
    } else {
        d.lastSeek = -1.0;
        const auto rate = paramOr(node, "Rate", 1.0f);
        if (std::abs(rate - d.lastRate) > 1.0e-3f) {
            d.lastRate = rate;
            d.layer->setRate(rate);
        }
    }
    if (auto* vn = dynamic_cast<VideoNode*>(org)) {
        const unsigned t = vn->videoLaunchCount();
        if (!d.trigSeen) { d.trigSeen = true; d.lastTrig = t; }
        else if (t != d.lastTrig) { d.lastTrig = t; d.layer->restart(); }
    }
    auto f = d.layer->latestFrame();
    if (deck != nullptr && !exact_) {
        d.slip.remember(f, slipping, at);
        if (slipping)
            if (auto held = d.slip.at(at)) f = std::move(held);
    }
    if (f != nullptr) d.hadFrame = true;
    s.frame = std::move(f);
    s.active = d.hadFrame;
}

}
