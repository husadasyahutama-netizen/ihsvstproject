cmake_minimum_required(VERSION 3.22)
project(B3Core VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(B3CORE_BUILD_CLI                 "Build the offline renderer / DSP self-test CLI" ON)
option(B3CORE_BUILD_PLUGIN              "Build the JUCE VST3 / AU / Standalone plugin"   ON)
option(B3CORE_COPY_PLUGIN_AFTER_BUILD   "Copy plugin into system folders after build (Windows needs admin)" ON)
option(B3CORE_BUILD_INSTALLER           "Build the Windows NSIS installer (Windows only)" ON)

# ---------------------------------------------------------------------------
# Framework-free DSP core
# ---------------------------------------------------------------------------
add_library(b3core STATIC
    Source/Core/ParameterBank.cpp
    Source/Core/Organ.cpp
)
target_include_directories(b3core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Source/Core)
set_target_properties(b3core PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ---------------------------------------------------------------------------
# Offline renderer / self-tests (no JUCE required)
# ---------------------------------------------------------------------------
if(B3CORE_BUILD_CLI)
    add_executable(b3core-cli Source/CLI/main.cpp)
    target_link_libraries(b3core-cli PRIVATE b3core)
    enable_testing()
    add_test(NAME dsp_selftest COMMAND b3core-cli)
endif()

# ---------------------------------------------------------------------------
# JUCE plugin
# ---------------------------------------------------------------------------
if(B3CORE_BUILD_PLUGIN)
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.6
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)

    juce_add_plugin(B3CorePlugin
        PRODUCT_NAME          "B3-Core"
        COMPANY_NAME          "B3Core"
        PLUGIN_MANUFACTURER_CODE B3Cr
        PLUGIN_CODE           B3C1
        FORMATS               VST3 AU Standalone
        NEEDS_MIDI_INPUT      TRUE
        NEEDS_MIDI_OUTPUT     FALSE
        IS_MIDI_EFFECT        FALSE
        COPY_PLUGIN_AFTER_BUILD ${B3CORE_COPY_PLUGIN_AFTER_BUILD}
    )

    target_sources(B3CorePlugin PRIVATE
        Source/Plugin/PluginProcessor.cpp
        Source/Plugin/PluginEditor.cpp
    )
    target_include_directories(B3CorePlugin PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source/Plugin
    )

    target_link_libraries(B3CorePlugin PRIVATE
        b3core
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_basics
    )
    target_compile_definitions(B3CorePlugin PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
    )

    # -----------------------------------------------------------------------
    # Windows NSIS installer (target: B3CoreInstaller)
    # -----------------------------------------------------------------------
    if(WIN32 AND B3CORE_BUILD_INSTALLER)
        find_program(MAKENSIS_EXECUTABLE
            NAMES makensis makensis.exe
            HINTS
                "$ENV{ProgramFiles}/NSIS"
                "$ENV{ProgramW6432}/NSIS"
                "C:/Program Files/NSIS"
                "C:/Program Files (x86)/NSIS"
            PATH_SUFFIXES bin
        )

        if(MAKENSIS_EXECUTABLE)
            set(B3CORE_INSTALLER_OUTPUT
                "${CMAKE_BINARY_DIR}/B3-Core-${PROJECT_VERSION}-Win64-Setup.exe")

            add_custom_target(B3CoreInstaller
                COMMAND ${CMAKE_COMMAND}
                    -DMAKENSIS=${MAKENSIS_EXECUTABLE}
                    -DARTIFACTS_DIR=${CMAKE_BINARY_DIR}/B3CorePlugin_artefacts
                    -DCONFIG=$<CONFIG>
                    -DVERSION=${PROJECT_VERSION}
                    -DOUT_FILE=${B3CORE_INSTALLER_OUTPUT}
                    -DSCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/Installer/Windows/B3CoreInstaller.nsi
                    -P ${CMAKE_CURRENT_SOURCE_DIR}/Installer/Windows/build_installer.cmake
                DEPENDS B3CorePlugin_VST3 B3CorePlugin_Standalone
                COMMENT "Membuat installer Windows: ${B3CORE_INSTALLER_OUTPUT}"
                VERBATIM
            )
        else()
            message(STATUS
                "NSIS (makensis) tidak ditemukan -> target B3CoreInstaller dilewati. "
                "Pasang NSIS 3, lalu set -DMAKENSIS_EXECUTABLE=<path> dan jalankan ulang CMake.")
        endif()
    endif()
endif()
