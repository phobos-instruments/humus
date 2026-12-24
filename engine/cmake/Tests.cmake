# The source distribution arrives without tests/ and builds none.
set(HUM_TESTS OFF)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_tests.cpp)
  set(HUM_TESTS ON)
endif()

if(HUM_TESTS)
add_executable(hum_tests tests/run_tests.cpp)

# The brick models, the view contracts, the faceplate controller and the pack
# data loaders must build AND link with no JUCE on the include path: they are
# what a second drawing backend, the organism editor or a web player reuse
# (docs/dev/headless-host-and-bricks.md, Parts B and D). hum_face_probe loads
# a pack folder and runs every blueprint in it; make engine-check runs it over
# every pack. It installs no pack roots and no hosted plug-ins, so the
# registry loads only the folder it is given.
add_executable(hum_face_probe
  tests/purity/FaceProbe.cpp
  tests/purity/BrickModelsWithoutJuce.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../sdk/src/Organism.cpp)
target_link_libraries(hum_face_probe PRIVATE hum_models)
target_include_directories(hum_face_probe PRIVATE
  src tests ${CMAKE_CURRENT_SOURCE_DIR}/../sdk/include ${CMAKE_CURRENT_SOURCE_DIR}/../packs/av)
target_compile_features(hum_face_probe PRIVATE cxx_std_17)
add_dependencies(hum_tests hum_face_probe)

# A stand-in integration program the runtime tests start, talk to, crash and
# kill as a real child process, with no Python or shell needed.
add_executable(hum_fake_integration tests/integrations/FakeIntegration.cpp)
target_link_libraries(hum_fake_integration PRIVATE hum_models)
target_include_directories(hum_fake_integration PRIVATE src)
target_compile_features(hum_fake_integration PRIVATE cxx_std_17)
add_dependencies(hum_tests hum_fake_integration)
target_compile_definitions(hum_tests PRIVATE
  HUM_FAKE_INTEGRATION="$<TARGET_FILE:hum_fake_integration>")

