cmake_minimum_required(VERSION 3.24)
project(ClipForge VERSION 1.8.0 LANGUAGES CXX)
if(CMAKE_CXX_CL_SHOWINCLUDES_PREFIX MATCHES "inclusion du fichier")
  # Some French-only MSVC kits emit UTF-8 but CMake probes the prefix as OEM text.
  set(CMAKE_CL_SHOWINCLUDES_PREFIX "Remarque : inclusion du fichier :  ")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
if(NOT MSVC OR NOT WIN32)
  message(FATAL_ERROR "ClipForge requires Windows x64 and MSVC")
endif()
find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Widgets Quick QuickControls2 Multimedia Network Sql Test)
set(OBS_ROOT "${CMAKE_SOURCE_DIR}/.deps/obs" CACHE PATH "OBS portable runtime")
set(OBS_SOURCE "${CMAKE_SOURCE_DIR}/.deps/obs-source/obs-studio-32.2.2-sources" CACHE PATH "Matching OBS source")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/obs-include")
file(WRITE "${CMAKE_BINARY_DIR}/obs-include/obsconfig.h" "#pragma once\n#define OBS_DATA_PATH \"data\"\n#define OBS_PLUGIN_PATH \"obs-plugins\"\n#define OBS_RELEASE_CANDIDATE 0\n#define OBS_BETA 0\n")
add_library(obs SHARED IMPORTED)
set_target_properties(obs PROPERTIES IMPORTED_IMPLIB "${OBS_ROOT}/obs.lib" IMPORTED_LOCATION "${OBS_ROOT}/bin/64bit/obs.dll" INTERFACE_INCLUDE_DIRECTORIES "${OBS_SOURCE}/libobs;${CMAKE_BINARY_DIR}/obs-include")
add_compile_options(/utf-8 /W4 /permissive-)
add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
# .cfclip, ClipForge's own clip format (R&D): Qt Core only, shared by the app, the cfclip tool and the tests.
add_library(clipforge_archive STATIC
 src/archive/ClipArchive.cpp src/archive/ClipArchive.h src/archive/Packing.cpp src/archive/Packing.h
 src/archive/Packer.cpp src/archive/Packer.h)
