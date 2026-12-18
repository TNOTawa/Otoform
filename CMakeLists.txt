cmake_minimum_required(VERSION 3.18)
project(Otoform VERSION 1.0.0 LANGUAGES CXX)
if(NOT MINGW OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "Use MinGW-w64 x64 (G++)")
endif()
set(CMAKE_CXX_STANDARD 17)
# Keep the plugin and repository artwork in sync, with no runtime asset lookup.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS icons/otoform-v.svg)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/icons/otoform-v.svg" OTOFORM_SVG)
configure_file(icons/otoform_logo.h.in otoform_logo.h @ONLY)
set(juce plugin/JuceLibraryCode)
set(modules third_party/JUCE/modules)
set(sources ${juce}/BinaryData.cpp)
foreach(m audio_basics audio_devices audio_formats audio_plugin_client_utils audio_plugin_client_VST3
          audio_processors audio_utils core data_structures dsp events graphics gui_basics gui_extra opengl)
  list(APPEND sources ${juce}/include_juce_${m}.cpp)
endforeach()
foreach(u synthesis common plugin interface_editor_components interface_editor_sections
          interface_editor_sections2 interface_look_and_feel interface_wavetable)
  list(APPEND sources src/unity_build/${u}.cpp)
endforeach()
add_library(Otoform MODULE plugin/Otoform.def ${sources})
set_target_properties(Otoform PROPERTIES PREFIX "" SUFFIX ".vst3")
target_include_directories(Otoform PRIVATE ${CMAKE_CURRENT_BINARY_DIR} ${juce} ${modules} ${modules}/juce_audio_processors/format_types/VST3_SDK
  third_party src/common src/common/wavetable src/plugin src/interface/editor_components src/interface/editor_sections
  src/interface/look_and_feel src/interface/wavetable src/interface/wavetable/editors src/interface/wavetable/overlays
  src/synthesis/synth_engine src/synthesis/effects src/synthesis/filters src/synthesis/framework src/synthesis/lookups
  src/synthesis/modulators src/synthesis/modules src/synthesis/producers src/synthesis/utilities)
target_compile_definitions(Otoform PRIVATE NDEBUG NO_AUTH=1 JUCE_OPENGL3=1 JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0 JucePlugin_Build_VST=0 JucePlugin_Build_VST3=1 JucePlugin_Build_Standalone=0
  JUCE_APP_VERSION=1.0.0 JUCE_APP_VERSION_HEX=0x10000 WINVER=0x0A00 _WIN32_WINNT=0x0A00
  NOMINMAX JUCE_USE_WINRT_MIDI=0 JUCE_USE_WINDOWS_MEDIA_FORMAT=0)
target_compile_options(Otoform PRIVATE -O1 -msse4.1 -Wa,-mbig-obj -Wno-deprecated-declarations
  -Wno-attributes -includecstdint -includecstring -includelimits -includecmath)
target_link_options(Otoform PRIVATE -static -s)
target_link_libraries(Otoform PRIVATE winmm wininet ws2_32 version shlwapi imm32 ole32 oleaut32
  uuid comdlg32 comctl32 opengl32 glu32 gdi32 gdiplus setupapi dbghelp dwmapi dwrite dxgi d2d1
  windowscodecs advapi32 shell32 ksuser strmiids bcrypt)
