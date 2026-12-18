cmake_minimum_required(VERSION 3.28)

# Use the supported configuration for compiler probes as well as the DLL.
# This also avoids launching the shared Debug PDB server during configuration.
set(CMAKE_TRY_COMPILE_CONFIGURATION Release)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/melee_splash_version.h" version_header)
foreach(part MAJOR MINOR PATCH)
    string(REGEX MATCH "#define MELEE_SPLASH_VERSION_${part} ([0-9]+)" match "${version_header}")
    set(version_${part} "${CMAKE_MATCH_1}")
endforeach()
project(d2rl_melee_splash VERSION "${version_MAJOR}.${version_MINOR}.${version_PATCH}"
    LANGUAGES CXX ASM_MASM RC)
if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Melee Splash requires Windows x64 and MSVC.")
endif()
if(NOT CMAKE_BUILD_TYPE STREQUAL "Release")
    message(FATAL_ERROR "Use the windows-x64-release preset.")
endif()

set(MELEE_SPLASH_SDK_ROOT "" CACHE PATH "PluginSDK 0.5.0 checkout (optional offline dependency)")
if(NOT MELEE_SPLASH_SDK_ROOT)
    include(FetchContent)
    FetchContent_Declare(d2rl_sdk
        URL "https://github.com/D2RLoader/PluginSDK/archive/8d6bf3633554800f0f870d9ae84fc1935ce223a3.zip"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        # Only the SDK's public headers are needed; do not build SDK examples.
        SOURCE_SUBDIR _headers_only)
    FetchContent_MakeAvailable(d2rl_sdk)
    set(MELEE_SPLASH_SDK_ROOT "${d2rl_sdk_SOURCE_DIR}")
endif()
file(READ "${MELEE_SPLASH_SDK_ROOT}/include/D2RLPlugin/version.h" sdk_version)
if(NOT sdk_version MATCHES "D2RL_SDK_VERSION[ \t]+\"0\\.5\\.0\""
        OR NOT sdk_version MATCHES "D2RL_PLUGIN_ABI_VERSION[ \t]+5([^0-9]|$)")
    message(FATAL_ERROR "Use the pinned PluginSDK 0.5.0 / ABI 5 headers.")
endif()

function(melee_splash_compile target)
    target_compile_features(${target} PRIVATE cxx_std_20)
    target_include_directories(${target} PRIVATE
        "${MELEE_SPLASH_SDK_ROOT}/include" "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_compile_definitions(${target} PRIVATE
        WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
    target_compile_options(${target} PRIVATE
        "$<$<COMPILE_LANGUAGE:CXX>:/W4;/permissive-;/EHsc;/utf-8;/O2;/Ob2>")
    set_target_properties(${target} PROPERTIES MSVC_RUNTIME_LIBRARY MultiThreaded)
    target_link_options(${target} PRIVATE /INCREMENTAL:NO /OPT:REF /OPT:ICF /Brepro)
endfunction()

add_library(d2rl-melee-splash MODULE
    src/plugin.cpp src/installer.cpp src/stat_lookup.cpp
    src/pre_conversion.asm src/plugin.rc)
set_target_properties(d2rl-melee-splash PROPERTIES PREFIX "")
melee_splash_compile(d2rl-melee-splash)

include(CTest)
if(BUILD_TESTING)
    add_executable(melee-splash-capture-tests tests/capture_tests.cpp)
    melee_splash_compile(melee-splash-capture-tests)
    add_test(NAME damage-capture COMMAND melee-splash-capture-tests)
endif()

install(TARGETS d2rl-melee-splash RUNTIME DESTINATION d2rloader/plugins
    LIBRARY DESTINATION d2rloader/plugins)
install(FILES README.md BUILD.md CHANGELOG.md LICENSE HOOK_INVENTORY.md
    THIRD_PARTY_NOTICES.md SDK-0.5.0-LICENSE
    DESTINATION d2rloader/plugins/d2rl-melee-splash)
set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_NAME d2rl-melee-splash)
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "d2rl-melee-splash-${PROJECT_VERSION}-windows-x64")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
set(CPACK_SOURCE_GENERATOR ZIP)
set(CPACK_SOURCE_PACKAGE_FILE_NAME "d2rl-melee-splash-${PROJECT_VERSION}-source")
set(CPACK_SOURCE_IGNORE_FILES "/[.]git/;/CMakeUserPresets[.]json$;/HOOK_INVENTORY_TEMPLATE[.]md$;")
include(CPack)
# The runtime ZIP is mod-relative; the source ZIP has one versioned root.
file(APPEND "${CPACK_SOURCE_OUTPUT_CONFIG_FILE}"
    "\nset(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)\n")
