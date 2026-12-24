# The EngineHost as a library, linked by hum_gui and hum_snapshot (docs/dev/headless-host-and-bricks.md).
if(HUM_GUI)
  add_library(hum_host STATIC ${HUM_HOST_SOURCES})
  target_include_directories(hum_host PUBLIC src ${HUM_GENERATED_DIR})
  add_dependencies(hum_host hum_build_id)
  target_link_libraries(hum_host PUBLIC
    hum_ui
    hum_clap_juce
    hum_core
    hum_assets
  )
  target_compile_definitions(hum_host PRIVATE JUCE_WEB_BROWSER=0)
  # Integration secrets live in the system's own store: the Keychain on
  # macOS, Credential Manager on Windows (SecretStoreMac/Win.cpp).
  if(APPLE)
    target_link_libraries(hum_host PRIVATE "-framework Security")
  elseif(WIN32)
    target_link_libraries(hum_host PRIVATE advapi32)
  endif()
  hum_warnings(hum_host)

  # hum_tests drives a real host through tests/host/TestHost.h.
  if(TARGET hum_tests)
    target_sources(hum_tests PRIVATE
      tests/host/HostRenderTests.cpp
      tests/host/CaptureTests.cpp
      tests/host/GuardedDeviceTypeTests.cpp
      tests/host/RollRecordTests.cpp
      tests/host/LaneEditTests.cpp
      tests/host/LatchTests.cpp
      tests/host/TakeTests.cpp
      tests/host/HistoryTests.cpp
      tests/host/MidiTakeTests.cpp
      tests/host/TrackInputTests.cpp
      tests/host/TrackMuteTests.cpp
      tests/host/AutomationSwitchTests.cpp
      tests/host/PanicTests.cpp
      tests/host/UndoTests.cpp
      tests/host/PodTests.cpp
      tests/host/AnnotationHostTests.cpp
      tests/host/CordShapeHostTests.cpp
      tests/host/InsertTests.cpp
      tests/host/BinauralCordTests.cpp
      tests/host/SaveTests.cpp
      tests/host/DeckPortTests.cpp
      tests/host/DeckTriggerTests.cpp
      tests/host/DeckPeakTests.cpp
      tests/host/DeckCalibrateTests.cpp
      tests/host/DeviceStartTests.cpp
      tests/host/AudioGlitchTests.cpp
      tests/host/MarkerTests.cpp
      tests/host/VideoPadAudioTests.cpp
      tests/host/HostTeardownTests.cpp
      tests/host/SocketTests.cpp
      tests/host/NewPatchMapTests.cpp
      tests/host/ClockTests.cpp
      tests/host/LevelMeterTests.cpp
      tests/host/DevicePathTests.cpp
      tests/host/WideDeviceTests.cpp
      tests/host/ParamEditTests.cpp
      tests/plugins/ClapLiveTests.cpp
      tests/plugins/PluginRollTests.cpp
      tests/plugins/Auv3LiveTests.cpp
      tests/host/MapTests.cpp
      tests/host/EvolveActionTests.cpp
      tests/host/RangeEndTests.cpp
      tests/host/MidiInputTests.cpp
      tests/host/MidiChannelTests.cpp
      tests/host/SequenceRollTests.cpp
      tests/host/SampleEditTests.cpp
      tests/host/WarpedClipTests.cpp
      tests/host/PresetLayerTests.cpp
      tests/host/DeclaredRollTests.cpp
      tests/host/AssistantLevelTests.cpp
      tests/host/AiCallerTests.cpp
      tests/host/SampleLabLandingTests.cpp
      tests/host/SampleLabPanelTests.cpp
      tests/host/BankTests.cpp
      tests/host/StepChanceHostTests.cpp
      tests/host/ParamBankHostTests.cpp
      tests/host/BlockLaneHostTests.cpp
      tests/host/DnaChanceHostTests.cpp
      tests/host/SequenceRowsTests.cpp
      tests/host/GrooveTests.cpp
      tests/host/WaveMorphTests.cpp
      tests/host/HostMidiPlayerTests.cpp
      tests/host/FileSwapTests.cpp
      tests/host/ReloadSkipTests.cpp
      tests/host/PrintTests.cpp
      tests/host/ConsolidateTests.cpp
      tests/host/TrackLaneTests.cpp
      tests/host/MissingMediaTests.cpp
      tests/host/MissingOrganismTests.cpp
      tests/host/HelixSaveTests.cpp
      tests/host/ProjectSaveTests.cpp
      tests/host/ClipRenderTests.cpp
      tests/host/ProjectExportTests.cpp
      tests/host/ProjectShareTests.cpp
      tests/host/RollScopeHostTests.cpp
      tests/host/MetapadScopeHostTests.cpp
      tests/host/MetapadMaskPanelTests.cpp
      tests/host/PatchLayerTests.cpp)
    target_link_libraries(hum_tests PRIVATE hum_host)
    # runDispatchLoopUntil() pumps the loop for tests that wait on async work.
    target_compile_definitions(hum_tests PRIVATE JUCE_WEB_BROWSER=0)
  endif()
  # `hum integration run` drives an integration against a real EngineHost.
  target_link_libraries(hum PRIVATE hum_host)
  target_compile_definitions(hum PRIVATE HUM_INTEGRATION_RUN=1)
endif()
