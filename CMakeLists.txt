cmake_minimum_required(VERSION 3.24)
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS version")
project(VocalTune VERSION 0.1.2 LANGUAGES C CXX OBJC OBJCXX)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.18-security
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

add_library(PitchEngine STATIC Source/PitchEngine.cpp)
target_compile_features(PitchEngine PUBLIC cxx_std_17)
target_include_directories(PitchEngine PUBLIC Source)
set_target_properties(PitchEngine PROPERTIES POSITION_INDEPENDENT_CODE ON)

juce_add_plugin(VocalTune
    COMPANY_NAME "Conor"
    BUNDLE_ID com.conman688.vocaltune
    PLUGIN_MANUFACTURER_CODE Conr
    PLUGIN_CODE Vtun
    FORMATS AU
    AU_MAIN_TYPE kAudioUnitType_Effect
    AU_SANDBOX_SAFE TRUE
    PRODUCT_NAME "Vocal Tune")

target_sources(VocalTune PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(VocalTune PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(VocalTune PRIVATE
    PitchEngine
    juce::juce_audio_processors
    juce::juce_recommended_config_flags)

add_custom_command(TARGET VocalTune_AU POST_BUILD
    COMMAND /usr/bin/codesign --force --sign - --timestamp=none "$<TARGET_BUNDLE_DIR:VocalTune_AU>"
    VERBATIM)
set_property(TARGET VocalTune_AU APPEND PROPERTY LINK_DEPENDS
    "$<TARGET_BUNDLE_DIR:VocalTune_AU>/Contents/Info.plist")

include(CTest)
if(BUILD_TESTING)
    add_executable(PitchEngineTests Tests/PitchEngineTests.cpp)
    target_link_libraries(PitchEngineTests PRIVATE PitchEngine)
    add_test(NAME PitchEngineTests COMMAND PitchEngineTests)

    add_executable(TuningStyleTests Tests/TuningStyleTests.cpp)
    target_link_libraries(TuningStyleTests PRIVATE VocalTune PitchEngine)
    # Use the module headers and settings from the shared plug-in target.
    target_include_directories(TuningStyleTests PRIVATE $<TARGET_PROPERTY:VocalTune,INCLUDE_DIRECTORIES>)
    target_compile_definitions(TuningStyleTests PRIVATE $<TARGET_PROPERTY:VocalTune,COMPILE_DEFINITIONS>)
    add_test(NAME TuningStyleTests COMMAND TuningStyleTests)
endif()
