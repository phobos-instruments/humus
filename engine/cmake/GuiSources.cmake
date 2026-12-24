# Shared between hum_gui and hum_snapshot (which mirrors the GUI headlessly).
set(HUM_GUI_SOURCES
    src/gui/app/MainComponent.cpp
    src/gui/app/MainComponentDock.cpp
    src/gui/app/PatcherBody.cpp
    src/gui/app/MainComponentLanguage.cpp
    src/gui/app/MainComponentPanes.cpp
    src/gui/app/MainComponentMenu.cpp
    src/gui/app/MainComponentSampleLab.cpp
    src/gui/app/MainComponentMappings.cpp
  src/gui/app/MainComponentFind.cpp
  src/gui/app/MainComponentShelf.cpp
    src/gui/app/MainComponentViews.cpp
    src/gui/app/MainComponentFiles.cpp
    src/gui/app/MainComponentShare.cpp
    src/gui/app/BounceWindow.cpp
    src/gui/app/BounceWindowLayout.cpp
    src/gui/app/FilePickWindow.cpp
    src/gui/app/BuildDemo.cpp
    src/gui/app/BuildDemoSteps.cpp
    src/gui/app/BuildDemoPick.cpp
    src/gui/app/MainComponentDemo.cpp
    src/gui/app/MainComponentAutosave.cpp
    src/gui/app/WhatsNew.cpp
    src/gui/app/MainComponentHistory.cpp
    src/gui/app/MainComponentLifecycle.cpp
    src/gui/app/MainComponentTransport.cpp
    src/gui/app/TransportStrip.cpp
    src/gui/app/MainComponentBrowser.cpp
    src/gui/app/MainComponentWindows.cpp
    src/gui/plugins/EmbeddedPluginView.cpp
    src/gui/app/MainComponentPluginUI.cpp
    src/gui/app/MainComponentLayout.cpp
    src/gui/app/KeyMapper.cpp
    src/gui/patcher/PatcherCanvas.cpp
    src/gui/patcher/PatcherCanvasEdit.cpp
    src/gui/patcher/PatcherCanvasDemo.cpp
    src/gui/patcher/PatcherCanvasFileDrop.cpp
    src/gui/patcher/SizePanel.cpp
    src/gui/patcher/OrganismTreePanel.cpp
    src/gui/video/X11Mirror.cpp
    src/gui/video/X11MirrorInput.cpp
    src/gui/patcher/PatcherCanvasPaint.cpp
    src/gui/patcher/PatcherCanvasArrange.cpp
    src/gui/patcher/PatcherCanvasMouse.cpp
    src/gui/patcher/PatcherCanvasCordGrab.cpp
    src/gui/patcher/PatcherCanvasCordSelect.cpp
    src/gui/patcher/PatcherCanvasCordDrop.cpp
    src/gui/patcher/PatcherCanvasMenus.cpp
    src/gui/patcher/PatcherCanvasNodeMenu.cpp
    src/gui/patcher/PatcherCanvasBackgroundMenu.cpp
    src/gui/patcher/PictureBlurring.cpp
    src/gui/patcher/VideoBackdropFeed.cpp
    src/gui/patcher/PatcherCanvasAddMenu.cpp
    src/gui/patcher/AnnotationPainter.cpp
    src/gui/patcher/PatchViewAnnotations.cpp
    src/gui/patcher/PatcherCanvasAnnotations.cpp
    src/gui/patcher/PatchViewCords.cpp
    src/gui/patcher/PatcherCanvasCordBend.cpp
    src/gui/patcher/PatcherCanvasNoteEditor.cpp
    src/gui/patcher/PatcherCanvasAnnotationMenu.cpp
    src/gui/patcher/AnnotationMenuIcons.cpp
    src/gui/pianoroll/PianoRollEditor.cpp
    src/gui/pianoroll/PianoRollColour.cpp
    src/gui/pianoroll/PianoRollGrid.cpp
    src/gui/pianoroll/PianoRollInput.cpp
    src/gui/pianoroll/PianoRollLane.cpp
    src/gui/pianoroll/PianoRollTools.cpp
    src/gui/pianoroll/PianoRollRecord.cpp
    src/gui/tracks/TracksPane.cpp
    src/gui/tracks/ZoomBar.cpp
    src/gui/tracks/TimelineRuler.cpp
    src/gui/tracks/ClipEditorView.cpp
    src/gui/tracks/ClipEditorEdits.cpp
    src/gui/tracks/ClipEditorPencil.cpp
    src/gui/tracks/ClipEditorPaint.cpp
    src/gui/tracks/ClipEditorTransients.cpp
    src/gui/tracks/TrackRollView.cpp
    src/gui/tracks/TrackRollMenu.cpp
    src/gui/tracks/TrackRollEdit.cpp
    src/gui/tracks/TrackRollPaint.cpp
    src/gui/tracks/TrackRollKeys.cpp
    src/gui/tracks/TracksPaneCrumbs.cpp
    src/gui/tracks/TracksPaneKeys.cpp
    src/gui/tracks/TracksPaneModes.cpp
    src/gui/tracks/TracksPaneScroll.cpp
    src/gui/tracks/SongView.cpp
    src/gui/tracks/SongViewAutoLane.cpp
    src/gui/tracks/SongViewBlockLane.cpp
    src/gui/tracks/SongViewBlockItems.cpp
    src/gui/tracks/SongViewBody.cpp
    src/gui/tracks/SongViewBoxPaint.cpp
    src/gui/tracks/SongViewClip.cpp
    src/gui/tracks/SongViewClipActions.cpp
    src/gui/tracks/SongViewDrag.cpp
    src/gui/tracks/SongViewFileDrop.cpp
    src/gui/tracks/SongViewFramestrip.cpp
    src/gui/tracks/SongViewGeometry.cpp
    src/gui/tracks/SongViewHeader.cpp
    src/gui/tracks/SongViewMidiInput.cpp
    src/gui/tracks/SongViewMeters.cpp
    src/gui/tracks/SongViewInput.cpp
    src/gui/tracks/SongViewItems.cpp
    src/gui/tracks/SongViewKeys.cpp
    src/gui/tracks/SongViewMenu.cpp
    src/gui/tracks/SongViewMove.cpp
    src/gui/tracks/SongViewPaint.cpp
    src/gui/tracks/SongViewRepeat.cpp
    src/gui/tracks/SongViewGhosts.cpp
    src/gui/tracks/SongViewRowPaint.cpp
    src/gui/tracks/SongViewSelect.cpp
    src/gui/tracks/SongViewPointOps.cpp
    src/gui/tracks/SongViewRowOrder.cpp
    src/gui/editor/ParameterPanel.cpp
    src/gui/editor/OrganismEditorFactory.cpp
    src/gui/properties/PropertiesPane.cpp
    src/gui/editor/QuickMapDialog.cpp
    src/gui/properties/PropertiesPaneLayout.cpp
    src/gui/properties/PaneMap.cpp
    src/gui/properties/PropertiesPaneFree.cpp
    src/gui/properties/PropertiesPaneSelect.cpp
    src/gui/properties/ParameterWindow.cpp
    src/gui/app/MainComponentStatus.cpp
    src/gui/editor/juce/JuceBrickViews.cpp
    src/gui/editor/juce/JuceRichPlayers.cpp
    src/gui/editor/juce/JuceRichReadouts.cpp
    src/gui/editor/juce/JuceRichPickers.cpp
    src/gui/app/MainComponentTransportMenus.cpp
    src/gui/patcher/PatcherCanvasPodMenus.cpp
    src/gui/properties/ParameterWindowInput.cpp
    src/gui/properties/ParameterWindowLayout.cpp
    src/gui/patcher/PatcherCanvasDragHints.cpp
    src/gui/help/HelpBrowser.cpp
    src/gui/properties/MetapadView.cpp
    src/gui/properties/PresetRail.cpp
    src/gui/bricks/ClipCell.cpp
    src/gui/bricks/ClipGridBrick.cpp
    src/gui/bricks/CueCommandRow.cpp
    src/gui/bricks/CueCommandsView.cpp
    src/gui/bricks/ItemListBrick.cpp
    src/gui/bricks/ItemListBrickMenu.cpp
    src/gui/bricks/ItemListBrickPaint.cpp
    src/gui/bricks/ItemNextBrick.cpp
    src/gui/bricks/LaunchGridBrick.cpp
    src/gui/bricks/LaunchGridBrickPaint.cpp
    src/gui/bricks/LoopEditView.cpp
    src/gui/bricks/LoopEditViewPaint.cpp
    src/gui/settings/MidiSettingsView.cpp
    src/gui/settings/MidiSettingsLayout.cpp
    src/gui/settings/MidiPortGrid.cpp
    src/gui/settings/MidiMappingList.cpp
    src/gui/bricks/WaveDrawBrick.cpp
    src/gui/properties/ParameterControlView.cpp
    src/gui/properties/ParameterControlRows.cpp
    src/gui/properties/ParameterControlInspect.cpp
    src/gui/properties/MappingInspector.cpp
    src/gui/properties/ParameterControlGroups.cpp
    src/gui/video/VisualGlCanvasPrograms.cpp
    src/gui/video/VisualGlCanvasScenes.cpp
    src/gui/video/VisualGlCanvasDecks.cpp
    src/gui/video/VisualGlCanvasTaps.cpp
    src/gui/video/VisualGlCanvas.cpp
    src/gui/app/DefaultPatchHandler.cpp
    src/gui/settings/SettingsComponent.cpp
    src/gui/integrations/IntegrationFactSheet.cpp
    src/gui/integrations/IntegrationPermissionList.cpp
    src/gui/integrations/IntegrationInfo.cpp
    src/gui/integrations/IntegrationOffers.cpp
    src/gui/integrations/IntegrationReadMe.cpp
    src/gui/integrations/IntegrationRow.cpp
    src/gui/integrations/IntegrationsView.cpp
    src/gui/integrations/ServiceAnswers.cpp
    src/gui/app/SetupWizard.cpp
    src/gui/editor/LayoutEditor.cpp
    src/gui/bricks/PatternEditor.cpp
    src/gui/bricks/PatternEditorInput.cpp
)

