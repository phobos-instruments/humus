// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <memory>
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

#include "core/assistant/RecipeSynth.h"
#include "core/integrations/Provider.h"

namespace hum::integrations {

inline constexpr const char* kBuiltInSound = "humus-sound";
inline constexpr int kMostRecipes = 8;

std::shared_ptr<const Provider> builtInSound();
juce::File samplesFolder();
std::vector<std::string> renderRecipes(const std::vector<Recipe>& recipes, const juce::File& folder);
std::string recipeAsk(const std::string& words, const json::Value& hints);

}
