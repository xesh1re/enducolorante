cmake_minimum_required(VERSION 3.22)

# En Windows el runtime de C++ va enlazado dentro del plugin: no hay que instalar nada extra
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

project(ENDUCOLORANTE VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENDU_BUILD_TESTS "Compilar las pruebas automáticas" ON)

# JUCE se descarga solo al configurar, con la versión fijada
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.6
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ENDUCOLORANTE
    COMPANY_NAME "ENDUCOLORANTE Audio"
    PRODUCT_NAME "ENDUCOLORANTE"
    BUNDLE_ID "com.enducolorante.enducolorante"
    PLUGIN_MANUFACTURER_CODE Endu
    PLUGIN_CODE Ecl1
    FORMATS VST3 Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx
    COPY_PLUGIN_AFTER_BUILD FALSE
)

set(ENDU_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_sources(ENDUCOLORANTE PRIVATE ${ENDU_SOURCES})

target_compile_definitions(ENDUCOLORANTE PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_compile_options(ENDUCOLORANTE PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

target_link_libraries(ENDUCOLORANTE
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(ENDU_BUILD_TESTS)
    enable_testing()
    # Pruebas de la base: procesador real de JUCE, sin ventana ni dispositivo de audio
    add_executable(EnduFoundationTests tests/FoundationTests.cpp ${ENDU_SOURCES})
    target_include_directories(EnduFoundationTests PRIVATE Source)
    target_compile_definitions(EnduFoundationTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_compile_options(EnduFoundationTests PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
    target_link_libraries(EnduFoundationTests PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
    add_test(NAME foundation COMMAND $<TARGET_FILE:EnduFoundationTests>)
endif()