target_include_directories(clipforge_archive PUBLIC src)
target_link_libraries(clipforge_archive PUBLIC Qt6::Core)
add_library(clipforge_core STATIC
 src/settings/Settings.cpp src/settings/Settings.h src/settings/Recommendation.cpp src/settings/Recommendation.h
 src/capture/ObsEngine.cpp src/capture/ObsEngine.h
 src/capture/sources/ObsSources.cpp src/capture/replay/ObsReplay.cpp src/capture/obs/ObsLifecycle.cpp
 src/capture/sources/VoiceApps.cpp src/capture/sources/VoiceApps.h src/capture/sources/VoiceAudio.cpp src/capture/sources/VoiceAudio.h
 src/capture/sources/SdrPicture.cpp src/capture/sources/SdrPicture.h
 src/platform/WindowCatalog.cpp src/platform/WindowCatalog.h src/platform/ScreenLight.cpp src/platform/ScreenLight.h
 src/platform/LaunchRequest.cpp src/platform/LaunchRequest.h src/platform/FileAssociation.cpp src/platform/FileAssociation.h
 src/hotkeys/GlobalHotkeys.cpp src/hotkeys/GlobalHotkeys.h
 src/library/BestOf.cpp src/library/BestOf.h src/library/KillStats.cpp src/library/KillStats.h
 src/share/QrCode.cpp src/share/QrCode.h src/share/LanAddress.cpp src/share/LanAddress.h src/share/PhonePage.cpp src/share/PhonePage.h src/share/PhoneShare.cpp src/share/PhoneShare.h
 src/library/ClipPath.cpp src/library/ClipPath.h src/library/ClipModel.cpp src/library/ClipModel.h src/library/ClipBrowser.cpp src/library/Sessions.cpp src/library/Sessions.h src/library/ClipPreviews.cpp src/library/ClipPreviews.h
 src/export/MediaJobs.cpp src/export/MediaJobs.h src/export/SlideshowExport.cpp src/export/SlideshowExport.h
 src/export/ExportOptions.h src/export/ExportArguments.cpp src/export/ExportArguments.h src/export/ClipInput.cpp src/export/ClipInput.h
 src/export/CaptionTrack.cpp src/export/CaptionTrack.h
 src/export/ClipPacker.cpp src/export/ClipPacker.h
 src/capture/FrameGrabber.cpp src/capture/FrameGrabber.h
 src/kills/KillGames.cpp src/kills/KillGames.h src/kills/PlayerName.cpp src/kills/PlayerName.h
 src/kills/KillFeed.cpp src/kills/KillFeed.h src/kills/KillText.cpp src/kills/KillText.h
 src/kills/KillBurst.cpp src/kills/KillBurst.h src/kills/KillSource.h src/kills/KillWatcher.cpp src/kills/KillWatcher.h
 src/kills/sources/TextLook.cpp src/kills/sources/TextLook.h
 src/kills/sources/LocalApi.cpp src/kills/sources/LocalApi.h
 src/kills/sources/LeagueSource.cpp src/kills/sources/LeagueSource.h
 src/kills/sources/WarThunderSource.cpp src/kills/sources/WarThunderSource.h
 src/kills/sources/MinecraftSource.cpp src/kills/sources/MinecraftSource.h
 src/kills/sources/GameStateCounter.cpp src/kills/sources/GameStateCounter.h
 src/kills/sources/GameStateConfig.cpp src/kills/sources/GameStateConfig.h
 src/kills/sources/GameStateSource.cpp src/kills/sources/GameStateSource.h
 src/kills/sources/TextReader.cpp src/kills/sources/TextReader.h
 src/kills/sources/ScreenReader.cpp src/kills/sources/ScreenReader.h
 src/kills/sources/ScreenSource.cpp src/kills/sources/ScreenSource.h
 src/editor/KillFocus.cpp src/editor/KillFocus.h src/editor/CaptionPainter.cpp src/editor/CaptionPainter.h src/editor/EditProject.cpp src/editor/EditProject.h
 src/speech/SpeechModel.cpp src/speech/SpeechModel.h src/speech/SpeechAudio.cpp src/speech/SpeechAudio.h
 src/speech/SpeechWords.cpp src/speech/SpeechWords.h src/speech/Transcriber.cpp src/speech/Transcriber.h
 src/speech/SubtitleMaker.cpp src/speech/SubtitleMaker.h
 src/playback/PlaybackAudio.cpp src/playback/PlaybackAudio.h
 src/integrations/DiscordIpc.cpp src/integrations/DiscordIpc.h src/integrations/DiscordPresence.cpp src/integrations/DiscordPresence.h)
target_include_directories(clipforge_core PUBLIC src)
target_link_libraries(clipforge_core PUBLIC clipforge_archive Qt6::Core Qt6::Gui Qt6::Sql Qt6::Multimedia Qt6::Network obs user32 shell32 advapi32 psapi ole32 oleaut32 runtimeobject version iphlpapi ws2_32)
# The crosshair over the games: its drawing, its settings, its window. Knows nothing of the capture.
add_library(clipforge_crosshair STATIC
 src/crosshair/design/CrosshairLayer.cpp src/crosshair/design/CrosshairLayer.h
 src/crosshair/design/CrosshairDesign.cpp src/crosshair/design/CrosshairDesign.h
 src/crosshair/design/CrosshairShapes.cpp src/crosshair/design/CrosshairShapes.h
 src/crosshair/design/CrosshairPainter.cpp src/crosshair/design/CrosshairPainter.h
 src/crosshair/design/CrosshairImage.cpp src/crosshair/design/CrosshairImage.h
 src/crosshair/design/CrosshairMargins.cpp src/crosshair/design/CrosshairMargins.h
 src/crosshair/design/CrosshairCode.cpp src/crosshair/design/CrosshairCode.h
 src/crosshair/design/CrosshairPresets.cpp src/crosshair/design/CrosshairPresets.h
 src/crosshair/CrosshairPrefs.cpp src/crosshair/CrosshairPrefs.h
 src/crosshair/CrosshairCaution.cpp src/crosshair/CrosshairCaution.h
 src/crosshair/CrosshairChoice.cpp src/crosshair/CrosshairChoice.h
 src/crosshair/CrosshairStore.cpp src/crosshair/CrosshairStore.h
 src/crosshair/overlay/CrosshairWindow.cpp src/crosshair/overlay/CrosshairWindow.h
 src/crosshair/overlay/CrosshairOverlay.cpp src/crosshair/overlay/CrosshairOverlay.h
 src/crosshair/overlay/FrontGame.cpp src/crosshair/overlay/FrontGame.h
 src/crosshair/overlay/AimButton.cpp src/crosshair/overlay/AimButton.h
 src/hotkeys/ToggleHotkey.cpp src/hotkeys/ToggleHotkey.h)
