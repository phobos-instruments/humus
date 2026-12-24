# The Humus API spec (sdk/api/humus-api.json) is the one list of operations
# the assistant, MCP and integrations offer. It is compiled in as bytes, so
# the app never looks for it on disk; editing it reconfigures and rebuilds.
set(HUM_API_SPEC "${CMAKE_CURRENT_SOURCE_DIR}/../sdk/api/humus-api.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${HUM_API_SPEC}")
file(READ "${HUM_API_SPEC}" HUM_API_HEX HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," HUM_API_BYTES "${HUM_API_HEX}")
string(REPLACE "0x0a," "0x0a,\n" HUM_API_BYTES "${HUM_API_BYTES}")
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/HumusApiText.cpp"
  CONTENT "#include \"core/api/HumusApiText.h\"\nnamespace hum::api {\nconst unsigned char kHumusApiBytes[] = {\n@HUM_API_BYTES@\n};\nconst std::size_t kHumusApiSize = sizeof(kHumusApiBytes);\n}\n"
  @ONLY)

# The integrations built into the app, such as the MCP server, are declared by
# an integration.json each under resources/integrations/, compiled in the same
# way, so the app lists them beside the installed ones without a folder on disk.
file(GLOB HUM_BUILT_IN_MANIFESTS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/resources/integrations/*/integration.json")
list(SORT HUM_BUILT_IN_MANIFESTS)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${HUM_BUILT_IN_MANIFESTS})
set(HUM_BUILT_IN_ARRAYS "")
set(HUM_BUILT_IN_LIST "")
set(HUM_BUILT_IN_INDEX 0)
foreach(manifest IN LISTS HUM_BUILT_IN_MANIFESTS)
  file(READ "${manifest}" manifest_hex HEX)
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," manifest_bytes "${manifest_hex}")
  string(APPEND HUM_BUILT_IN_ARRAYS "const unsigned char kManifest${HUM_BUILT_IN_INDEX}[] = {${manifest_bytes}};\n")
  string(APPEND HUM_BUILT_IN_LIST "{reinterpret_cast<const char*>(kManifest${HUM_BUILT_IN_INDEX}), sizeof(kManifest${HUM_BUILT_IN_INDEX})},")
  math(EXPR HUM_BUILT_IN_INDEX "${HUM_BUILT_IN_INDEX} + 1")
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/BuiltInManifests.cpp"
  CONTENT "#include \"core/integrations/BuiltInManifests.h\"\nnamespace hum::integrations {\nnamespace {\n@HUM_BUILT_IN_ARRAYS@}\nstd::vector<std::string_view> builtInManifests() { return {@HUM_BUILT_IN_LIST@}; }\n}\n"
  @ONLY)

# The JUCE-free half of the host: JSON, pack and preset loading, the param
# schema, the faceplate controller, the brick models and the piano roll model.
# It links nothing from JUCE, so a JUCE include anywhere in it fails to
# compile; hum_core links it for the app, hum_face_probe for the purity probe
# (docs/dev/headless-host-and-bricks.md, Part E).
add_library(hum_models STATIC
  ${CMAKE_CURRENT_BINARY_DIR}/generated/HumusApiText.cpp
  ${CMAKE_CURRENT_BINARY_DIR}/generated/BuiltInManifests.cpp
  src/core/api/HumusApi.cpp
  src/core/api/SchemaCheck.cpp
  src/core/app/Catalogue.cpp
  src/core/app/LanguageCatalogue.cpp
  src/core/app/PageLanguage.cpp
  src/core/app/PluralRule.cpp
  src/core/app/PoFile.cpp
  src/core/app/ReleaseNotes.cpp
  src/core/assistant/ClassHints.cpp
  src/core/assistant/ControlShortlist.cpp
  src/core/assistant/HarnessTools.cpp
  src/core/assistant/HistoryTrimmer.cpp
  src/core/assistant/IntegrationTools.cpp
  src/core/assistant/ModelProfile.cpp
  src/core/assistant/PromptAssembler.cpp
  src/core/assistant/Router.cpp
  src/core/assistant/Skill.cpp
  src/core/assistant/StateCard.cpp
  src/core/assistant/ToolRegistry.cpp
  src/core/assistant/TurnOutcome.cpp
  src/core/audio/AudioGlitches.cpp
  src/core/browser/BrowserIndex.cpp
  src/core/browser/BrowserModel.cpp
  src/core/browser/BrowserPlaces.cpp
  src/core/browser/SharedFiles.cpp
  src/core/browser/BrowserQuery.cpp
  src/core/browser/FileIndex.cpp
  src/core/browser/FolderScan.cpp
  src/core/browser/FileIndexStore.cpp
  src/core/browser/FileKind.cpp
  src/core/video/VideoFiles.cpp
  src/core/browser/FileTimes.cpp
  src/core/browser/NameFacts.cpp
  src/core/browser/PlaceMemory.cpp
  src/core/analysis/SectionMeter.cpp
  src/core/browser/ProjectFacts.cpp
  src/core/browser/ThreadPriority.cpp
  src/core/integrations/Ask.cpp
  src/core/integrations/ChildPipePosix.cpp
  src/core/integrations/ChildPipeWindows.cpp
  src/core/integrations/CommandInput.cpp
  src/core/integrations/ClientCommands.cpp
  src/core/integrations/CommandMenus.cpp
  src/core/integrations/SettingValues.cpp
  src/core/integrations/Sha256.cpp
  src/core/integrations/ManifestText.cpp
  src/core/integrations/Offers.cpp
  src/core/integrations/ReadMe.cpp
  src/core/integrations/FolderCheck.cpp
  src/core/integrations/Contributes.cpp
  src/core/integrations/IntegrationCopies.cpp
  src/core/integrations/IntegrationFiles.cpp
  src/core/integrations/IntegrationManifest.cpp
  src/core/integrations/ManifestReading.cpp
  src/core/integrations/Program.cpp
  src/core/integrations/ProgramSearch.cpp
  src/core/integrations/Recipe.cpp
  src/core/integrations/Runtimes.cpp
  src/core/integrations/ServiceRegistry.cpp
  src/core/integrations/Session.cpp
  src/core/integrations/Services.cpp
  src/core/integrations/SettingFields.cpp
  src/core/integrations/SettingPaths.cpp
  src/core/integrations/ToolCalls.cpp
  src/core/integrations/ToolOffers.cpp
  src/core/integrations/ToolProvider.cpp
  src/core/integrations/Wire.cpp
  src/core/json/JsonParse.cpp
  src/core/transcribe/ChordNames.cpp
  src/core/transcribe/Transcription.cpp
  src/core/match/BandSpectrum.cpp
  src/core/match/Loudness.cpp
  src/core/match/MatchEq.cpp
  src/core/match/MatchPlan.cpp
  src/core/match/MixFingerprint.cpp
  src/core/match/StereoAudio.cpp
  src/core/json/JsonValue.cpp
  src/core/json/JsonWrite.cpp
  src/core/mcp/CallQueue.cpp
  src/core/mcp/HttpExchange.cpp
  src/core/mcp/McpProtocol.cpp
  src/core/packs/Categories.cpp
  src/core/packs/PackManifest.cpp
  src/core/packs/PackRegistry.cpp
  src/core/packs/PresetDefs.cpp
  src/core/packs/Registry.cpp
  src/core/packs/Roles.cpp
  src/core/params/ParamSchema.cpp
  src/core/params/UnitText.cpp
  src/core/plugins/HostedPlugins.cpp
  src/core/plugins/PluginRollRule.cpp
  src/core/project/DawProject.cpp
  src/core/project/PatchName.cpp
  src/core/project/ProjectFolder.cpp
  src/core/project/ShareRules.cpp
  src/core/project/BuildScript.cpp
  src/core/cues/CueCommands.cpp
  src/core/cues/CueMotion.cpp
  src/core/cues/Glides.cpp
  src/core/lists/ItemList.cpp
  src/core/annotations/AnnotationXml.cpp
  src/core/annotations/Annotations.cpp
  src/core/annotations/PictureDecode.cpp
  src/core/cords/CordCompany.cpp
  src/core/cords/CordLanes.cpp
  src/core/cords/CordPath.cpp
  src/core/cords/CordXml.cpp
  src/io/DocumentChanges.cpp
  src/core/xml/Base64.cpp
  src/core/xml/XmlElement.cpp
  src/core/xml/XmlParse.cpp
  src/core/xml/XmlWrite.cpp
  src/gui/editor/Faceplate.cpp
  src/gui/editor/FaceplateCombo.cpp
  src/gui/editor/FaceplateSpans.cpp
  src/gui/editor/FaceplateControls.cpp
  src/gui/editor/FaceplateInspect.cpp
  src/gui/editor/LayoutCondition.cpp
  src/gui/editor/LayoutLoader.cpp
  src/gui/editor/SizeChoices.cpp
  src/gui/editor/decks/DeckModels.cpp
  src/gui/editor/files/PictureFieldModel.cpp
  src/gui/editor/files/SliceMapModel.cpp
  src/gui/editor/grids/GainShapeModel.cpp
  src/gui/editor/grids/LaunchGridModel.cpp
  src/gui/editor/grids/LoopEditModel.cpp
  src/gui/editor/lists/CueCommandsModel.cpp
  src/gui/editor/lists/ItemListModel.cpp
  src/gui/editor/grids/PatternEditorModel.cpp
  src/gui/editor/grids/StepGridModel.cpp
  src/gui/editor/grids/StepShape.cpp
  src/gui/editor/grids/WaveDrawModel.cpp
  src/gui/editor/inputs/NumberInputs.cpp
  src/gui/editor/inputs/RangeInput.cpp
  src/gui/editor/inputs/StripInputs.cpp
  src/gui/editor/readouts/ScopeReadings.cpp
  src/gui/editor/video/ClipPadsModel.cpp
  src/gui/editor/video/VideoModels.cpp
  src/gui/pianoroll/RollEdits.cpp
  src/gui/plugins/EmbedFit.cpp
  src/gui/pianoroll/RollGestures.cpp
  src/gui/pianoroll/RollTransport.cpp
)
target_include_directories(hum_models PUBLIC
  src
  ${CMAKE_CURRENT_SOURCE_DIR}/../sdk/include)
target_compile_features(hum_models PUBLIC cxx_std_17)
# The integration runtime starts programs and reads them on threads of its own.
find_package(Threads REQUIRED)
target_link_libraries(hum_models PUBLIC Threads::Threads wuffs)