# The EngineHost and its GUI-free helpers, built once as hum_host (cmake/Host.cmake).
set(HUM_HOST_SOURCES
    src/gui/host/EngineHostHealth.cpp
    src/gui/plugins/OrganismManagerView.cpp
    src/gui/plugins/PluginGraveyard.cpp
    src/gui/app/BuildDemoClasses.cpp
    src/gui/assistant/AssistantEngine.cpp
  src/gui/assistant/AssistantEngineTools.cpp
  src/gui/assistant/AssistantEngineCannot.cpp
    src/gui/assistant/AiClient.cpp
    src/gui/assistant/MakerPicker.cpp
    src/gui/assistant/SampleLabPanel.cpp
    src/gui/assistant/SkillSources.cpp
    src/gui/assistant/TurnWords.cpp
    src/gui/api/ApiDesk.cpp
    src/gui/api/ToolBindings.cpp
    src/gui/api/ToolsPlugins.cpp
    src/gui/api/ToolRunner.cpp
    src/gui/api/ToolsAutomation.cpp
    src/gui/api/ToolsLook.cpp
    src/gui/api/ToolsTranscribe.cpp
    src/gui/api/ControlRoutesJson.cpp
    src/gui/api/ToolsAutomix.cpp
    src/gui/api/ToolsCommands.cpp
    src/gui/api/ToolsListen.cpp
    src/gui/api/ToolsMix.cpp
    src/gui/api/ToolsNotes.cpp
    src/gui/api/ToolsPatch.cpp
    src/gui/api/ToolsDescribe.cpp
    src/gui/api/FolderAsk.cpp
    src/gui/api/NoteValues.cpp
    src/gui/api/ToolsControlCords.cpp
    src/gui/api/ToolsLaneOutlets.cpp
    src/gui/api/ToolsAnnotations.cpp
    src/gui/api/ToolsSave.cpp
    src/gui/patcher/PictureImport.cpp
    src/gui/api/DescribeOptions.cpp
    src/gui/api/ToolsSizes.cpp
    src/gui/api/ToolsPods.cpp
    src/gui/api/ToolsActions.cpp
    src/gui/api/ToolsServices.cpp
    src/gui/api/ToolsSong.cpp
    src/gui/api/CompareReport.cpp
    src/gui/api/ToolsCompare.cpp
    src/gui/api/ToolsBatch.cpp
    src/gui/api/ToolsFiles.cpp
    src/gui/api/ToolsMeasure.cpp
    src/gui/api/ToolsHeard.cpp
    src/gui/api/ToolsPlayed.cpp
    src/gui/api/ToolsSilent.cpp
    src/gui/api/ToolsStateCard.cpp
    src/gui/api/ToolsTriggerSteps.cpp
    src/gui/editor/SoundSlots.cpp
    src/gui/api/ToolsPresets.cpp
    src/gui/api/ToolsScene.cpp
    src/gui/api/ToolsSteps.cpp
    src/gui/api/ToolsMelodicSteps.cpp
    src/gui/match/ReferenceFile.cpp
    src/gui/video/VisualPlanBuilder.cpp
    src/gui/video/VisualPlanSteps.cpp
    src/gui/video/PackageRun.cpp
    src/gui/video/SceneScript.cpp
    src/gui/video/VisualPlanScaling.cpp
    src/gui/video/VisualPlanMixer.cpp
    src/gui/host/HostAudioIo.cpp
    src/gui/host/GuardedDeviceType.cpp
    src/gui/host/DriverProbe.cpp
    src/gui/host/HostScheduler.cpp
    src/gui/host/HostHistory.cpp
    src/gui/host/GamepadHost.cpp
    src/gui/browser/Audition.cpp
    src/gui/browser/AuditionPicture.cpp
    src/gui/browser/AuditionPane.cpp
    src/gui/browser/BrowserInspector.cpp
    src/gui/browser/FileBrowserActions.cpp
    src/gui/browser/FileBrowserMenus.cpp
    src/gui/browser/FileBrowserPanels.cpp
    src/gui/browser/LibraryActions.cpp
    src/gui/browser/Loaders.cpp
    src/gui/browser/FileBrowserView.cpp
    src/gui/browser/SoundProbe.cpp
    src/gui/integrations/CommandDesk.cpp
    src/gui/integrations/CommandMenu.cpp
    src/gui/integrations/CommandPrompt.cpp
    src/gui/integrations/SecretStore.cpp
    src/gui/integrations/SettingCalls.cpp
    src/gui/integrations/SettingField.cpp
    src/gui/integrations/SettingFieldList.cpp
    src/gui/integrations/SettingFieldListLayout.cpp
    src/gui/integrations/ModelDownloads.cpp
    src/gui/integrations/ModelShelf.cpp
    src/gui/sheet/ListCard.cpp
    src/gui/sheet/SegmentedChoice.cpp
    src/gui/sheet/Strands.cpp
    src/gui/sheet/SheetBanner.cpp
    src/gui/integrations/SettingsForm.cpp
    src/gui/integrations/SettingsSections.cpp
    src/gui/integrations/SettingsWindows.cpp
    src/gui/app/WindowMinimum.cpp
    src/gui/integrations/GetDesk.cpp
    src/gui/integrations/GetDeskMake.cpp
    src/gui/integrations/Makers.cpp
    src/gui/integrations/GetJob.cpp
    src/gui/integrations/GetMenu.cpp
    src/gui/integrations/Hearing.cpp
    src/gui/integrations/HeadlessRun.cpp
    src/gui/integrations/IntegrationCommands.cpp
    src/gui/integrations/IntegrationFacts.cpp
    src/gui/integrations/IntegrationEdits.cpp
    src/gui/integrations/IntegrationPackage.cpp
    src/gui/integrations/IntegrationRuntime.cpp
    src/gui/integrations/IntegrationSettings.cpp
    src/gui/integrations/IntegrationTrust.cpp
    src/gui/integrations/ProgramRunner.cpp
    src/gui/integrations/AnswerText.cpp
    src/gui/integrations/BuiltInSound.cpp
    src/gui/integrations/ChatIntegration.cpp
    src/gui/integrations/ChatProvider.cpp
    src/gui/integrations/CompletionsServer.cpp
    src/gui/integrations/ModelServerChat.cpp
    src/gui/integrations/OldAiSettings.cpp
    src/gui/integrations/IntegrationsStore.cpp
    src/gui/integrations/IntegrationsLoaded.cpp
    src/gui/mcp/McpServer.cpp
    src/gui/mcp/McpIntegration.cpp
    src/gui/host/EngineHostBounce.cpp
    src/gui/host/EngineHostAudioTakes.cpp
    src/gui/host/EngineHost.cpp
    src/gui/host/EngineHostPodImport.cpp
    src/gui/host/EngineHostEdit.cpp
    src/gui/host/EngineHostEditCords.cpp
    src/gui/host/EngineHostSilence.cpp
    src/gui/host/EngineHostParams.cpp
    src/gui/host/ControlApply.cpp
    src/gui/host/CueRunner.cpp
    src/gui/host/EngineHostControlSummary.cpp
    src/gui/host/EngineHostGroove.cpp
    src/gui/host/EngineHostPresets.cpp
    src/gui/host/EngineHostRecord.cpp
    src/gui/host/EngineHostFiles.cpp
    src/gui/host/EngineHostDeck.cpp
    src/gui/host/EngineHostMedia.cpp
    src/gui/host/EngineHostProject.cpp
    src/gui/host/EngineHostShare.cpp
    src/gui/host/MediaFate.cpp
    src/gui/host/ProjectArchive.cpp
    src/gui/host/EngineHostMetapad.cpp
    src/gui/host/AnnotationDesk.cpp
    src/gui/host/EngineHostCordShapes.cpp
    src/gui/host/EngineHostMidi.cpp
    src/gui/host/EngineHostMidiControl.cpp
    src/gui/host/EngineHostRollRecord.cpp
    src/gui/host/EngineHostMidiGraph.cpp
    src/gui/host/EngineHostSync.cpp
    src/gui/host/EngineHostLink.cpp
    src/gui/host/LinkSync.cpp
    src/gui/host/EngineHostAutomation.cpp
    src/gui/host/EngineHostSequencer.cpp
    src/gui/host/EngineHostAudio.cpp
    src/gui/host/EngineHostTriggers.cpp
    src/gui/editor/juce/BankStep.cpp
    src/gui/host/EngineHostClipNotes.cpp
    src/gui/host/EngineHostClipOps.cpp
    src/gui/host/EngineHostCapture.cpp
    src/gui/host/EngineHostTouch.cpp
    src/gui/host/EngineHostChoices.cpp
    src/gui/host/EngineHostControlCords.cpp
    src/gui/host/EngineHostHandOver.cpp
    src/gui/host/EngineHostDevice.cpp
    src/gui/host/EngineHostDocument.cpp
    src/gui/host/EngineHostInsert.cpp
    src/gui/host/EngineHostLiveSync.cpp
    src/gui/host/EngineHostMidiCords.cpp
    src/gui/host/EngineHostNodes.cpp
    src/gui/host/EngineHostOffline.cpp
    src/gui/host/EngineHostPodClipboard.cpp
    src/gui/host/EngineHostPods.cpp
    src/gui/host/MappingTransfer.cpp
    src/gui/host/EngineHostPseudo.cpp
    src/gui/host/EngineHostRetro.cpp
    src/gui/host/EngineHostInputReach.cpp
    src/gui/host/EngineHostTakeNotes.cpp
    src/gui/host/EngineHostTransport.cpp
    src/gui/host/EngineHostDaw.cpp
    src/gui/host/EngineHostIntegrations.cpp
    src/gui/host/EngineHostOrganismAsks.cpp
    src/gui/host/DawBridge.cpp
    src/gui/host/EngineHostUndo.cpp
    src/gui/host/EngineHostViews.cpp
    src/gui/host/EngineHostPattern.cpp
    src/gui/host/EngineHostPatternSteps.cpp
    src/gui/host/EngineHostNoteBanks.cpp
    src/gui/host/EngineHostChance.cpp
    src/gui/host/EngineHostParamBanks.cpp
    src/gui/host/EngineHostClips.cpp
    src/gui/host/EngineHostSamples.cpp
    src/gui/host/EngineHostPlugins.cpp
    src/gui/host/OscHost.cpp
    src/gui/host/OscUdpListener.cpp
    src/gui/settings/OscNetRows.cpp
    src/gui/settings/OscSerial.cpp
    src/gui/host/ModHost.cpp
)