target_link_libraries(clipforge_crosshair PUBLIC clipforge_core gdi32)
qt_add_executable(ClipForge WIN32 src/app/main.cpp src/app/Controller.cpp src/app/Controller.h
 src/app/Updater.cpp src/app/Updater.h src/app/Overlay.cpp src/app/Overlay.h src/app/CaptureActions.cpp src/app/LibraryActions.cpp src/app/EditActions.cpp src/app/ShareActions.cpp src/app/NextUiActions.cpp src/app/GameProfiles.cpp src/app/Diagnostics.cpp src/app/Presence.cpp src/app/KillActions.cpp src/app/ClipArchiveActions.cpp
 src/app/MontageActions.cpp src/app/BestOfActions.cpp src/app/PhoneActions.cpp src/app/SpeechActions.cpp src/app/CaptionItem.cpp src/app/CaptionItem.h
 src/app/UiScript.cpp src/app/UiScript.h src/app/WindowFrame.cpp src/app/WindowFrame.h)
target_sources(ClipForge PRIVATE
 src/app/CrosshairController.cpp src/app/CrosshairController.h src/app/CrosshairItem.cpp src/app/CrosshairItem.h
 src/app/CrosshairGames.cpp src/app/CrosshairGames.h)
target_link_libraries(ClipForge PRIVATE clipforge_crosshair)
qt_add_resources(ClipForge crosshair_ui PREFIX "/" FILES ui/pages/CrosshairPage.qml assets/icons/crosshair.svg)
# Discord application used for the rich presence ("Clippe <jeu> avec ClipForge"); empty = presence off.
set(CLIPFORGE_DISCORD_APP_ID "" CACHE STRING "Discord application id for the rich presence (empty = default ClipForge app)")
if(NOT CLIPFORGE_DISCORD_APP_ID)
  set(CLIPFORGE_DISCORD_APP_ID "1565500101672042606")
endif()
target_compile_definitions(ClipForge PRIVATE CF_VERSION="${PROJECT_VERSION}" CF_VERSION_LABEL="1.8.0"
  CF_DISCORD_APP_ID="${CLIPFORGE_DISCORD_APP_ID}")
configure_file(packaging/windows.rc.in "${CMAKE_BINARY_DIR}/windows.rc" @ONLY)
set_source_files_properties("${CMAKE_BINARY_DIR}/windows.rc" PROPERTIES
  OBJECT_DEPENDS "${CMAKE_SOURCE_DIR}/assets/ClipForge.ico")
