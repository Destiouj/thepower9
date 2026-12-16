cmake_minimum_required(VERSION 3.16)
project(ThePower9 C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

if(CMAKE_SYSTEM_NAME MATCHES "Retro")
    set(PWR9_MACOS9 ON)
    set(AURA_MACOS9 ON)
    set(AURA_UA_KIND 0)
else()
    set(PWR9_MACOS9 OFF)
    set(AURA_MACOS9 OFF)
    set(AURA_UA_KIND 2)
endif()

file(GLOB AURA_ENGINE_SOURCES CONFIGURE_DEPENDS
    src/core/*.c
    src/url/*.c
    src/codec/*.c
    src/net/*.c)
add_library(aura_engine STATIC ${AURA_ENGINE_SOURCES})
target_include_directories(aura_engine PUBLIC src)
target_compile_definitions(aura_engine PUBLIC AU_UA_KIND=${AURA_UA_KIND})
set_property(SOURCE ${AURA_ENGINE_SOURCES} APPEND PROPERTY COMPILE_DEFINITIONS AU_HEAP_ZONE=1)

include(third_party/mbedtls.cmake)
include(third_party/bzip2.cmake)

file(GLOB TPT_ELEMENT_SOURCES CONFIGURE_DEPENDS src/elements/*.c)
set(TPT_CORE_SOURCES
    src/air.c
    src/BSON.c
    src/cJSON.c
    src/console.c
    src/elementdata.c
    src/graphics.c
    src/gravity.c
    src/interface.c
    src/md5.c
    src/misc.c
    src/powder.c
    src/save.c
    src/platform/macos9/mac9_sdl.c
    src/platform/macos9/http_mac.c
    ${TPT_ELEMENT_SOURCES}
)

add_library(tpt_core STATIC ${TPT_CORE_SOURCES})
target_include_directories(tpt_core PUBLIC
    ${CMAKE_SOURCE_DIR}/includes
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/platform/macos9
)
target_compile_definitions(tpt_core PUBLIC NO_PTHREAD=1 USE_STDINT=1)
if(PWR9_MACOS9)
    target_compile_options(tpt_core PRIVATE -O3 -ffast-math -fno-math-errno -fomit-frame-pointer -mtune=750 -w -fcommon -Wno-implicit-function-declaration -Wno-int-conversion -Wno-incompatible-pointer-types)
else()
    target_compile_options(tpt_core PRIVATE -O2 -w -fcommon -Wno-implicit-function-declaration -Wno-int-conversion -Wno-incompatible-pointer-types)
endif()
target_link_libraries(tpt_core PUBLIC aura_engine tpt_bzip2 m)

if(PWR9_MACOS9)
    file(STRINGS ${CMAKE_SOURCE_DIR}/src/platform/macos9/version.h pwr9_ver_line REGEX "^#define PWR9_VERSION ")
    string(REGEX REPLACE "^#define PWR9_VERSION \"([^\"]*)\".*$" "\\1" PWR9_VERSION_HDR "${pwr9_ver_line}")
    set(PWR9_VERSION "${PWR9_VERSION_HDR}" CACHE STRING "Build version")
    if(NOT PWR9_VERSION MATCHES "^([0-9]+)\\.([0-9]+)\\.([0-9]+)$")
        message(FATAL_ERROR "PWR9_VERSION \"${PWR9_VERSION}\" is not MAJOR.MINOR.FIX")
    endif()
    set(PWR9_VERS_MAJOR ${CMAKE_MATCH_1})
    set(p_minor ${CMAKE_MATCH_2})
    set(p_fix ${CMAKE_MATCH_3})
    if(p_minor GREATER 9)
        set(p_minor 9)
        set(p_fix 9)
    elseif(p_fix GREATER 9)
        set(p_fix 9)
    endif()
    set(PWR9_VERS_MINOR ${p_minor}${p_fix})
    if(PWR9_VERS_MAJOR LESS 10)
        set(PWR9_VERS_MAJOR 0${PWR9_VERS_MAJOR})
    endif()
    if(PWR9_VERSION MATCHES "^0\\.")
        set(PWR9_VERS_STAGE development)
    else()
        set(PWR9_VERS_STAGE release)
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/platform/macos9/version.h)
    configure_file(src/platform/macos9/thepower9_vers.r.in ${CMAKE_CURRENT_BINARY_DIR}/thepower9_vers.r @ONLY)

    target_compile_definitions(tpt_core PUBLIC MACOS9=1 AU_HEAP_ZONE=1)
    set_source_files_properties(${CMAKE_SOURCE_DIR}/src/platform/macos9/mac9_sdl.c PROPERTIES
        OBJECT_DEPENDS ${CMAKE_SOURCE_DIR}/assets/aura-roots.bin)

    add_library(pwr9_fastmem OBJECT src/platform/macos9/fastmem.c)
    target_compile_options(pwr9_fastmem PRIVATE -O2 -fno-builtin -fno-tree-loop-distribute-patterns)

    add_application(ThePower9
        src/main.c
        src/platform/macos9/updater_parse.c
        src/platform/macos9/updater_mac.c
        src/platform/macos9/net_ot.c
        src/platform/macos9/entropy.c
        src/platform/macos9/clock_mac.c
        src/platform/macos9/thepower9.r
        ${CMAKE_CURRENT_BINARY_DIR}/thepower9_vers.r
        CREATOR PWR9)
    target_sources(ThePower9 PRIVATE $<TARGET_OBJECTS:pwr9_fastmem>)
    target_compile_definitions(ThePower9 PRIVATE MACOS9=1 NO_PTHREAD=1 AU_HEAP_ZONE=1)
    target_compile_options(ThePower9 PRIVATE -O3 -ffast-math -fno-math-errno -fomit-frame-pointer -mtune=750 -w -fcommon -Wno-implicit-function-declaration -Wno-int-conversion -Wno-incompatible-pointer-types)
    target_link_libraries(ThePower9 tpt_core aura_engine AppearanceLib OpenTransportLib OpenTptInternetLib m)
else()
    add_executable(test_power9
        tests/test_power9.c
        src/platform/macos9/updater_parse.c)
    target_link_libraries(test_power9 tpt_core aura_engine)
endif()
