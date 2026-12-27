cmake_minimum_required(VERSION 3.22)
project(StingMachine VERSION 0.3.2 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
enable_testing()

# The loops and the machines: plain C++, no JUCE.
add_library(sting_dsp INTERFACE)
target_include_directories(sting_dsp INTERFACE dsp)

if(MSVC)
  target_compile_options(sting_dsp INTERFACE $<$<COMPILE_LANGUAGE:CXX>:/fp:contract>)
endif()

add_executable(dsp_tests tests/dsp_tests.cpp)
target_link_libraries(dsp_tests PRIVATE sting_dsp)
add_test(NAME dsp COMMAND dsp_tests)

add_executable(trial tests/trial.cpp)
target_link_libraries(trial PRIVATE sting_dsp)

option(STING_BUILD_PLUGIN "Build the JUCE plugin and its tests" ON)
if(STING_BUILD_PLUGIN)
  include(FetchContent)
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.7
    GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)


  # Rendered artwork, made by art/bench.py and art/pack.py.
  file(GLOB STING_IMAGES CONFIGURE_DEPENDS art/images/*)
  juce_add_binary_data(artwork HEADER_NAME ArtData.h NAMESPACE artdata SOURCES ${STING_IMAGES})

  # The codes identify the plugin inside saved songs. Never change them.
  juce_add_plugin(StingMachine
    PRODUCT_NAME "Sting Machine"
    COMPANY_NAME "Radiophonic Instruments"     # shared by all of them, so that hosts can list them together
    BUNDLE_ID "local.stingmachine.plugin"
    PLUGIN_MANUFACTURER_CODE Hstm
    PLUGIN_CODE Stm1
    FORMATS VST3 Standalone
    VST3_CATEGORIES Instrument Synth
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE)
  target_sources(StingMachine PRIVATE plugin/Processor.cpp plugin/Editor.cpp)
  target_compile_definitions(StingMachine PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(StingMachine
    PRIVATE sting_dsp artwork juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)


  # The manual goes with each, for the Help button.
  set(STING_MANUAL "${CMAKE_CURRENT_SOURCE_DIR}/manual/Sting Machine Manual.pdf")
  add_custom_command(TARGET StingMachine_VST3 POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${STING_MANUAL}" "$<TARGET_FILE_DIR:StingMachine_VST3>/../Resources/Sting Machine Manual.pdf" VERBATIM)
  add_custom_command(TARGET StingMachine_Standalone POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${STING_MANUAL}" "$<TARGET_FILE_DIR:StingMachine_Standalone>" VERBATIM)

  # The plugin's own code: saving, presets, and playing with pretend mouse events.
  juce_add_console_app(plugin_tests PRODUCT_NAME "plugin_tests")
  target_sources(plugin_tests PRIVATE tests/plugin_tests.cpp)
  target_link_libraries(plugin_tests PRIVATE StingMachine sting_dsp artwork juce::juce_audio_utils)
  add_test(NAME plugin COMMAND plugin_tests)

  # Loads the built VST3 as a DAW would.
  juce_add_console_app(host_test PRODUCT_NAME "host_test")
  target_sources(host_test PRIVATE tests/host_test.cpp)
  target_compile_definitions(host_test PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
  target_link_libraries(host_test PRIVATE sting_dsp juce::juce_audio_processors juce::juce_recommended_config_flags)
  add_dependencies(host_test StingMachine_VST3)
  get_target_property(sting_vst3 StingMachine_VST3 JUCE_PLUGIN_ARTEFACT_FILE)
  add_test(NAME host COMMAND host_test "${sting_vst3}")
endif()
