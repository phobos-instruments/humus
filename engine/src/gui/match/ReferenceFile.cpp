// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/match/ReferenceFile.h"

#include "hum/dsp/SoundFileBuffer.h"

namespace hum::match {

std::shared_ptr<const StereoAudio> readReference(const std::string& path, const std::function<bool()>& abandon) {
    juce::AudioBuffer<float> buffer;
    SoundFileInfo info;
    if (!loadSoundFile(path, buffer, info, {}, kLongestReferenceSeconds, abandon)) return nullptr;
    if (buffer.getNumChannels() <= 0 || buffer.getNumSamples() <= 0) return nullptr;
    auto audio = std::make_shared<StereoAudio>();
    audio->sampleRate = info.sampleRate;
    audio->append(buffer.getArrayOfReadPointers(), buffer.getNumChannels(), buffer.getNumSamples());
    return audio;
}

}
