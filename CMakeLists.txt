cmake_minimum_required(VERSION 3.22)

# La versione viene dal file VERSION; la build automatica la sovrascrive con -DAD_VERSION=1.0.<n>
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" AD_VERSION_FILE LIMIT_COUNT 1)
if(NOT AD_VERSION)
    set(AD_VERSION "${AD_VERSION_FILE}")
endif()

project(AudioDiagnostica VERSION ${AD_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Runtime C++ statico: l'app installata non richiede il Visual C++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(AD_REPO "WaxStefanoMusic/Audio.Diagnostica" CACHE STRING "Repository GitHub da cui l'app si aggiorna")
set(JUCE_WEBVIEW2_PACKAGE_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/third_party" CACHE PATH "Cartella con l'SDK WebView2 (scripts/get-webview2.ps1)")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# L'interfaccia e' una sola pagina HTML, incorporata in app e plugin
juce_add_binary_data(ADUi SOURCES ui/index.html)

set(AD_COMMON_SOURCES
    src/WebUI.cpp
    src/WebUI.h
    src/Updater.cpp
    src/Updater.h)

set(AD_COMMON_DEFS
    JUCE_WEB_BROWSER=1
    JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
    JUCE_USE_CURL=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    AD_VERSION_STRING="${PROJECT_VERSION}"
    AD_REPO_STRING="${AD_REPO}")

# ---------------------------------------------------------------- app per Windows
juce_add_gui_app(ADApp
    PRODUCT_NAME    "Audio Diagnostica"
    COMPANY_NAME    "WaxStefano Music"
    BUNDLE_ID       com.waxstefanomusic.audiodiagnostica
    ICON_BIG        "${CMAKE_CURRENT_SOURCE_DIR}/installer/icon.png"
    NEEDS_WEBVIEW2  TRUE)

target_sources(ADApp PRIVATE src/app/Main.cpp ${AD_COMMON_SOURCES})
target_compile_definitions(ADApp PRIVATE ${AD_COMMON_DEFS}
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:ADApp,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:ADApp,JUCE_VERSION>")
target_include_directories(ADApp PRIVATE src)
target_link_libraries(ADApp
    PRIVATE
        ADUi
        juce::juce_gui_extra
        juce::juce_data_structures
        juce::juce_cryptography
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

# ---------------------------------------------------------------- plugin VST3
juce_add_plugin(ADPlugin
    PRODUCT_NAME                "Audio Diagnostica"
    COMPANY_NAME                "WaxStefano Music"
    PLUGIN_MANUFACTURER_CODE    Wxsm
    PLUGIN_CODE                 Adgn
    BUNDLE_ID                   com.waxstefanomusic.audiodiagnostica.plugin
    FORMATS                     VST3 Standalone   # Standalone: solo per provare il plugin senza DAW, non viene installato
    VST3_CATEGORIES             Fx Analyzer
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    NEEDS_WEBVIEW2              TRUE)

target_sources(ADPlugin PRIVATE
    src/plugin/Capture.cpp
    src/plugin/Capture.h
    src/plugin/PluginProcessor.cpp
    src/plugin/PluginProcessor.h
    src/plugin/PluginEditor.cpp
    src/plugin/PluginEditor.h
    ${AD_COMMON_SOURCES})
target_compile_definitions(ADPlugin PRIVATE ${AD_COMMON_DEFS})
target_include_directories(ADPlugin PRIVATE src)
target_link_libraries(ADPlugin
    PRIVATE
        ADUi
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_extra
        juce::juce_cryptography
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

if(MSVC)
    target_compile_options(ADApp PRIVATE /utf-8 /W3)
    target_compile_options(ADPlugin PRIVATE /utf-8 /W3)
endif()

# ---------------------------------------------------------------- test della cattura
juce_add_console_app(ADCaptureTest PRODUCT_NAME "ADCaptureTest")
target_sources(ADCaptureTest PRIVATE tests/CaptureTest.cpp src/plugin/Capture.cpp src/plugin/Capture.h)
target_compile_definitions(ADCaptureTest PRIVATE JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
target_link_libraries(ADCaptureTest
    PRIVATE juce::juce_audio_basics juce::juce_core
    PUBLIC juce::juce_recommended_config_flags)

if(MSVC)
    target_compile_options(ADCaptureTest PRIVATE /utf-8 /W3)
endif()