# Video decode: the OS framework where there is one (AVFoundation, Media
# Foundation), FFmpeg's LGPL libraries on Linux via pkg-config - the system's,
# or the trimmed build packaging/linux/ffmpeg-lite.sh makes (HUM_FFMPEG_ROOT).
# Without any, VideoPlayer plays HAP videos only; the configure says so.
#
# Video encode (what Bounce writes): the same OS frameworks, which is why
# macOS and Windows ship no encoder of their own and nothing under the GPL -
# HUM_VIDEO_NATIVE picks VideoEncoderMac.mm / VideoEncoderWin.cpp. Linux has
# no system encoder, so it goes through the FFmpeg above, whose x264 is the
# reason ffmpeg-lite.sh is a GPL build.
set(HUM_MEDIA_SOURCES src/gui/video/VideoLayer.cpp src/gui/video/VideoEncoder.cpp)
add_library(hum_video INTERFACE)
target_link_libraries(hum_video INTERFACE hum_ffmpeg)


if(APPLE)
  list(APPEND HUM_MEDIA_SOURCES src/gui/video/VideoLayerMac.mm src/gui/video/VideoEncoderMac.mm)
  target_link_libraries(hum_video INTERFACE
    "-framework AVFoundation" "-framework CoreMedia" "-framework CoreVideo")
  target_compile_definitions(hum_video INTERFACE HUM_VIDEO_NATIVE=1)
  message(STATUS "video encode: AVFoundation (H.264 through the system encoder)")
