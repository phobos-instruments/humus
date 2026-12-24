// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <juce_audio_processors/juce_audio_processors.h>

#include "core/params/ParamSchema.h"
#include "hum/Organism.h"

namespace hum {

class PluginHost {
public:
    static PluginHost& instance();

    juce::AudioPluginFormatManager& formats() { return formats_; }
    juce::KnownPluginList& knownPlugins() { return list_; }

    static std::string classRawFor(const juce::PluginDescription& desc);
    std::unique_ptr<juce::PluginDescription> descriptionFor(const std::string& classRaw) const;

    std::unique_ptr<juce::AudioPluginInstance> createInstance(const juce::PluginDescription& desc,
                                                              double sampleRate, int blockSize,
                                                              std::string& error);

    static OrganismPtr createOrganism(const std::string& classRaw);

    bool createsOnlyAsync(const juce::PluginDescription& desc);
    std::unique_ptr<juce::AudioPluginInstance> takeAsyncInstance(const std::string& classRaw,
                                                                 const juce::PluginDescription& desc);
    bool prepareAsync(const std::string& classRaw, const juce::PluginDescription& desc, int count);
    int addAsyncReadyListener(std::function<void()> listener);
    void removeAsyncReadyListener(int id);

    using Retirer = std::function<void(std::unique_ptr<juce::AudioPluginInstance>, const std::string& classRaw)>;
    void setRetirer(Retirer retirer) { retirer_ = std::move(retirer); }
    void retire(std::unique_ptr<juce::AudioPluginInstance> instance, const std::string& classRaw);
    static void destroyNow(std::unique_ptr<juce::AudioPluginInstance> instance, const std::string& classRaw);
    int instancesMade() const { return instancesMade_; }

    std::vector<std::string> classRawList() const;
    static std::vector<std::string> allPaletteClasses();
    bool isPluginClass(const std::string& classRaw) const;
    bool isInstrument(const std::string& classRaw);
    std::string vendorOf(const std::string& classRaw);

    const std::vector<ParamDesc>& schemaFor(const std::string& classRaw);
    const std::vector<ParamDesc>& learnFrom(const std::string& classRaw, juce::AudioPluginInstance& instance);
    void forgetSchemaFor(const std::string& classRaw) { schemaCache_.erase(classRaw); ioCache_.erase(classRaw); }
    static constexpr int kMaxParams = 256;

    struct PluginIoFacts {
        int ins = 2, outs = 2;
        bool acceptsMidi = false, producesMidi = false, hasEditor = true;
    };
    const PluginIoFacts& ioFactsFor(const std::string& classRaw);

    std::string knownListToXml() const;
    void restoreKnownListFromXml(const std::string& xml);

    void setBridgeExe(const juce::File& exe) { bridgeExe_ = exe; }
    const juce::File& bridgeExe() const { return bridgeExe_; }
    void setBridgePolicy(std::function<bool(const std::string& classRaw)> p) {
        bridgePolicy_ = std::move(p);
    }
    bool shouldBridge(const std::string& classRaw) const {
        return bridgeExe_ != juce::File() && bridgePolicy_ && bridgePolicy_(classRaw);
    }

private:
    PluginHost();

    struct PaletteFacts { std::string vendor; bool instrument = false; };
    const PaletteFacts* paletteFactsFor(const std::string& classRaw);
public:
    void invalidatePaletteFacts() {
        factsCache_.clear();
        factsCount_ = -1;
        paletteGeneration_.fetch_add(1);
    }
    unsigned paletteGeneration() const { return paletteGeneration_.load(); }

private:
    juce::AudioPluginFormatManager formats_;
    juce::KnownPluginList list_;
    std::unordered_map<std::string, PaletteFacts> factsCache_;
    int factsCount_ = -1;
    std::atomic<unsigned> paletteGeneration_{0};
    std::unordered_map<std::string, std::vector<ParamDesc>> schemaCache_;
    std::unordered_map<std::string, PluginIoFacts> ioCache_;
    juce::File bridgeExe_;
    std::function<bool(const std::string&)> bridgePolicy_;
    Retirer retirer_;
    int instancesMade_ = 0;

    struct AsyncWait {
        std::vector<std::unique_ptr<juce::AudioPluginInstance>> ready;
        bool inFlight = false;
        bool failed = false;
    };
    void startAsync(const std::string& classRaw, const juce::PluginDescription& desc);
    void landAsyncInstance(const std::string& classRaw, std::unique_ptr<juce::AudioPluginInstance> instance);
    std::unordered_map<std::string, AsyncWait> async_;
    std::map<int, std::function<void()>> asyncListeners_;
    int nextAsyncListener_ = 0;
};

}
