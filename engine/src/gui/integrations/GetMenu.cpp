// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/GetMenu.h"

#include <utility>

#include "core/packs/Roles.h"
#include "gui/common/Localisation.h"
#include "gui/host/BrickHost.h"
#include "gui/integrations/LinePrompt.h"
#include "hum/Organism.h"
#include "hum/caps/Video.h"

namespace hum::integrations {

namespace {

enum Item { GetSound, GetVideo, MakeSound };

GetOffer offerFor(BrickHost& host, FileTarget target, bool takesSound, bool takesVideo) {
    GetOffer offer;
    auto* calls = host.serviceCalls();
    if (calls == nullptr || target.param.empty()) return offer;
    offer.sound = takesSound && calls->canGet(Want::Sound);
    offer.video = takesVideo && calls->canGet(Want::Video);
    offer.makeSound = takesSound && calls->canMakeSound();
    offer.target = std::move(target);
    return offer;
}

}

GetOffer slotGetOffer(BrickHost& host, const std::string& organism, const std::string& param, bool takesSound,
                      bool takesVideo) {
    return offerFor(host, {organism, param}, takesSound, takesVideo);
}

GetOffer boxGetOffer(BrickHost& host, const std::string& organism) {
    const auto* cm = host.model().byName(organism);
    if (cm == nullptr) return {};
    const bool video = dynamic_cast<VideoNode*>(host.liveOrganism(organism)) != nullptr;
    return offerFor(host, {organism, promisedFileParam(cm->classRaw)}, true, video);
}

void addGetItems(juce::PopupMenu& menu, const GetOffer& offer, int firstId) {
    if (!offer.any()) return;
    if (menu.getNumItems() > 0) menu.addSeparator();
    if (offer.sound) menu.addItem(firstId + GetSound, tr("get-menu.get-sound", "Get sound from link..."));
    if (offer.video) menu.addItem(firstId + GetVideo, tr("get-menu.get-video", "Get video from link..."));
    if (offer.makeSound) menu.addItem(firstId + MakeSound, tr("get-menu.make-sound", "Make sound..."));
}

bool runGetItem(BrickHost& host, const GetOffer& offer, int chosen, int firstId, juce::Rectangle<int> anchor) {
    if (chosen == firstId + MakeSound) {
        if (host.openSoundMaker(offer.target.organism, offer.target.param)) return true;
        LinePrompt::show(anchor,
                         LinePrompt::words(tr("get-menu.describe-sound", "Describe the sound"),
                                           tr("get-menu.describe-sound-example", "warm tape hiss with distant thunder")),
                         [&host, target = offer.target](std::string words) {
                             if (auto* calls = host.serviceCalls()) calls->makeSound(words, target);
                         });
        return true;
    }
    if (chosen != firstId + GetSound && chosen != firstId + GetVideo) return false;
    const auto want = chosen == firstId + GetVideo ? Want::Video : Want::Sound;
    const auto title = want == Want::Video ? tr("get-menu.paste-video", "Paste the link to a video")
                                           : tr("get-menu.paste-sound", "Paste the link to a sound");
    LinePrompt::show(anchor, LinePrompt::link(title), [&host, want, target = offer.target](std::string link) {
        if (auto* calls = host.serviceCalls()) calls->get(link, want, target);
    });
    return true;
}

}