elseif(WIN32)
  list(APPEND HUM_MEDIA_SOURCES src/gui/video/VideoLayerMediaFoundation.cpp src/gui/video/VideoEncoderWin.cpp)
  target_link_libraries(hum_video INTERFACE mfplat mfreadwrite mfuuid ole32)
  target_compile_definitions(hum_video INTERFACE HUM_MEDIA_FOUNDATION=1 HUM_VIDEO_NATIVE=1)
  message(STATUS "video decode: Media Foundation")
  message(STATUS "video encode: Media Foundation (H.264 through the system encoder)")
endif()

if(HUM_FFMPEG_FOUND)
  list(APPEND HUM_MEDIA_SOURCES src/gui/video/VideoLayerFfmpeg.cpp)
  message(STATUS "video decode: the system's, with FFmpeg behind it for what it cannot open")
elseif(NOT APPLE AND NOT WIN32)
  message(WARNING
    "no FFmpeg development files (libavcodec-dev libavformat-dev libswscale-dev "
    "libswresample-dev): VideoPlayer will play HAP videos only in this build, and "
    "no video will give up its sound.")
endif()

# The rpath is a target property, not a link option: Ninja eats the $ORIGIN.
function(hum_link_video target)
  target_link_libraries(${target} PRIVATE hum_media)
  if(HUM_FFMPEG_FOUND AND HUM_FFMPEG_ROOT)
    set_property(TARGET ${target} APPEND PROPERTY BUILD_RPATH
      "\$ORIGIN/lib" "${HUM_FFMPEG_ROOT}/lib")
  endif()
