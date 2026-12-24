// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "core/app/AppPaths.h"
#include "core/graph/AudioGraph.h"
#include "core/graph/GraphIo.h"
#include "core/graph/SongTracks.h"
#include "core/integrations/FolderCheck.h"
#include "core/integrations/IntegrationFiles.h"
#if HUM_INTEGRATION_RUN
#include "gui/integrations/HeadlessRun.h"
#include "gui/integrations/IntegrationCommands.h"
#endif
#include "io/FfmpegAudioFormat.h"
#include "hum/Number.h"
#include "hum/Registry.h"
#include "io/PatchDocument.h"
#include "io/PatchLoader.h"
#include "io/WavWriter.h"
#include <juce_gui_basics/juce_gui_basics.h>

#include "core/packs/PackLoader.h"
#include "core/packs/PackRegistry.h"
#include "hum_addon_packs.h"
#include "core/plugins/PluginHost.h"
#include "core/plugins/PluginListStore.h"
#include "gui/plugins/clap/ClapFormat.h"
#include "core/tuning/TuningProbe.h"
#include "core/tuning/TuningProbeStore.h"
#include "hum/caps/Audio.h"
#include "hum/caps/Params.h"

#include <HumBuildId.h>

#if HUM_LIVE_AUDIO
#include <juce_audio_devices/juce_audio_devices.h>

#include "hum/dsp/DspMath.h"
#endif

#if HUM_INTEGRATION_RUN && JUCE_MAC
namespace juce {
void initialiseNSApplication();
}
#endif

using namespace hum;

