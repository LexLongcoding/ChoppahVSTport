# SPDX-License-Identifier: MPL-2.0
# CHOPPAH as a VST3 instrument: the firmware's engine (app/dsp, untouched) in a DPF plugin.
#
#   cmake -S plugin -B build/plugin -DCMAKE_BUILD_TYPE=Release && cmake --build build/plugin -j
#
# The result: build/plugin/bin/CHOPPAH.vst3 (with the factory breaks in Contents/Resources/breaks).
cmake_minimum_required(VERSION 3.15)
project(choppah_plugin VERSION 0.1.3 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 99)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CHP_REPO ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(CHP_DSP ${CHP_REPO}/app/dsp)
set(CHP_COPIES 16)
option(CHP_FACTORY "build the factory break library into the bundle (needs python3)" ON)

if(CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    message(FATAL_ERROR "The engine (app/dsp) uses GCC/Clang attributes: build Windows with MinGW (see plugin/README.md)")
endif()

add_subdirectory(deps/DPF)

# --- the engine, CHP_COPIES times: each copy's names suffixed _cN (src/engine/chp_rename.h) ---------------------------
set(CHP_GEN ${CMAKE_CURRENT_BINARY_DIR}/engine_copies)
file(MAKE_DIRECTORY ${CHP_GEN})
set(CHP_ENGINE_SOURCES)
math(EXPR CHP_LAST "${CHP_COPIES} - 1")
foreach(k RANGE ${CHP_LAST})
    foreach(unit brk brk_fx adpcm brk_math brk_split)
        set(f ${CHP_GEN}/c${k}_${unit}.c)
        set(body "/* generated: engine copy ${k} */\n#define CHP_COPY ${k}\n#include \"chp_rename.h\"\n#include \"${CHP_DSP}/${unit}.c\"\n")
        if(EXISTS ${f})
            file(READ ${f} old)
        else()
            set(old "")
        endif()
        if(NOT old STREQUAL body)
            file(WRITE ${f} "${body}")
        endif()
        list(APPEND CHP_ENGINE_SOURCES ${f})
    endforeach()
    set(f ${CHP_GEN}/c${k}_api.cpp)
    set(body "/* generated: engine copy ${k}'s table */\n#define CHP_COPY ${k}\n#include \"chp_api_copy.cpp\"\n")
    if(EXISTS ${f})
        file(READ ${f} old)
    else()
        set(old "")
    endif()
    if(NOT old STREQUAL body)
        file(WRITE ${f} "${body}")
    endif()
    list(APPEND CHP_ENGINE_SOURCES ${f})
endforeach()

add_library(chp_engine STATIC ${CHP_ENGINE_SOURCES} src/engine/chp_api_table.cpp)
target_include_directories(chp_engine PUBLIC ${CHP_DSP} src/engine src)
target_compile_definitions(chp_engine PUBLIC CHP_COPIES=${CHP_COPIES})
# the device build's float rules (no fused multiply-add: the same results as the FM-1 and the engine tests)
target_compile_options(chp_engine PRIVATE $<$<COMPILE_LANGUAGE:C>:-O2 -ffp-contract=off -Wno-unused-function -Wno-unused-parameter>)

# --- the plugin ------------------------------------------------------------------------------------------------------
dpf_add_plugin(CHOPPAH
    TARGETS vst3 jack
    UI_TYPE opengl
    USE_FILE_BROWSER
    FILES_DSP
        src/ChoppahPlugin.cpp
        src/Breaks.cpp
        src/Params.cpp
    FILES_UI
        src/ChoppahUI.cpp)

target_include_directories(CHOPPAH PUBLIC src ${CHP_DSP} src/engine)
target_link_libraries(CHOPPAH PUBLIC chp_engine)

# the standalone app (DPF's "jack" target: JACK when it runs, else the system's audio and MIDI): CHOPPAH(.exe) next
# to the VST3, a CHOPPAH.app on macOS
if(APPLE)
    set_target_properties(CHOPPAH-jack PROPERTIES MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "CHOPPAH" MACOSX_BUNDLE_GUI_IDENTIFIER "app.choppah.standalone"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}" MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}")
    set(CHP_SA_BREAKS $<TARGET_BUNDLE_CONTENT_DIR:CHOPPAH-jack>/Resources/breaks)
else()
    set(CHP_SA_BREAKS $<TARGET_FILE_DIR:CHOPPAH-jack>/breaks)
endif()

# --- the factory breaks into the bundle --------------------------------------------------------------------------------
if(CHP_FACTORY)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    set(CHP_FACTORY_DIR ${CMAKE_CURRENT_BINARY_DIR}/factory)
    file(GLOB_RECURSE CHP_BREAK_WAVS ${CHP_REPO}/breaks/*.wav)
    add_custom_command(
        OUTPUT ${CHP_FACTORY_DIR}/index.txt
        COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/make_factory.py ${CHP_FACTORY_DIR}
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/make_factory.py ${CHP_REPO}/tools/prep_breaks.py
                ${CHP_REPO}/breaks/breaks.txt ${CHP_BREAK_WAVS}
        COMMENT "CHOPPAH: preparing the factory breaks"
        VERBATIM)
    add_custom_target(choppah_factory DEPENDS ${CHP_FACTORY_DIR}/index.txt)
    add_dependencies(CHOPPAH-vst3 choppah_factory)
    add_custom_command(TARGET CHOPPAH-vst3 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:CHOPPAH-vst3>/../Resources/breaks
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CHP_FACTORY_DIR} $<TARGET_FILE_DIR:CHOPPAH-vst3>/../Resources/breaks
        COMMAND ${CMAKE_COMMAND} -E copy ${CHP_REPO}/breaks/README.md $<TARGET_FILE_DIR:CHOPPAH-vst3>/../Resources/breaks/BREAKS-README.md
        VERBATIM)
    add_dependencies(CHOPPAH-jack choppah_factory)
    add_custom_command(TARGET CHOPPAH-jack POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CHP_SA_BREAKS}
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CHP_FACTORY_DIR} ${CHP_SA_BREAKS}
        COMMAND ${CMAKE_COMMAND} -E copy ${CHP_REPO}/breaks/README.md ${CHP_SA_BREAKS}/BREAKS-README.md
        VERBATIM)
endif()