endfunction()

# hum_tests is created in Tests.cmake, which is included BEFORE this file, so
# the link belongs here rather than there. VideoHwAccel.h is FFmpeg's own
# header: without this the suite that covers it compiled only where libavutil
# happened to sit in /usr/include, and broke the Windows build instead.
if(TARGET hum_tests)
  hum_link_video(hum_tests)
endif()

if(APPLE)
  list(APPEND HUM_HOST_SOURCES src/gui/integrations/SecretStoreMac.cpp)
elseif(WIN32)
  list(APPEND HUM_HOST_SOURCES src/gui/integrations/SecretStoreWin.cpp)
else()
  list(APPEND HUM_HOST_SOURCES src/gui/integrations/SecretStoreFile.cpp)
endif()
if(APPLE)
  list(APPEND HUM_HOST_SOURCES src/gui/host/GamepadHostMac.mm src/gui/host/DeviceProbeMac.cpp)
else()
  list(APPEND HUM_HOST_SOURCES src/gui/host/DeviceProbeNone.cpp)
endif()
if(WIN32)
  list(APPEND HUM_GUI_SOURCES src/gui/plugins/EmbeddedPluginViewWin.cpp)
endif()
if(APPLE)
  list(APPEND HUM_GUI_SOURCES
    src/gui/plugins/EmbeddedPluginViewMac.mm
    src/gui/plugins/PluginEditorWindowMac.mm
    src/gui/app/AppNapMac.mm
    src/gui/app/MenuBarTitlesMac.mm
    src/gui/tracks/FileDragImageMac.mm
  )
