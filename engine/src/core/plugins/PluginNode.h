// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

#include <juce_audio_basics/juce_audio_basics.h>

namespace hum {

class PluginNode {
public:
    virtual ~PluginNode() = default;

    virtual const std::string& classRaw() const = 0;

    virtual std::string getStateBase64() const = 0;
    virtual void setStateBase64(const std::string& base64) = 0;

    virtual void queueMidiMessage(const juce::MidiMessage& m) = 0;

    virtual bool hasEditor() const = 0;

    virtual float paramValue(int index) const = 0;

    virtual bool responding() const { return true; }
    virtual bool layoutChanged() const { return false; }
    virtual void adoptLayout() {}
    virtual int touchedParam(unsigned& stamp) const {
        stamp = 0;
        return -1;
    }
    virtual std::string paramLabel(int) const { return {}; }
    virtual std::string paramText(int) const { return {}; }
    virtual unsigned labelStamp() const { return 0; }
};

}
