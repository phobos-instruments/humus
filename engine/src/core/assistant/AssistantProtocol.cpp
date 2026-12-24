// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/assistant/AssistantProtocol.h"

#include "core/api/HumusApi.h"
#include "core/assistant/HarnessTools.h"
#include "core/assistant/PromptAssembler.h"
#include "core/assistant/ToolRegistry.h"
#include "core/json/Json.h"

namespace hum {

namespace {

juce::var obj() { return juce::var(new juce::DynamicObject()); }

void set(juce::var& v, const char* key, const juce::var& value) {
    v.getDynamicObject()->setProperty(key, value);
}

juce::var asVar(const json::Value& v) { return juce::JSON::parse(juce::String(json::write(v))); }

}

juce::var assistantToolsSpec() {
    return asVar(harness::assemble({}, harness::inAppRegistry(), {}, false).tools);
}

juce::String assistantSystemPrompt() {
    return
        "You are the assistant inside Humus, a modular music patcher: boxes joined by cords, heard while they play. "
        "You change the person's live patch only by calling tools.\n"
        "Rules:\n"
        "- Each request starts with Patch now: the boxes, what plays them and what is heard. Trust it instead of calling list_patch.\n"
        "- A reply without tool calls changes nothing. Never write code, and never say an edit is done unless a tool did it.\n"
        "- Names: a box's name comes from Patch now or from add's answer, a class from list_classes, letter for letter. Call "
        "list_classes before adding a kind of box you have not seen, and choose by the line beside each class: names are often "
        "not plain words. Call describe before setting parameters you have not seen.\n"
        "- add answers the box's real name: connect it in a later reply, never in the same one as its add.\n"
        "- An error answer says what exists instead: read it, never repeat the same call.\n"
        "- A name with a slash is a box inside a pod; leave add's pod out unless the new box belongs in that pod.\n"
        "- Heard: a sound is heard only through cords that lead to the output (inlet 0 left, 1 right). For several sounds add "
        "a mixer, then add_to_mix each.\n"
        "- Played: a box is silent until something plays it, and add's answer says what does. A step grid: steps, then "
        "set_steps. Any other instrument: write_notes at bar 1 with loop true. A sequencer makes no sound: connect it with "
        "midi true to an instrument. A box that plays sound files needs a file: find_files, then set_param_text.\n"
        "- Asked for a patch or a track: set_tempo, three to five sounds that suit the style, something playing each, every one "
        "heard, then transport play_from_start.\n"
        "- Levels: measure, never guess. levels while playing; automix balances; fix clipping by turning the loudest sources down.\n"
        "- When it cannot be done here, or is too open to act on safely, call cannot_do instead of doing something else.\n"
        "- Change only what was asked; never remove boxes the person did not name. One reply is one Undo step.\n"
        "- Final reply: one to three plain sentences on what you did. No markdown, no offers of more help.";
}

juce::String progressLine(const ToolCall& c) {
    const auto& in = c.input;
    const auto s = [&](const char* k) { return in[k].toString(); };
    const auto arrow = juce::String::fromUTF8(" \xe2\x86\x92 ");
    if (c.name == "list_patch") return "Reading the patch";
    if (c.name == harness::kCannotDo) return "Saying it cannot be done here";
    if (c.name == harness::kLoad) return s("skill").isNotEmpty() ? "Reading the steps for " + s("skill") : juce::String("Picking up more tools");
    if (c.name == "list_classes") return "Browsing the organism classes";
    if (c.name == "describe") return "Inspecting " + s("name");
    if (c.name == "levels") return "Listening to the levels";
    if (c.name == "spectrum") return "Analysing the spectrum";
    if (c.name == "automix") return "Auto-balancing the mix";
    if (c.name == "add")
        return "Adding a " + s("class")
               + (in.hasProperty("pod") && s("pod").isNotEmpty() ? " in " + s("pod")
                                                                 : juce::String());
    if (c.name == "remove") return "Removing " + s("name");
    if (c.name == "rename") return "Renaming " + s("name") + arrow + s("new_name");
    if (c.name == "replace") return "Turning " + s("name") + " into a " + s("class");
    if (c.name == "resize") return "Resizing " + s("name");
    if (c.name == "connect")
        return ((bool) in["midi"] ? "Patching MIDI " : (bool) in["video"] ? "Patching video " : "Patching ") + s("src") + arrow + s("dst");
    if (c.name == "disconnect")
        return ((bool) in["midi"] ? "Unpatching MIDI " : "Unpatching ") + s("src") + arrow
               + s("dst");
    if (c.name == "set_param")
        return "Setting " + s("name") + " " + s("param") + " to " + s("value");
    if (c.name == "set_param_text") return "Setting " + s("name") + " " + s("param");
    if (c.name == "set_tempo") return "Setting tempo to " + s("bpm") + " BPM";
    if (c.name == "add_to_mix") return "Putting " + s("name") + " in the mix";
    if (c.name == "presets") return "Looking at the presets of " + s("name");
    if (c.name == "load_preset") return "Loading " + s("preset") + " on " + s("name");
    if (c.name == "steps") return "Reading the steps of " + s("name");
    if (c.name == "set_steps") return "Writing steps for " + s("name");
    if (c.name == "find_files") return s("words").isEmpty() ? juce::String("Looking in the Library") : "Looking in the Library for " + s("words");
    if (c.name == "write_notes") return "Writing notes for " + s("name");
    if (c.name == "switch_automation")
        return ((bool) in["on"] ? "Switching on the automation of " : "Switching off the automation of ") + s("name");
    if (c.name == "transport")
        return s("action") == "stop" ? juce::String("Stopping the transport")
                                     : juce::String("Starting playback");
    return c.name;
}

bool looksLikePhantomEdits(const juce::String& text) {
    const int fence = text.indexOf("```");
    if (fence < 0) return false;
    const int close = text.indexOf(fence + 3, "```");
    const auto body = close > fence ? text.substring(fence + 3, close)
                                    : text.substring(fence + 3);
    return body.contains("(");
}

juce::String toolNudge() {
    return "Nothing in that reply executed - there is no code API and no edit "
           "happened. The patch is only changed by CALLING your tools (add, connect, "
           "set_param, automix, ...). Redo the work now with real tool calls, checking "
           "list_classes for what actually exists.";
}

bool claimsEdits(const juce::String& text) {
    const juce::String hay = " " + text.toLowerCase();
    static const char* markers[] = {
        " i've applied",  " i applied",  " i've added",    " i added",
        " i've set",      " i set ",     " i've adjusted",  " i adjusted",
        " i've connected"," i connected"," i've removed",   " i removed",
        " i've replaced", " i replaced", " i've inserted",  " i inserted",
        " i've ducked",   " i ducked",   " i've filtered",  " i filtered",
        " i've renamed",  " i renamed",  " i've patched",   " i patched",
        " i've created",  " i created",  " i've raised",    " i raised",
        " i've lowered",  " i lowered",  " i've rebalanced"," i've re-balanced",
        " i've staged",   " i've tuned", " i've improved",  " the patch now ",
    };
    for (const auto* m : markers)
        if (hay.contains(m)) return true;
    return false;
}

juce::String editClaimNudge() {
    return "Your last reply CLAIMS changes, but no editing tool ran this turn - "
           "the patch is untouched. Either make the edits now with real tool calls "
           "(add, connect, set_param, ...) or state plainly that you changed "
           "nothing. Never describe an edit as done unless a tool call did it.";
}

juce::String silenceNudge() {
    return "Your last reply was empty: no text and no tool call. Answer the request "
           "above now. If it needs a change to the patch, call the tools that make it; "
           "if it is unclear, ask one short question.";
}

juce::String unheardNudge(const juce::StringArray& boxes, const juce::String& output) {
    return "The work is not finished: no cord leads from these boxes to " + output + ", so nobody hears them: "
           + boxes.joinIntoString(", ") + ". Connect what should be heard now with tool calls (add_to_mix does it in one), "
           "and remove what is not needed. If a class did not exist, choose another from list_classes. If the "
           "person wanted them left apart, say so. Then say in one to three sentences what the patch does.";
}

juce::String silentNudge(const juce::String& boxesAndReasons, const juce::String& request) {
    return "The work is not finished: Humus listened to the first four bars, and these boxes give nothing to hear:\n"
           + boxesAndReasons + "\nThe person asked: \"" + request + "\". If that only asks for a box to be there, change nothing "
           "more and say what will play it. Otherwise give every one of them something to play now, with tool calls, in a style "
           "that suits what was asked, and start playback with transport play_from_start. Then say in one to three sentences "
           "what the patch plays.";
}

bool composes(const ToolCall& call) {
    if (call.name == "transport") return call.input["action"].toString() != "stop";
    return call.name == "set_tempo" || call.name == "write_notes" || call.name == "set_steps";
}

ToolCall asInApp(ToolCall call) {
    if (call.name != "list_classes") return call;
    auto input = obj();
    set(input, "about", true);
    call.input = input;
    return call;
}

juce::String extractText(const juce::var& response) {
    juce::String text;
    if (const auto* blocks = response["content"].getArray())
        for (const auto& b : *blocks)
            if (b["type"].toString() == "text") text << b["text"].toString();
    return text;
}

std::vector<ToolCall> extractToolCalls(const juce::var& response) {
    std::vector<ToolCall> out;
    if (const auto* blocks = response["content"].getArray())
        for (const auto& b : *blocks)
            if (b["type"].toString() == "tool_use")
                out.push_back({b["id"].toString(), b["name"].toString(), b["input"]});
    return out;
}

bool wantsTools(const juce::var& response) {
    return response["stop_reason"].toString() == "tool_use";
}

juce::var userMessage(const juce::String& text) {
    auto m = obj();
    set(m, "role", "user");
    set(m, "content", text);
    return m;
}

juce::var assistantMessage(const juce::var& response) {
    auto m = obj();
    set(m, "role", "assistant");
    set(m, "content", response["content"]);
    return m;
}

juce::var assistantTextMessage(const juce::String& text) {
    auto block = obj();
    set(block, "type", "text");
    set(block, "text", text);
    auto m = obj();
    set(m, "role", "assistant");
    set(m, "content", juce::Array<juce::var>{block});
    return m;
}

juce::var toolResultsMessage(
        const std::vector<std::pair<juce::String, juce::String>>& idAndContent) {
    juce::Array<juce::var> blocks;
    for (const auto& [id, content] : idAndContent) {
        auto b = obj();
        set(b, "type", "tool_result");
        set(b, "tool_use_id", id);
        set(b, "content", content);
        blocks.add(b);
    }
    auto m = obj();
    set(m, "role", "user");
    set(m, "content", blocks);
    return m;
}

}
