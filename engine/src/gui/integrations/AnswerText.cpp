// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/AnswerText.h"

#include "gui/common/Localisation.h"

namespace hum::integrations {

namespace {

juce::String nothingChosen(Service service) {
    if (service == Service::TextToSound)
        return tr("answers.no-sound-maker-on", "Nothing that makes sound is switched on. Choose what does in Sample Lab.");
    return tr("answers.no-text-writer-on", "Nothing that writes text is switched on. Choose what does in the AI Assistant.");
}

}

juce::String answerProblem(Service service, const Answer& answer) {
    const juce::String detail(answer.detail);
    switch (answer.failure) {
        case Failure::None: return {};
        case Failure::NotOffered: return nothingChosen(service);
        case Failure::NoProgram:
            return tr("answers.no-program", "Its program was not found. Choose it in Settings > Integrations.");
        case Failure::Stopped: return tr("answers.stopped", "Stopped.");
        case Failure::NoResult:
            if (detail.isEmpty()) return tr("answers.nothing-came-back", "Nothing usable came back.");
            return tr("answers.nothing-usable", "Nothing usable came back: {detail}", {{"detail", detail}});
        case Failure::BadLink:
        case Failure::DidNotStart:
        case Failure::TimedOut:
        case Failure::TooMuchOutput:
        case Failure::ProgramFailed:
        case Failure::OutsideFolder: break;
    }
    if (detail.isEmpty()) return tr("answers.failed-silently", "It failed without saying why.");
    return detail;
}

}