endif()

# Outside the HUM_GUI guard: hum_tests reads the tour copy too.
file(GLOB HUM_EMBEDDED_ART CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/resources/glyphs/*.svg"
     "${CMAKE_CURRENT_SOURCE_DIR}/resources/glyphs/*.png")
file(GLOB HUM_EMBEDDED_GUIDE CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/resources/guide/*.md")
# The Assistant's built-in skills (resources/skills/<name>/SKILL.md) are
# compiled in as <name>.skill.md, since embedded resources keep only a name.
file(GLOB HUM_SKILL_FILES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/resources/skills/*/SKILL.md")
set(HUM_EMBEDDED_SKILLS "")
foreach(skill ${HUM_SKILL_FILES})
  get_filename_component(folder "${skill}" DIRECTORY)
  get_filename_component(name "${folder}" NAME)
  set(copy "${CMAKE_CURRENT_BINARY_DIR}/embedded-skills/${name}.skill.md")
  configure_file("${skill}" "${copy}" COPYONLY)
  list(APPEND HUM_EMBEDDED_SKILLS "${copy}")
endforeach()
# The interface strings (resources/translations/<code>/app.po) and the tour's
# translations (<code>/guide/) are compiled in. Embedded resources keep only a
# file's name, so each is copied in as <name>.<code>.<ext>, the name the app
# looks for (app.it.po, 1-welcome.it.md).
file(GLOB HUM_TRANSLATED_TOUR CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/resources/translations/*/app.po"
     "${CMAKE_CURRENT_SOURCE_DIR}/resources/translations/*/guide/*.md")
set(HUM_EMBEDDED_TRANSLATIONS "")
foreach(page ${HUM_TRANSLATED_TOUR})
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}/resources/translations" "${page}")
  string(REGEX MATCH "^[^/]+" code "${rel}")
  get_filename_component(stem "${page}" NAME_WE)
  get_filename_component(ext "${page}" LAST_EXT)
  set(copy "${CMAKE_CURRENT_BINARY_DIR}/translated-pages/${stem}.${code}${ext}")
  configure_file("${page}" "${copy}" COPYONLY)
  list(APPEND HUM_EMBEDDED_TRANSLATIONS "${copy}")
endforeach()
# Each built-in integration's Read me (resources/integrations/<id>/README.md)
# and its translations (resources/translations/<code>/integrations/<id>/) are
# compiled in as integration-<id>.md and integration-<id>.<code>.md, the names
# the Info window asks for; the integration-read-me tests fail if they drift.
file(GLOB HUM_BUILT_IN_READ_MES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/resources/integrations/*/README.md"
     "${CMAKE_CURRENT_SOURCE_DIR}/resources/translations/*/integrations/*/README.md")
set(HUM_EMBEDDED_READ_MES "")
foreach(page ${HUM_BUILT_IN_READ_MES})
  get_filename_component(folder "${page}" DIRECTORY)
  get_filename_component(id "${folder}" NAME)
  file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}/resources" "${page}")
  if(rel MATCHES "^translations/([^/]+)/")
    set(copy "${CMAKE_CURRENT_BINARY_DIR}/read-mes/integration-${id}.${CMAKE_MATCH_1}.md")
  else()
    set(copy "${CMAKE_CURRENT_BINARY_DIR}/read-mes/integration-${id}.md")
  endif()
  configure_file("${page}" "${copy}" COPYONLY)
  list(APPEND HUM_EMBEDDED_READ_MES "${copy}")
endforeach()
juce_add_binary_data(hum_assets SOURCES
  "${CMAKE_CURRENT_SOURCE_DIR}/resources/logo.png"
  "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon/icon-1024.png"
  "${CMAKE_CURRENT_SOURCE_DIR}/../CHANGELOG.md"
  ${HUM_EMBEDDED_TRANSLATIONS}
  ${HUM_EMBEDDED_READ_MES}
  ${HUM_EMBEDDED_ART}
  ${HUM_EMBEDDED_GUIDE}
  ${HUM_EMBEDDED_SKILLS})