file(GLOB HUM_PACK_TESTS CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/../packs/*/tests/*.cpp)
target_sources(hum_tests PRIVATE ${HUM_PACK_TESTS})
target_sources(hum_tests PRIVATE
  tests/organisms/FireflyTests.cpp
  tests/organisms/OrganismTests.cpp
  tests/organisms/OrganismControlTests.cpp
  tests/organisms/OrganismLiveTests.cpp
  tests/organisms/FilePlayerOutputsTests.cpp
  tests/organisms/OrganismDynamicsTests.cpp
  tests/organisms/OrganismRoutingTests.cpp
  tests/organisms/OrganismSourceTests.cpp
  tests/organisms/OrganismFxTests.cpp
  tests/graph/PreparedTests.cpp
  tests/params/ParamRefTests.cpp
  tests/io/VideoSoundTests.cpp
  tests/io/RobustInputTests.cpp
  tests/io/XmlParityTests.cpp
  tests/io/AnnotationIoTests.cpp
  tests/annotations/AnnotationsTests.cpp
  tests/cords/CordShapeTests.cpp
  tests/cues/CuesTests.cpp
  tests/host/CueMappingTests.cpp
  tests/host/KeyMappingTests.cpp
  tests/host/CueRunnerTests.cpp
  tests/host/ReplaceKeepsRowTests.cpp
  tests/annotations/PictureDecodeTests.cpp
  tests/packs/PackSafetyTests.cpp
  tests/packs/ManifestGridTests.cpp
  tests/packs/AbiFreezeTests.cpp
  tests/dsp/SmoothedGainTests.cpp
  tests/dsp/SpliceShifterTests.cpp
  tests/timeline/SampleRepairTests.cpp
  tests/dsp/WaveTableFileTests.cpp
  tests/dsp/LofiCrushTests.cpp
  tests/dsp/QuadratureTests.cpp
  tests/dsp/SdkBasicsTests.cpp
  tests/io/RecentFilesTests.cpp
  tests/io/PatchHistoryTests.cpp
  tests/packs/CategoryTests.cpp
  tests/packs/LayoutProviderTests.cpp
  tests/graph/GraphTests.cpp
  tests/graph/SongTracksTests.cpp
  tests/graph/SoundPathTests.cpp
  tests/graph/BlockGapPlaybackTests.cpp
  tests/graph/GraphRouteTests.cpp
  tests/graph/BypassTests.cpp
  tests/io/LoaderTests.cpp
  tests/io/PatcherViewTests.cpp
  tests/io/LoaderClipTests.cpp
  tests/io/BlockGapFileTests.cpp
  tests/io/LoaderLegacyTests.cpp
  tests/io/LoaderLaneTests.cpp
  tests/io/Sf2Tests.cpp
  tests/io/NsmpTests.cpp
  tests/gui/GuiEnginePathTests.cpp
  tests/app/UserPathsTests.cpp
  tests/app/AutosaveInPlaceTests.cpp
  tests/app/DockLayoutTests.cpp
  tests/app/ViewLevelsTests.cpp
  tests/app/BundlePathsTests.cpp
  tests/timeline/AudioTrackTests.cpp
  tests/timeline/AudioDropTests.cpp
  tests/organisms/ConsoleTests.cpp
  tests/dsp/OversamplingTests.cpp
  tests/organisms/CrossoverTests.cpp
  tests/organisms/DynamicsTests.cpp
  tests/organisms/BinauralTests.cpp
  tests/organisms/SetlistPartsTests.cpp
  tests/organisms/SetlistTests.cpp
  tests/organisms/SetlistClipTempoTests.cpp
  tests/organisms/SetlistSizeTests.cpp
  tests/host/SetlistHostTests.cpp
  tests/gui/LaunchGridDragTests.cpp
  tests/gui/LaunchGridModelTests.cpp
  tests/gui/LoopEditModelTests.cpp
  tests/gui/ItemListModelTests.cpp
  tests/gui/CueCommandsTests.cpp
  tests/gui/PacksViewTests.cpp
  tests/gui/MidiSettingsViewTests.cpp
  tests/gui/MidiLearnNowTests.cpp
  tests/gui/SettingsPagesTests.cpp
  tests/gui/TrackMeterTests.cpp
  tests/gui/CopyOnDrawCacheTests.cpp
  tests/gui/VideoBackdropTests.cpp
  tests/organisms/HelixTests.cpp
  tests/organisms/HelixTakesTests.cpp
  tests/organisms/HelixFollowTests.cpp
  tests/organisms/HelixSessionTests.cpp
  tests/organisms/HelixTempoTests.cpp
  tests/organisms/HelixMasterTests.cpp
  tests/organisms/HelixButtonsTests.cpp
  tests/organisms/HelixInletTests.cpp
  tests/organisms/PortNamesTests.cpp
  tests/timeline/AutomationTests.cpp
  tests/timeline/AutoPointOpsTests.cpp
  tests/timeline/RowOrderTests.cpp
  tests/timeline/TouchReleaseTests.cpp
  tests/timeline/ClipOpsTests.cpp
  tests/timeline/AudioClipTests.cpp
  tests/timeline/RecordSessionTests.cpp
  tests/gui/TracksLayoutTests.cpp
  tests/gui/WaveformCacheTests.cpp
  tests/gui/SelectableTextTests.cpp
  tests/organisms/DeckTests.cpp
  tests/organisms/DeckAnalysisTests.cpp
  tests/organisms/DeckMemoryTests.cpp
  tests/organisms/DeckSpeedTests.cpp
  tests/organisms/DeckKeylockTests.cpp
  tests/organisms/SamplerTests.cpp
  tests/organisms/SamplerBankTests.cpp
  tests/organisms/GraftTests.cpp
  tests/organisms/GraftOrganismTests.cpp
  tests/organisms/LeafcutterTests.cpp
  tests/organisms/LeafcutterFileTests.cpp
  tests/organisms/SoundSpaceTests.cpp
  tests/organisms/ComberTests.cpp
  tests/organisms/ScopeTests.cpp
  tests/organisms/AtomTests.cpp
  tests/organisms/AtomBankTests.cpp
  tests/organisms/DnaBankTests.cpp
  tests/organisms/SoundSpaceLiveTests.cpp
  tests/dsp/DspCoreTests.cpp
  tests/net/ControlShapeTests.cpp
  tests/dsp/FormulaTests.cpp
  tests/io/NumberFormatTests.cpp
  tests/organisms/PrimitivesTests.cpp
  tests/organisms/LfoFunctionTests.cpp
  tests/organisms/MathTests.cpp
  tests/organisms/MorseTests.cpp
  tests/browser/AuditionPaneTests.cpp
  tests/browser/AuditionPictureTests.cpp
  tests/browser/AuditionTests.cpp
  tests/browser/BrowserFolderTests.cpp
  tests/browser/BrowserModelTests.cpp
  tests/browser/BrowserPanelsTests.cpp
  tests/browser/BrowserQueryTests.cpp
  tests/browser/FileBrowserViewTests.cpp
  tests/browser/FileIndexTests.cpp
  tests/browser/FolderScanTests.cpp
  tests/browser/LibraryActionsTests.cpp
  tests/browser/LoadersTests.cpp
  tests/browser/PickRouteTests.cpp
  tests/browser/ProjectCardsTests.cpp
  tests/organisms/BeatSyncTests.cpp
  tests/dsp/DiodeLadderTests.cpp
  tests/organisms/DropsTests.cpp
  tests/timeline/TapTempoTests.cpp
  tests/organisms/RhythmTests.cpp
  tests/organisms/RhythmFxTests.cpp
  tests/organisms/RepeaterTests.cpp
  tests/gui/RollLampTests.cpp
  tests/organisms/MicrodotTests.cpp
  tests/organisms/StepLengthPlayTests.cpp
  tests/organisms/SynthTests.cpp
  tests/organisms/SequencerTests.cpp
  tests/organisms/StepChanceTests.cpp
  tests/organisms/SideChainTests.cpp
  tests/organisms/SpectralTests.cpp
  tests/organisms/ChordDetectTests.cpp
  tests/organisms/PitchTests.cpp
  tests/tuning/TuningTests.cpp
  tests/tuning/ScaleTests.cpp
  tests/tuning/ScaleLibraryTests.cpp
  tests/timeline/SwingTests.cpp
  tests/timeline/GrooveLaneTests.cpp
  tests/gui/HexColourTests.cpp
  tests/gui/StrandLampTests.cpp
  tests/gui/WindowFloatTests.cpp
  tests/gui/MomentaryPressTests.cpp
  tests/gui/ThemeSchemaTests.cpp
  tests/tuning/MtsTuningTests.cpp
  tests/midi/BendRetunerTests.cpp
  tests/midi/SteadyControllerTests.cpp
  tests/plugins/PianoteqLiveTests.cpp
  tests/organisms/RhizomeTests.cpp
  tests/tuning/TuningNodeTests.cpp
  tests/tuning/TuningTwinTests.cpp
  tests/tuning/TuningScaleTests.cpp
  tests/organisms/StereoToolTests.cpp
  tests/midi/NoteScheduleTests.cpp
  tests/midi/PianoKeyTests.cpp
  tests/app/BuildScriptTests.cpp
  tests/app/BuildDemoTests.cpp
  tests/organisms/PhonoTests.cpp
  tests/organisms/WaveTests.cpp
  tests/organisms/WaveVoiceTests.cpp
  tests/organisms/PrismTests.cpp
  tests/midi/ChordTests.cpp
  tests/organisms/DnaTests.cpp
  tests/gui/RollPlotTests.cpp
  tests/gui/SegmentClockTests.cpp
  tests/assistant/GenieTests.cpp
  tests/params/RandomizeTests.cpp
  tests/params/RollScopeTests.cpp
  tests/params/MetapadScopeTests.cpp
  tests/params/ValueTextTests.cpp
  tests/json/JsonParityTests.cpp
  tests/integrations/AiServiceTests.cpp
  tests/integrations/GetDeskTests.cpp
  tests/integrations/GetMenuTests.cpp
  tests/integrations/HearTests.cpp
  tests/integrations/IntegrationsViewTests.cpp
  tests/integrations/IntegrationOffersTests.cpp
  tests/integrations/IntegrationPermissionTests.cpp
  tests/integrations/IntegrationReadMeTests.cpp
  tests/integrations/MakeSoundTests.cpp
  tests/integrations/ToolProviderTests.cpp
  tests/integrations/IntegrationInstallTests.cpp
  tests/integrations/IntegrationFilesTests.cpp
  tests/integrations/IntegrationTrustTests.cpp
  tests/integrations/IntegrationEditsTests.cpp
  tests/integrations/IntegrationCommandsTests.cpp
  tests/integrations/IntegrationManifestTests.cpp
  tests/integrations/ManifestV2Tests.cpp
  tests/integrations/SessionTests.cpp
  tests/integrations/RuntimeTests.cpp
  tests/integrations/RuntimeHostTests.cpp
  tests/integrations/CommandMenuTests.cpp
  tests/integrations/CommandDeskTests.cpp
  tests/integrations/CommandInputTests.cpp
  tests/integrations/SettingFieldTests.cpp
  tests/integrations/SettingValuesTests.cpp
  tests/integrations/SettingsFormTests.cpp
  tests/integrations/ModelShelfTests.cpp
  tests/integrations/SettingsSectionsTests.cpp
  tests/integrations/ChatProviderTests.cpp
  tests/integrations/ModelChoiceTests.cpp
  tests/integrations/ModelThinkingTests.cpp
  tests/integrations/IntegrationsLoadedTests.cpp
  tests/integrations/ModelServerTests.cpp
  tests/integrations/AnsweredByTests.cpp
  tests/integrations/ManifestTextTests.cpp
  tests/integrations/FolderCheckTests.cpp
  tests/integrations/IntegrationScaleTests.cpp
  tests/integrations/IntegrationRecipeTests.cpp
  tests/integrations/ServiceRegistryTests.cpp
  tests/gui/LayoutSpecTests.cpp
  tests/gui/SizeChoicesTests.cpp
  tests/gui/FileBoxTests.cpp
  tests/gui/GrainTrailTests.cpp
  tests/gui/HelpLinkTests.cpp
  tests/gui/NoteFieldTests.cpp
  tests/gui/SwingBrickTests.cpp
  tests/gui/LayoutConditionTests.cpp
  tests/gui/KnobModelTests.cpp
  tests/gui/ToggleModelTests.cpp
  tests/gui/ContrastTests.cpp
  tests/gui/TextFieldLookTests.cpp
  tests/gui/ThemeRollTests.cpp
  tests/gui/OklchTests.cpp
  tests/gui/ChoiceModelTests.cpp
  tests/gui/ControlArtTests.cpp
  tests/gui/StepperModelTests.cpp
  tests/gui/MomentaryModelTests.cpp
  tests/gui/LayoutModelTests.cpp
  tests/gui/GeometryTests.cpp
  tests/packs/RolesTests.cpp
  tests/gui/BrickBindingTests.cpp
  tests/gui/BrickModelTests.cpp
  tests/gui/ControlModelTests.cpp
  tests/gui/ToolbarLadderTests.cpp
  tests/graph/PodModelTests.cpp
  tests/graph/PodMidiTests.cpp
  tests/packs/PackUpdatesTests.cpp
  tests/params/ParamHistoryTests.cpp
  tests/io/PresetLibraryTests.cpp
  tests/host/PresetPatternTests.cpp
  tests/gui/FaceplateTests.cpp
  tests/gui/SpanFollowTests.cpp
  tests/gui/ToggleGroupTests.cpp
  tests/gui/FaceplateSweepTests.cpp
  tests/gui/ReadoutReadingTests.cpp
  tests/gui/ScopeReadingTests.cpp
  tests/gui/InputModelTests.cpp
  tests/gui/BrickInputTests.cpp
  tests/gui/RingMuteTests.cpp
  tests/gui/FaderSwitchTests.cpp
  tests/gui/DragPictureTests.cpp
  tests/gui/EmbedFitTests.cpp
  tests/gui/OrganismTreeTests.cpp
  tests/match/MatchMeasureTests.cpp
  tests/match/MatchPlanTests.cpp
  tests/gui/SizedImageCacheTests.cpp
  tests/gui/MidiKeyLightsTests.cpp
  tests/gui/NoticeCardCopyTests.cpp
  tests/gui/FileSlotModelTests.cpp
  tests/gui/BankFavouritesTests.cpp
  tests/gui/MapModelTests.cpp
  tests/gui/GridModelTests.cpp
  tests/gui/StepShapeTests.cpp
  tests/gui/RollModelTests.cpp
  tests/gui/NoteLearnTests.cpp
  tests/gui/ScrollModelTests.cpp
  tests/gui/DeckVideoModelTests.cpp
  src/gui/settings/OscSerial.cpp
  tests/video/CameraInTests.cpp
  tests/video/SteadyHandsTests.cpp
  tests/video/CubeLutTests.cpp
  tests/video/PictureFitTests.cpp
  tests/video/OutputResolutionTests.cpp
  tests/video/GlslCoreTests.cpp
  tests/video/GlslSourceTests.cpp
  tests/video/SceneScriptTests.cpp
  tests/video/LumenScriptTests.cpp
  tests/video/SsfPackageTests.cpp
  tests/video/SceneControlsTests.cpp
  tests/video/SceneLayoutTests.cpp
  tests/video/SceneRollTests.cpp
  tests/video/SceneClockTests.cpp
  tests/video/ProgramShelfTests.cpp
  tests/video/SlipFramesTests.cpp
  tests/assistant/AssistantTests.cpp
  tests/assistant/ForgivingToolTests.cpp
  tests/assistant/HarnessTests.cpp
  tests/assistant/RouterTests.cpp
  tests/assistant/SkillTests.cpp
  tests/assistant/IntegrationToolTests.cpp
  tests/assistant/AutomixPlanTests.cpp
  tests/assistant/RecordingProxyTests.cpp
  tests/assistant/EvalQueueTests.cpp
  tests/eval/EvalQueue.cpp
  tests/eval/EvalTrace.cpp
  tests/assistant/SongUnitsTests.cpp
  tests/api/ClientCommandTests.cpp
  tests/integrations/IntegrationSdkTests.cpp
  tests/api/MeasureToolTests.cpp
  tests/api/NoteInputTests.cpp
  tests/api/DescribeToolTests.cpp
  tests/api/PodToolTests.cpp
  tests/api/AnnotateToolTests.cpp
  tests/api/SaveToolTests.cpp
  tests/api/FileToolTests.cpp
  tests/api/BatchToolTests.cpp
  tests/api/SizeToolTests.cpp
  tests/api/CompareToolTests.cpp
  tests/api/PresetToolTests.cpp
  tests/api/TempoLaneToolTests.cpp
  tests/api/VideoCordToolTests.cpp
  tests/api/LookToolTests.cpp
  tests/api/TranscribeToolTests.cpp
  tests/api/ToolAnswerTests.cpp
  tests/api/SetParamToolTests.cpp
  tests/api/AutomationSwitchToolTests.cpp
  tests/api/UndoToolTests.cpp
  tests/api/ApiDeskTests.cpp
  tests/api/ControlRouteToolTests.cpp
  tests/transcribe/TranscribeTests.cpp
  tests/api/SceneToolTests.cpp
  tests/api/StepsToolTests.cpp
  tests/api/LaneCordToolTests.cpp
  tests/api/SongRollTests.cpp
  tests/api/ToolRunnerTests.cpp
  tests/api/PlayedToolTests.cpp
  tests/api/ActionTests.cpp
  tests/api/ApiAnswerTests.cpp
  tests/api/HumusApiTests.cpp
  tests/assistant/AssistantTurnTests.cpp
  tests/assistant/HarnessTurnTests.cpp
  tests/assistant/RoutingTurnTests.cpp
  tests/assistant/SkillTurnTests.cpp
  tests/assistant/IntegrationTurnTests.cpp
  tests/assistant/ClassHintsTests.cpp
  tests/assistant/ControlShortlistTests.cpp
  tests/api/PluginToolTests.cpp
  tests/mcp/CallQueueTests.cpp
  tests/mcp/HttpExchangeTests.cpp
  tests/mcp/McpProtocolTests.cpp
  tests/mcp/McpServerTests.cpp
  tests/mcp/McpIntegrationTests.cpp
  tests/dsp/SpectrumBandsTests.cpp
  tests/dsp/LoudSpotsTests.cpp
  tests/dsp/BeatEstimateTests.cpp
  tests/assistant/RecipeSynthTests.cpp
  tests/assistant/OllamaWireTests.cpp
  tests/packs/PackSdkTests.cpp
  tests/packs/PackRootsTests.cpp
  tests/plugins/ClapCoreTests.cpp
  tests/plugins/ClapNotesTests.cpp
  tests/plugins/ClapHostingTests.cpp
  tests/plugins/PluginHostTests.cpp
  tests/plugins/ScanStampTests.cpp
  tests/plugins/ObjcClassNameTests.cpp
  tests/plugins/PluginInstanceTests.cpp
  tests/plugins/PluginPatchTests.cpp
  tests/plugins/PluginLifetimeTests.cpp
  tests/plugins/AsyncPluginTests.cpp
  tests/plugins/PluginTouchTests.cpp
  tests/plugins/PluginDogfoodTests.cpp
  tests/plugins/PluginListStoreTests.cpp
  tests/gui/LooperFlowTests.cpp
  tests/params/MetapadTests.cpp
  tests/midi/MidiBusTests.cpp
  tests/params/ParamGroupingTests.cpp
  tests/app/PickerModelTests.cpp
  tests/app/OrganismFavouritesTests.cpp
  tests/app/PageLanguageTests.cpp
  tests/app/CatalogueTests.cpp
  tests/app/JuceStringsTests.cpp
  tests/app/WizardFlowTests.cpp
  tests/app/GuideFlowTests.cpp
  tests/app/ReleaseNotesTests.cpp
  tests/app/UsageTallyTests.cpp
  tests/app/AssetRefTests.cpp
  tests/app/StartDirTests.cpp
  tests/app/DeviceNoticeTests.cpp
  tests/video/SkeletonTests.cpp
  tests/organisms/GritTests.cpp
  tests/organisms/LoudnessProbeTests.cpp
  tests/video/HandsTests.cpp
  tests/gui/SigilTests.cpp
  tests/organisms/SiltTests.cpp
  tests/midi/MelodyTraceTests.cpp
  tests/midi/MidiClipImportTests.cpp
  tests/organisms/SliderTests.cpp
  tests/organisms/ButtonTests.cpp
  tests/midi/MidiChordTests.cpp
  tests/midi/ControlModeTests.cpp
  tests/host/ControlModeHostTests.cpp
  tests/host/LearnHoldTests.cpp
  tests/host/MappingTransferTests.cpp
  tests/host/BankStepTests.cpp
  tests/host/StepCountMapTests.cpp
  tests/host/MathVarsTests.cpp
  tests/host/HostEnvironmentTests.cpp
  tests/host/HandOverCordTests.cpp
  tests/packs/CautionTests.cpp
  tests/video/VideoTrackTests.cpp
  tests/video/VideoTrackSoundTests.cpp
  tests/video/VideoTakeClockTests.cpp
  tests/io/MediaProbeTests.cpp
  tests/organisms/Coupling303Tests.cpp
  tests/organisms/AcidTests.cpp
  tests/organisms/PitchBendTests.cpp
  tests/organisms/RiffTests.cpp
  tests/io/RiffImportTests.cpp
  tests/organisms/SequenceTests.cpp
  tests/organisms/SirenTests.cpp
  tests/video/DxtDecodeTests.cpp
  tests/video/PadBarTests.cpp
  tests/organisms/CrossfaderCutTests.cpp
  tests/video/VideoPadTests.cpp
  tests/organisms/FollowerSensorTests.cpp
  tests/graph/GraphHandoverTests.cpp
  tests/graph/CordFadeTests.cpp
  tests/gui/UiTickerTests.cpp
  tests/organisms/GateTests.cpp
  tests/organisms/ClusterTests.cpp
  tests/organisms/MidiFilterTests.cpp
  tests/organisms/HarmonizerTests.cpp
  tests/organisms/PaulstretchTests.cpp
  tests/organisms/PinkTromboneTests.cpp
  tests/midi/MidiTrackTests.cpp
  tests/midi/MidiGraphTests.cpp
  tests/midi/MidiLaneTests.cpp
  tests/midi/MidiRollTests.cpp
  tests/midi/MidiRollMeterTests.cpp
  tests/midi/MidiCodecTests.cpp
  tests/midi/NoteColourTests.cpp
  tests/midi/MidiMonitorTests.cpp
  tests/midi/MidiSyncTests.cpp
  tests/net/LinkChaseTests.cpp
  tests/timeline/MeterTests.cpp
  tests/timeline/BlockLaneTests.cpp
  tests/io/MediaRefsTests.cpp
  tests/io/SignalFileTests.cpp
  tests/video/HalogenVideoTests.cpp
  tests/io/ExamplesTests.cpp
  tests/net/LinkVendorTests.cpp
  tests/graph/RtWordTests.cpp
  tests/graph/GraphLayoutTests.cpp
  tests/graph/AutoWireTests.cpp
  tests/net/OscTests.cpp
  tests/graph/ModControlTests.cpp
  tests/video/VisualUniformsTests.cpp
  tests/video/VisualPlanTests.cpp
  tests/video/VideoMixChannelsTests.cpp
  tests/video/IsfParseTests.cpp
  tests/video/SsfShimTests.cpp
  tests/timeline/MixRecorderTests.cpp
  tests/graph/PluginIdentityTests.cpp
  tests/gui/BrandEmblemTests.cpp
  tests/gui/NoteTextTests.cpp
  tests/net/SerialTests.cpp
  tests/net/SerialPortTests.cpp
  tests/net/BoardTests.cpp
  tests/net/OscSerialTests.cpp
  tests/net/OscUdpTests.cpp
  tests/organisms/PhTests.cpp
  tests/organisms/PhBankTests.cpp
  tests/organisms/PhChipTests.cpp
  tests/organisms/LfoScopeTests.cpp
  tests/graph/LatencyTests.cpp
  tests/io/PerfBoxTests.cpp
  tests/io/AutosaveTests.cpp
  tests/app/UiWatchdogTests.cpp
  tests/plugins/BridgeRingTests.cpp
  tests/plugins/BridgeTests.cpp
  tests/net/LicenseCheckTests.cpp
  tests/plugins/HelperLaunchTests.cpp
  tests/video/VideoHwAccelTests.cpp
  tests/net/HubProtocolTests.cpp
  tests/net/TelemetrySpoolTests.cpp
  tests/gui/HelpTests.cpp
  tests/gui/HelpPageTests.cpp
  tests/gui/PickerWarmupTests.cpp
  tests/gui/FamilyDocTests.cpp
  tests/organisms/ConsoleTests.cpp
  tests/dsp/OversamplingTests.cpp
  tests/organisms/MixerTests.cpp
  tests/io/DocumentSetTests.cpp)
target_include_directories(hum_tests PRIVATE tests)
# First, so every JUCE module is taken from the modal archive (cmake/JuceShared.cmake).
target_link_libraries(hum_tests PRIVATE hum_juce_modal)
# With the GUI, hum_host (cmake/Host.cmake) brings hum_core and hum_assets; naming
# them here as well puts each on the link line twice and the linker warns.
if(NOT HUM_GUI)
  target_link_libraries(hum_tests PRIVATE hum_core hum_clap_juce hum_assets)
endif()
foreach(addon ${HUM_ADDON_PACKS})
  target_link_libraries(hum_tests PRIVATE hum_pack_${addon})
  target_compile_definitions(hum_tests PRIVATE
    HUM_STATIC_ADDON_PACKS=1
    HUM_ADDON_ID="${addon}"
    HUM_ADDON_REGISTER=hum_register_pack_${addon})
endforeach()
target_compile_definitions(hum_tests PRIVATE
  HUM_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/..")
if(HUM_DYN_PACKS)
  target_compile_definitions(hum_tests PRIVATE
    HUM_PACKS_DYN_DIR="${CMAKE_BINARY_DIR}/packs_dyn"
    HUM_HUMPACKS_DIR="${CMAKE_BINARY_DIR}/humpacks")
  add_dependencies(hum_tests
    hum_pack_core_dyn hum_pack_humus_dyn hum_pack_av_dyn humpack_sample)
  foreach(addon ${HUM_ADDON_PACKS})
    add_dependencies(hum_tests hum_pack_${addon}_dyn)
  endforeach()
endif()
endif()   # tests present

option(HUM_HOSTING_TESTS "Build the plugin-hosting test fixture + tests" ON)
if(HUM_HOSTING_TESTS AND HUM_TESTS)
  juce_add_plugin(hum_testgain
    PRODUCT_NAME "TestGain"
    COMPANY_NAME "Humus"
    PLUGIN_MANUFACTURER_CODE Humt
    PLUGIN_CODE Tgn1
    FORMATS VST3
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_AUTO_MANIFEST ${HUM_VST3_MANIFEST})
  target_sources(hum_testgain PRIVATE tests/fixtures/testgain/TestGain.cpp)
  target_link_libraries(hum_testgain PRIVATE juce::juce_audio_utils)
  target_compile_definitions(hum_testgain PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_compile_definitions(hum_tests PRIVATE
    HUM_TESTGAIN_VST3_DIR="$<TARGET_FILE_DIR:hum_testgain_VST3>/../../..")
  add_dependencies(hum_tests hum_testgain_VST3)

  # A small CLAP plug-in (a gain effect and a one-note synth in one file) the
  # CLAP hosting tests load: no outside plug-in is needed on any platform.
  add_library(hum_testclap MODULE
    tests/fixtures/testclap/TestClapEntry.cpp
    tests/fixtures/testclap/TestClapEffect.cpp
    tests/fixtures/testclap/TestClapEffectExt.cpp
    tests/fixtures/testclap/TestClapSynth.cpp)
  target_link_libraries(hum_testclap PRIVATE hum_clap_headers)
  target_compile_features(hum_testclap PRIVATE cxx_std_17)
  set_target_properties(hum_testclap PROPERTIES
    OUTPUT_NAME TestClap PREFIX "" CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
  if(APPLE)
    set_target_properties(hum_testclap PROPERTIES BUNDLE TRUE BUNDLE_EXTENSION clap)
    set(HUM_TESTCLAP_PATH "$<TARGET_BUNDLE_DIR:hum_testclap>")
  else()
    set_target_properties(hum_testclap PROPERTIES SUFFIX ".clap")
    set(HUM_TESTCLAP_PATH "$<TARGET_FILE:hum_testclap>")
  endif()
  target_compile_definitions(hum_tests PRIVATE HUM_TESTCLAP_PATH="${HUM_TESTCLAP_PATH}")
  add_dependencies(hum_tests hum_testclap)
endif()