target_sources(ClipForge PRIVATE "${CMAKE_BINARY_DIR}/windows.rc")
target_link_libraries(ClipForge PRIVATE clipforge_core Qt6::GuiPrivate Qt6::Widgets Qt6::Quick Qt6::QuickControls2 Qt6::Multimedia Qt6::Network dbghelp)
# The new interface (Paramètres > Nouvelle interface) is made of many small files: every one of them is shipped.
file(GLOB_RECURSE CLIPFORGE_NEXT_UI RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS ui/next/*.qml ui/next/*.js ui/next/*.svg ui/shared/*.qml ui/shared/*.js)
qt_add_resources(ClipForge ui PREFIX "/" FILES
 ${CLIPFORGE_NEXT_UI} ui/shell/ClassicShell.qml
 ui/App.qml ui/theme/Theme.qml ui/theme/qmldir
 ui/components/WindowControls.qml ui/components/ActionButton.qml ui/components/Panel.qml ui/components/CField.qml ui/components/HotkeyField.qml ui/components/CCombo.qml ui/components/CSlider.qml ui/components/CDialog.qml ui/components/CMenu.qml ui/components/CMenuItem.qml ui/components/CMenuSeparator.qml ui/components/Onboarding.qml ui/components/UpdateDialog.qml ui/components/GameDialog.qml ui/components/CCheck.qml ui/components/Slideshow.qml ui/components/NewInterfaceCard.qml ui/components/KillTicks.qml ui/components/KillBadge.qml ui/components/BestOfButton.qml
 ui/pages/HomePage.qml ui/pages/ClipsPage.qml ui/pages/RecordPage.qml
 ui/pages/EditorPage.qml ui/pages/GamesPage.qml ui/pages/SettingsPage.qml ui/pages/StatsPage.qml
 assets/icons/home.svg assets/icons/clips.svg assets/icons/record.svg
 assets/icons/edit.svg assets/icons/games.svg assets/icons/settings.svg assets/icons/stats.svg assets/icons/clipforge-mark.svg
 assets/ClipForge.ico assets/branding/clipforge-logo-rond.png)
enable_testing()
qt_add_executable(core_tests tests/CoreTests.cpp)
target_link_libraries(core_tests PRIVATE clipforge_core Qt6::Test)
add_test(NAME core_tests COMMAND core_tests)
qt_add_executable(media_tests tests/MediaTests.cpp)
target_link_libraries(media_tests PRIVATE clipforge_core Qt6::Test Qt6::Multimedia)
qt_add_executable(fallback_tests tests/FallbackTests.cpp)
target_link_libraries(fallback_tests PRIVATE clipforge_core Qt6::Test)
qt_add_executable(archive_tests tests/ArchiveTests.cpp)
target_link_libraries(archive_tests PRIVATE clipforge_core Qt6::Test)
add_test(NAME archive_tests COMMAND archive_tests)
qt_add_executable(kill_tests tests/KillTests.cpp)
target_link_libraries(kill_tests PRIVATE clipforge_core Qt6::Test)
add_test(NAME kill_tests COMMAND kill_tests)
qt_add_executable(share_tests tests/ShareTests.cpp tests/SyntheticMedia.h)
target_link_libraries(share_tests PRIVATE clipforge_core Qt6::Test)
add_test(NAME share_tests COMMAND share_tests)
qt_add_executable(export_tests tests/ExportTests.cpp tests/SyntheticMedia.h)
target_link_libraries(export_tests PRIVATE clipforge_core Qt6::Test)
add_test(NAME export_tests COMMAND export_tests)
qt_add_executable(speech_tests tests/SpeechTests.cpp)
target_link_libraries(speech_tests PRIVATE clipforge_core Qt6::Test)
add_test(NAME speech_tests COMMAND speech_tests)
qt_add_executable(crosshair_tests tests/CrosshairTests.cpp)
target_link_libraries(crosshair_tests PRIVATE clipforge_crosshair Qt6::Test)
add_test(NAME crosshair_tests COMMAND crosshair_tests)
# Command-line prototype: pack an MP4 replay into .cfclip, export it back to MP4 (docs/research/CFCLIP.md).
qt_add_executable(cfclip tools/cfclip/main.cpp)
target_link_libraries(cfclip PRIVATE clipforge_archive)
add_executable(ClipForgeFixture WIN32 tests/CaptureFixture.cpp)
target_link_libraries(ClipForgeFixture PRIVATE user32 gdi32)
set_tests_properties(core_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
set_tests_properties(core_tests PROPERTIES
 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${Qt6_DIR}/../../../plugins"
 ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${OBS_ROOT}/bin/64bit;PATH=path_list_prepend:${Qt6_DIR}/../../../bin")
install(TARGETS ClipForge RUNTIME DESTINATION .)
