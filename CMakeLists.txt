cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Version minimale de macOS")
project(LNvox VERSION 0.5.0 LANGUAGES C CXX)
option(LNVOX_BUILD_PLUGIN "Compiler le plugin (necessite JUCE)" ON)
option(LNVOX_BUILD_CLAP "Compiler aussi le CLAP" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
add_library(lnvox_warnings INTERFACE)
if(MSVC)
  target_compile_options(lnvox_warnings INTERFACE /W4 /utf-8 /permissive-)
else()
  target_compile_options(lnvox_warnings INTERFACE -Wall -Wextra)
endif()

add_library(lnvox_dsp STATIC dsp/src/Engine.cpp)
target_include_directories(lnvox_dsp PUBLIC dsp/include)
target_link_libraries(lnvox_dsp PRIVATE lnvox_warnings)

add_executable(lnvox-cli tools/cli.cpp)
target_link_libraries(lnvox-cli PRIVATE lnvox_dsp lnvox_warnings)

enable_testing()
add_executable(lnvox-tests tests/tests.cpp)
target_link_libraries(lnvox-tests PRIVATE lnvox_dsp lnvox_warnings)
foreach(suite transparent latency blocks realtime curve ceiling timing clean change stereo silence robustness cpu)
  add_test(NAME ${suite} COMMAND lnvox-tests ${suite})
  set_tests_properties(${suite} PROPERTIES TIMEOUT 120)
endforeach()
set_tests_properties(cpu PROPERTIES RUN_SERIAL TRUE)   # mesure de temps : jamais en concurrence

if(LNVOX_BUILD_PLUGIN)
  include(FetchContent)
  # JUCE 9.0.7, epingle par empreinte. Copie locale : -DFETCHCONTENT_SOURCE_DIR_JUCE=chemin
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a)
  FetchContent_MakeAvailable(JUCE)
  if(LNVOX_BUILD_CLAP)
    # Branche principale epinglee : la derniere etiquette (0.26.0, 2022) est anterieure a CLAP 1.0.
    FetchContent_Declare(clap-juce-extensions
      GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
      GIT_TAG b37119e4ddf7da3cc386370ae51831c6b37c0333)
    FetchContent_MakeAvailable(clap-juce-extensions)
  endif()

  set(LNVOX_FORMATS VST3 Standalone)
  if(APPLE)
    list(APPEND LNVOX_FORMATS AU)
  endif()
  if(UNIX AND NOT APPLE)
    set(LNVOX_LV2_DEFAULT ON)
  else()
    set(LNVOX_LV2_DEFAULT OFF)
  endif()
  option(LNVOX_BUILD_LV2 "Compiler aussi le LV2" ${LNVOX_LV2_DEFAULT})
  if(LNVOX_BUILD_LV2)
    list(APPEND LNVOX_FORMATS LV2)
  endif()

  juce_add_plugin(LNvox
    PRODUCT_NAME "LNvox"
    COMPANY_NAME "Lnkhey"
    BUNDLE_ID com.lnkhey.lnvox
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/plugin/icon.png"
    # Ces deux codes forment l'identifiant du plugin : les changer casserait les projets existants.
    PLUGIN_MANUFACTURER_CODE Lntu
    PLUGIN_CODE Lnv1
    FORMATS ${LNVOX_FORMATS}
    VST3_CATEGORIES Fx Dynamics
    AU_MAIN_TYPE kAudioUnitType_Effect
    LV2URI "urn:lnkhey:lnvox"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "LNvox needs the microphone to compress your voice."
    COPY_PLUGIN_AFTER_BUILD FALSE)
  juce_add_binary_data(lnvox_assets SOURCES plugin/fonts/Inter-Medium.ttf plugin/fonts/Inter-SemiBold.ttf)
  target_sources(LNvox PRIVATE plugin/PluginProcessor.cpp plugin/PluginEditor.cpp plugin/Theme.cpp)
  target_compile_definitions(LNvox PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_ASIO=$<BOOL:${WIN32}>              # en-tetes fournis par JUCE, licence GPLv3
    JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1
    JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(LNvox
    PRIVATE lnvox_dsp lnvox_assets juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
  set(LNVOX_STANDALONE_SOURCES plugin/AudioHost.cpp plugin/AudioSettings.cpp)
  target_sources(LNvox_Standalone PRIVATE plugin/Standalone.cpp ${LNVOX_STANDALONE_SOURCES})
  if(LNVOX_BUILD_CLAP)
    clap_juce_extensions_plugin(TARGET LNvox
      CLAP_ID "com.lnkhey.lnvox"
      CLAP_FEATURES audio-effect compressor mono stereo)
  endif()

  juce_add_console_app(lnvox-plugin-tests PRODUCT_NAME "lnvox-plugin-tests")
  target_sources(lnvox-plugin-tests PRIVATE tests/plugin_tests.cpp ${LNVOX_STANDALONE_SOURCES})
  target_include_directories(lnvox-plugin-tests PRIVATE plugin)
  target_compile_definitions(lnvox-plugin-tests PRIVATE LNVOX_PROJECTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/projects")
  target_link_libraries(lnvox-plugin-tests PRIVATE LNvox lnvox_dsp juce::juce_audio_utils)
  add_test(NAME plugin COMMAND lnvox-plugin-tests)
  set_tests_properties(plugin PROPERTIES TIMEOUT 120)
endif()