namespace {

struct Override { std::string organism, param; double value; };

struct Opts {
    double seconds = 10.0;
    double sampleRate = kDefaultSampleRate;
    int block = 512;
    unsigned seed = 0;
    bool seedSet = false;
    std::vector<Override> sets;
};

Opts parseOpts(int argc, char** argv, int from) {
    Opts o;
    for (int i = from; i < argc; ++i) {
        std::string a = argv[i];
        auto nextStr = [&]() -> std::string { return (i + 1 < argc) ? argv[++i] : ""; };
        auto nextNum = [&] { return (i + 1 < argc) ? hum::scanDouble(argv[++i]) : 0.0; };
        if (a == "--seconds") o.seconds = nextNum();
        else if (a == "--sr") o.sampleRate = nextNum();
        else if (a == "--block") o.block = (int) nextNum();
        else if (a == "--seed") { o.seed = (unsigned) std::atoi(nextStr().c_str()); o.seedSet = true; }
        else if (a == "--set") {
            std::string spec = nextStr();
            auto dot = spec.find('.'), eq = spec.find('=');
            if (dot != std::string::npos && eq != std::string::npos && dot < eq)
                o.sets.push_back({spec.substr(0, dot), spec.substr(dot + 1, eq - dot - 1),
                                  hum::scanDouble(spec.substr(eq + 1).c_str())});
        }
    }
    return o;
}

void applyOverrides(AudioGraph& g, const std::vector<Override>& sets) {
    for (const auto& s : sets) {
        Organism* c = g.find(s.organism);
        if (!c) { std::cerr << "warn: no organism '" << s.organism << "'\n"; continue; }
        Parameter* p = c->params.byName(s.param);
        if (!p) { std::cerr << "warn: " << s.organism << " has no param '" << s.param << "'\n"; continue; }
        p->value = s.value;
        p->rangeMin = p->rangeMax = s.value;
    }
}

void restoreKnownPlugins() {
    hum::claphost::enableClapHosting();
    hum::PluginHost::instance().restoreKnownListFromXml(hum::pluginListStore::load());
}

MasterTap* findSoundOut(AudioGraph& g) {
    return findMasterTap(g);
}

int cmdInfo(const std::string& path) {
    PatchDocumentModel doc;
    std::string err;
    if (!parsePatchFile(path, doc, err)) { std::cerr << "error: " << err << "\n"; return 1; }
    int native = 0, au = 0;
    for (auto& c : doc.organisms) (c.kind == "au" ? au : native)++;
    std::cout << "version " << doc.version << "  tempo " << doc.clock.tempo << "\n"
              << "organisms: " << doc.organisms.size()
              << " (" << native << " native, " << au << " AU)\n"
              << "connections : " << doc.connections.size() << "\n";
    registerBuiltinOrganisms();
    PackLoader::instance().loadInstalledPacks();
    restoreKnownPlugins();
    for (auto& c : doc.organisms) {
        bool known = Registry::instance().isKnown(c.displayClass);
        std::cout << "  " << (known ? "[x] " : "[ ] ") << c.name
                  << "  (" << c.displayClass << ", " << c.kind << ")\n";
    }
    return 0;
}

int cmdRender(const std::string& path, const std::string& out, const Opts& o) {
    PatchDocumentModel doc;
    std::string err;
    if (!parsePatchFile(path, doc, err)) { std::cerr << "error: " << err << "\n"; return 1; }

    if (o.seedSet) setRenderSeed(o.seed);
    PackLoader::instance().loadInstalledPacks();
    restoreKnownPlugins();

    AudioGraph graph;
    if (!buildGraph(doc, graph, err)) { std::cerr << "error: " << err << "\n"; return 1; }
    applyOverrides(graph, o.sets);
    graph.prepare(o.sampleRate, o.block, doc.clock.tempo);
    primeNoteTracks(graph, doc);

    MasterTap* so = findSoundOut(graph);
    if (!so) { std::cerr << "error: patch has no SoundOut\n"; return 1; }

    const int64_t total = (int64_t) (o.seconds * o.sampleRate);
    const int channels = so->channels();
    std::vector<std::vector<float>> outBuf((size_t) channels);

    for (const auto& cls : graph.pluginsNeedingVerdict()) {
        hum::TuningProbeVerdict v;
        if (!hum::tuningProbeStore::lookup(cls, 0, v)) {
            v = hum::probeTuning(cls);
            hum::tuningProbeStore::store(cls, 0, v);
        }
        graph.setBendVerdict(cls, v != hum::TuningProbeVerdict::SpeaksMts);
    }

    int64_t done = 0;
    while (done < total) {
        int n = (int) std::min<int64_t>(o.block, total - done);
        graph.pumpPluginTunings();
        graph.processBlock(n);
        for (int c = 0; c < channels; ++c) {
            const float* src = so->channelData(c);
            outBuf[(size_t) c].insert(outBuf[(size_t) c].end(), src, src + so->lastBlockLength());
        }
        done += n;
    }

    if (!writeWav(out, outBuf, o.sampleRate)) { std::cerr << "error: could not write " << out << "\n"; return 1; }
    std::cout << "rendered " << o.seconds << "s (" << channels << "ch @ "
              << o.sampleRate << ") -> " << out << "\n";
    if (graph.hasFeedback()) std::cout << "note: patch contains feedback loop(s)\n";
    return 0;
}

#if HUM_LIVE_AUDIO
int cmdPlay(const std::string& path, const Opts& o) {
    PatchDocumentModel doc; std::string err;
    if (!parsePatchFile(path, doc, err)) { std::cerr << "error: " << err << "\n"; return 1; }
    auto graph = std::make_shared<AudioGraph>();
    if (!buildGraph(doc, *graph, err)) { std::cerr << "error: " << err << "\n"; return 1; }
    applyOverrides(*graph, o.sets);

    struct Cb : juce::AudioIODeviceCallback {
        std::shared_ptr<AudioGraph> g; MasterTap* so = nullptr; int block = 512; double sr = (int) kDefaultSampleRate;
        const PatchDocumentModel* doc = nullptr;
        void audioDeviceAboutToStart(juce::AudioIODevice* d) override {
            sr = d->getCurrentSampleRate(); block = d->getCurrentBufferSizeSamples();
            g->prepare(sr, block, g->transport().tempo());
            primeNoteTracks(*g, *doc);
            so = nullptr;
            so = findMasterTap(*g);
        }
        void audioDeviceIOCallbackWithContext(const float* const*, int, float* const* out,
                                              int numOut, int numSamples,
                                              const juce::AudioIODeviceCallbackContext&) override {
            g->processBlock(numSamples);
            for (int c = 0; c < numOut; ++c) {
                if (so && c < so->channels()) std::memcpy(out[c], so->channelData(c), sizeof(float) * (size_t) numSamples);
                else std::memset(out[c], 0, sizeof(float) * (size_t) numSamples);
            }
        }
        void audioDeviceStopped() override {}
    } cb;
    cb.g = graph; cb.block = o.block; cb.doc = &doc;
    graph->transport().prepare(o.sampleRate, doc.clock.tempo);

    juce::AudioDeviceManager dm;
    juce::String e = dm.initialiseWithDefaultDevices(0, 2);
    if (e.isNotEmpty()) { std::cerr << "audio init failed: " << e << "\n"; return 1; }
    dm.addAudioCallback(&cb);
    std::cout << "playing " << path << " - press Enter to stop...\n";
    std::cin.get();
    dm.removeAudioCallback(&cb);
    return 0;
}
#endif

int cmdCheckIntegration(const std::string& folder) {
    const auto problems = integrations::folderProblems(folder, HUM_VERSION);
    for (const auto& p : problems) std::cout << "problem: " << p << "\n";
    if (problems.empty())
        std::cout << "fingerprint: " << integrations::fingerprintOf(folder, integrations::Counting::AsPacked) << "\n";
    std::cout << (problems.empty() ? "ok: " : "not ok: ") << folder << "\n";
    return problems.empty() ? 0 : 1;
}

#if HUM_INTEGRATION_RUN
constexpr int kLoopCheckMs = 20;

struct LoopUntil final : juce::Timer {
    explicit LoopUntil(const std::function<bool()>& d) : done(d) {}
    void timerCallback() override {
        if (!done()) return;
        stopTimer();
        juce::MessageManager::getInstance()->stopDispatchLoop();
    }
    const std::function<bool()>& done;
};

void runLoopUntil(const std::function<bool()>& done) {
    if (done()) return;
    LoopUntil loop(done);
    loop.startTimer(kLoopCheckMs);
#if JUCE_MAC
    juce::initialiseNSApplication();
#endif
    juce::MessageManager::getInstance()->runDispatchLoop();
}

bool readRunOption(integrations::HeadlessRun& run, const std::string& option, const std::string& value) {
    if (option == "--input") run.input = value;
    else if (option == "--box") run.box = value;
    else if (option == "--patch") run.patch = value;
    else if (option == "--seconds") run.seconds = std::atof(value.c_str());
    else if (const auto eq = value.find('='); option == "--set" && eq != std::string::npos)
        run.settings.emplace_back(value.substr(0, eq), value.substr(eq + 1));
    else return false;
    return true;
}

int cmdRunIntegration(int argc, char** argv, int from) {
    integrations::HeadlessRun run;
    run.folder = argv[from];
    int i = from + 1;
    if (i < argc && argv[i][0] != '-') run.command = argv[i++];
    for (; i + 1 < argc; i += 2)
        if (!readRunOption(run, argv[i], argv[i + 1])) {
            std::cerr << "unknown option " << argv[i] << "\n";
            return 2;
        }
    if (i != argc) {
        std::cerr << argv[i] << " needs a value\n";
        return 2;
    }
    return integrations::runHeadless(run, std::cout, runLoopUntil);
}
#endif

int cmdIntegration(int argc, char** argv) {
    const std::string sub = argv[2];
#if HUM_INTEGRATION_RUN
    if (integrations::isIntegrationCommand(sub))
        return integrations::runIntegrationCommand(std::vector<std::string>(argv + 2, argv + argc), std::cout);
#endif
    if (argc < 4) return 2;
    if (sub == "check") return cmdCheckIntegration(argv[3]);
#if HUM_INTEGRATION_RUN
    if (sub == "run") return cmdRunIntegration(argc, argv, 3);
#else
    if (sub == "run") {
        std::cerr << "this hum was built without the host (HUM_GUI=OFF), so it cannot run an integration\n";
        return 1;
    }
#endif
    return 2;
}

void usage() {
    std::cout << "usage:\n"
              << "  hum info   <patch.hum|.amh>\n"
              << "  hum render <patch.hum|.amh> <out.wav> [--seconds N --sr 44100 --block 512]\n"
              << "             [--seed N] [--set Organism.Param=value ...]\n"
#if HUM_LIVE_AUDIO
              << "  hum play   <patch.hum|.amh>\n"
#endif
              << "  hum integration list      [--tsv]\n"
              << "  hum integration install   <file.zip> [--yes] [--on] [--replace-mine]\n"
              << "  hum integration on|off    <id> [--accept-change]\n"
              << "  hum integration uninstall <id>\n"
              << "                        (each takes --user-folder <dir> to work on another Humus folder)\n"
              << "  hum integration check <folder>\n"
              << "  hum integration run   <folder> [command] [--input JSON] [--set key=value ...]\n"
              << "                        [--box Class|name] [--patch file.hum] [--seconds N]\n"
              << "  hum --version\n"
        ;
}

}

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI juceInit;
    hum::installExtraSoundFormats();
#ifdef HUM_STATIC_ADDON_PACKS
    registerBuiltinOrganisms();
    registerStaticAddonPacks();
#endif
    if (argc >= 2 && (std::string(argv[1]) == "--version"
                      || std::string(argv[1]) == "version")) {
        std::cout << "hum " << HUM_VERSION << " (" << HUM_BUILD_ID << ") "
                  << PackLoader::platformTag() << "\n";
        return 0;
    }
    if (argc < 3) { usage(); return 2; }
    std::string cmd = argv[1];
    std::string file = argv[2];

    if (cmd == "info") return cmdInfo(file);
    if (cmd == "integration") {
        const int code = cmdIntegration(argc, argv);
        if (code == 2) usage();
        return code;
    }
    if (cmd == "render") {
        if (argc < 4) { usage(); return 2; }
        return cmdRender(file, argv[3], parseOpts(argc, argv, 4));
    }
#if HUM_LIVE_AUDIO
    if (cmd == "play") return cmdPlay(file, parseOpts(argc, argv, 3));
#endif
    usage();
    return 2;
}
