cmake_minimum_required(VERSION 3.24)

project(VoiceRack VERSION 0.20 LANGUAGES C CXX)

# Single source of truth for the version shown in the UI (see VERSION.md).
set(VOICERACK_VERSION_STRING "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# JUCE 8.0.8 vendored locally, copied verbatim from the VoiceCleaner toolchain so
# the build stays reproducible and offline-capable. Only the build configuration
# is reused; none of VoiceCleaner's business code is.
set(JUCE_WEB_BROWSER 0 CACHE BOOL "" FORCE)
set(JUCE_USE_CURL 0 CACHE BOOL "" FORCE)
set(JUCE_VST3_CAN_REPLACE_VST2 0 CACHE BOOL "" FORCE)

add_subdirectory(vendor/JUCE)

# --- shared flags -------------------------------------------------------------
# JUCE_PLUGINHOST_VST3 has no juce_add_plugin keyword, so it is injected as a
# compile definition on every target that hosts sub plugins.
set(VOICERACK_HOST_DEFINITIONS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_AU=0
    JUCE_PLUGINHOST_VST=0
    JUCE_PLUGINHOST_LADSPA=0
    JUCE_IGNORE_VST3_MISMATCHED_PARAMETER_ID_WARNING=1
    VOICERACK_VERSION="${VOICERACK_VERSION_STRING}")

set(VOICERACK_CORE_SOURCES
    src/PluginCatalog.cpp
    src/VoiceRackProcessor.cpp)

set(VOICERACK_GUI_SOURCES
    src/QrSvgLoader.cpp
    src/ContactCard.cpp
    src/PresetManager.cpp
    src/InsertZone.cpp
    src/PluginEditorWindow.cpp
    src/PresetDialog.cpp
    src/PresetDropdown.cpp
    src/ScanProgressWindow.cpp
    src/VoiceRackEditor.cpp)

# --- the plugin ---------------------------------------------------------------
juce_add_plugin(VoiceRack
    COMPANY_NAME "Lingge"
    COMPANY_CODE "LG01"
    PLUGIN_CODE "VR01"
    PRODUCT_NAME "Voice Rack"
    PLUGIN_MANUFACTURER_CODE "Lgge"
    FORMATS VST3
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_SYNTH FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx)

juce_generate_juce_header(VoiceRack)

target_sources(VoiceRack PRIVATE
    ${VOICERACK_CORE_SOURCES}
    ${VOICERACK_GUI_SOURCES})

target_compile_definitions(VoiceRack PRIVATE
    ${VOICERACK_HOST_DEFINITIONS}
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:VoiceRack,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:VoiceRack,JUCE_VERSION>")

target_include_directories(VoiceRack PRIVATE src)
if (MSVC)
    target_compile_options(VoiceRack PRIVATE /utf-8)
endif()

target_link_libraries(VoiceRack PRIVATE
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)


# --- out-of-process plugin scanner -------------------------------------------
# Ships inside the plugin bundle, next to the dll. Scanning 150+ third-party
# modules inside Wave Link's own process is not an option: one bad module takes
# the host down. This child process dies alone.
juce_add_console_app(VoiceRackScanner
    PRODUCT_NAME "VoiceRackScanner"
    COMPANY_NAME "Lingge")

target_sources(VoiceRackScanner PRIVATE
    tools/ScanTool.cpp
    src/PluginCatalog.cpp)

target_compile_definitions(VoiceRackScanner PRIVATE
    ${VOICERACK_HOST_DEFINITIONS}
    JUCE_MODAL_LOOPS_PERMITTED=1)

target_include_directories(VoiceRackScanner PRIVATE src)
if (MSVC)
    target_compile_options(VoiceRackScanner PRIVATE /utf-8)
endif()

target_link_libraries(VoiceRackScanner PRIVATE
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_recommended_config_flags)

add_dependencies(VoiceRack_VST3 VoiceRackScanner)

# Drop the scanner next to the plugin dll so it travels with the bundle.
add_custom_command(TARGET VoiceRack_VST3 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:VoiceRackScanner>"
            "$<TARGET_FILE_DIR:VoiceRack_VST3>/VoiceRackScanner.exe"
    COMMENT "Copying VoiceRackScanner.exe into the VST3 bundle")

# --- offline verification app -------------------------------------------------
# Headless checks: empty-container passthrough, sub-plugin load, latency report.
# Modal loops are permitted so the VST3 instance-creation callback can be pumped.
juce_add_console_app(VoiceRackTests
    PRODUCT_NAME "VoiceRackTests"
    COMPANY_NAME "Lingge")

target_sources(VoiceRackTests PRIVATE
    tests/VoiceRackTests.cpp
    ${VOICERACK_CORE_SOURCES}
    ${VOICERACK_GUI_SOURCES})

target_compile_definitions(VoiceRackTests PRIVATE
    ${VOICERACK_HOST_DEFINITIONS}
    JUCE_MODAL_LOOPS_PERMITTED=1)

target_include_directories(VoiceRackTests PRIVATE src)
if (MSVC)
    target_compile_options(VoiceRackTests PRIVATE /utf-8)
endif()

target_link_libraries(VoiceRackTests PRIVATE
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_recommended_config_flags)

# The catalog test drives the real out-of-process scanner, so it needs the exe
# next to itself too (that is how the plugin finds it inside the bundle).
add_dependencies(VoiceRackTests VoiceRackScanner)
add_custom_command(TARGET VoiceRackTests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:VoiceRackScanner>"
            "$<TARGET_FILE_DIR:VoiceRackTests>/VoiceRackScanner.exe"
    COMMENT "Copying VoiceRackScanner.exe next to the test app")