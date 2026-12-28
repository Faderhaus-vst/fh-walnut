cmake_minimum_required(VERSION 3.22)

# Statische MSVC-Runtime: das Plugin braucht kein extra VC++-Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" APP_VERSION LIMIT_COUNT 1)
string(STRIP "${APP_VERSION}" APP_VERSION)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION")

project(PbWalnut VERSION ${APP_VERSION})

add_subdirectory(libs/JUCE)
include(dsys/DesignSystem.cmake)
include(kit/PbKit.cmake)

juce_add_binary_data(WalnutAssets HEADER_NAME WalnutAssets.h NAMESPACE WalnutAssets SOURCES
    Resources/fonts/BarlowSemiCondensed-SemiBold.ttf Resources/fonts/BarlowSemiCondensed-Bold.ttf
    Resources/fonts/Righteous-Regular.ttf)
set_target_properties(WalnutAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

pb_add_plugin(PbWalnut
    NAME        "FH Walnut"
    CODE        Wlnt
    SYNTH
    CATEGORIES  Instrument Synth
    SOURCES     Source/Params.cpp Source/Presets.cpp Source/Packs.cpp Source/Processor.cpp Source/Dsp/Engine.cpp
                Source/Ui/Look.cpp Source/Ui/Editor.cpp
    STRINGS     Source/Strings.cpp)
target_link_libraries(PbWalnut PRIVATE WalnutAssets juce::juce_audio_processors)
if(MSVC)
    target_compile_options(PbWalnut PRIVATE /bigobj /fp:fast)
else()
    target_compile_options(PbWalnut PRIVATE -ffast-math -fno-finite-math-only)
endif()

# Messprogramm (Klang, Zustand, alle Presets, Bedienung) und Bilder der Oberfläche
add_executable(PbWalnutTest Tests/WalnutTest.cpp)
add_executable(PbWalnutTool Tools/Tool.cpp)
foreach(tool PbWalnutTest PbWalnutTool)
    target_link_libraries(${tool} PRIVATE PbWalnut)
    target_compile_definitions(${tool} PRIVATE $<TARGET_PROPERTY:PbWalnut,COMPILE_DEFINITIONS>)
    target_include_directories(${tool} PRIVATE $<TARGET_PROPERTY:PbWalnut,INCLUDE_DIRECTORIES>)
    target_compile_features(${tool} PRIVATE cxx_std_17)
    if(MSVC)
        target_compile_options(${tool} PRIVATE /utf-8 /bigobj)
    endif()
endforeach()
add_test(NAME PbWalnutTest COMMAND PbWalnutTest)

# Lädt das gebaute Bundle wie eine DAW
juce_add_console_app(PbWalnutHostCheck PRODUCT_NAME "PbWalnutHostCheck")
target_sources(PbWalnutHostCheck PRIVATE Tests/HostCheck.cpp)
target_include_directories(PbWalnutHostCheck PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/kit)
target_compile_definitions(PbWalnutHostCheck PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(PbWalnutHostCheck PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
if(MSVC)
    target_compile_options(PbWalnutHostCheck PRIVATE /utf-8)
endif()
