cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "")   # antes de project()
project(ClubInflator VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # sin depender de VC++ Redistributable
option(CLUB_BUILD_TESTS "Compila las pruebas de audio" ON)

# JUCE se descarga solo durante la configuración: no hay que instalar nada a mano.
# Para usar una copia local: -DFETCHCONTENT_SOURCE_DIR_JUCE=/ruta/a/JUCE
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.12
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_binary_data(ClubAssets SOURCES
    Resources/bg_a.jpg Resources/bg_b.jpg
    Resources/bread.png Resources/filling.png
    Resources/fader.png Resources/lever.png
    Resources/ClubPanel-Medium.ttf Resources/ClubPanel-SemiBold.ttf)

juce_add_plugin(ClubInflator
    PRODUCT_NAME                "CLUB-INFLATOR"
    COMPANY_NAME                "The Headquarters"
    BUNDLE_ID                   com.theheadquarters.clubinflator
    PLUGIN_MANUFACTURER_CODE    Thhq
    PLUGIN_CODE                 Clbi
    DESCRIPTION                 "Inflador de mezcla: densidad, presencia y saturacion"
    FORMATS                     VST3
    VST3_CATEGORIES             Fx Dynamics Distortion Mastering
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE)

set(CLUB_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Presets.cpp
    Source/dsp/InflatorEngine.cpp
    Source/gui/Skin.cpp
    Source/gui/Controls.cpp
    Source/gui/ScreenView.cpp)

target_sources(ClubInflator PRIVATE ${CLUB_SOURCES})
target_include_directories(ClubInflator PRIVATE Source)
target_compile_definitions(ClubInflator PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(ClubInflator
    PRIVATE
        ClubAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(CLUB_BUILD_TESTS)
    enable_testing()
    juce_add_console_app(ClubInflatorTests PRODUCT_NAME "ClubInflatorTests")
    target_sources(ClubInflatorTests PRIVATE Tests/Tests.cpp ${CLUB_SOURCES})
    target_include_directories(ClubInflatorTests PRIVATE Source)
    target_compile_definitions(ClubInflatorTests PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="CLUB-INFLATOR" JucePlugin_VersionString="${PROJECT_VERSION}")
    target_link_libraries(ClubInflatorTests PRIVATE
        ClubAssets juce::juce_audio_utils juce::juce_dsp
        juce::juce_recommended_config_flags)
    add_test(NAME dsp COMMAND ClubInflatorTests)
endif()
