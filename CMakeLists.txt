cmake_minimum_required(VERSION 3.20)
project(DefinitiveUI-SA LANGUAGES CXX)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(WARNING "DefinitiveUI-SA targets GTA SA 1.0 US (Win32 / x86). Configure with: -A Win32")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# External dependency roots (override via -D... or environment variables)
set(PLUGIN_SDK_DIR "$ENV{PLUGIN_SDK_DIR}" CACHE PATH "Path to plugin-sdk root")
set(DXSDK_DIR      "$ENV{DXSDK_DIR}"      CACHE PATH "Path to DirectX 9 SDK (June 2010) root")
set(SAFETYHOOK_DIR ""                      CACHE PATH "Path to directory containing safetyhook.hpp")
set(STB_DIR        ""                      CACHE PATH "Path to directory containing stb_image.h")

file(GLOB_RECURSE RADAR_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/radar/*.cpp"
)

file(GLOB GFX_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/*.cpp"
)

file(GLOB UTIL_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/util/*.cpp"
)

add_library(DefinitiveUI-SA SHARED
    src/Main.cpp
    src/pch.cpp
    src/config/Config.cpp
    src/core/CrashDump.cpp
    src/core/HookManager.cpp
    src/core/ModPaths.cpp
    src/game/GameState.cpp
    src/hud/TopRightHud.cpp
    ${GFX_SOURCES}
    ${RADAR_SOURCES}
    ${UTIL_SOURCES}
)

set_target_properties(DefinitiveUI-SA PROPERTIES
    OUTPUT_NAME "DefinitiveUI-SA"
    SUFFIX ".asi"
    PREFIX ""
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)

target_compile_features(DefinitiveUI-SA PRIVATE cxx_std_23)

target_precompile_headers(DefinitiveUI-SA PRIVATE src/pch.h)

target_compile_definitions(DefinitiveUI-SA PRIVATE
    WIN32
    _WINDOWS
    _USRDLL
    GTASA
    RW
    GTAGAME_NAME="San Andreas"
    GTAGAME_ABBR="SA"
    GTAGAME_ABBRLOW="sa"
    GTAGAME_PROTAGONISTNAME="CJ"
    GTAGAME_CITYNAME="San Andreas"
    _DX9_SDK_INSTALLED
    PLUGIN_SGV_10US
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

target_include_directories(DefinitiveUI-SA PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/config"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/core"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/game"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/gfx"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/hud"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/radar"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/radar/camera"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/radar/map"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/radar/map/gangzone"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/radar/render"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/radar/render/draw"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/util"
)

if(PLUGIN_SDK_DIR)
    target_include_directories(DefinitiveUI-SA PRIVATE
        "${PLUGIN_SDK_DIR}/shared"
        "${PLUGIN_SDK_DIR}/shared/game"
        "${PLUGIN_SDK_DIR}/shared/rw"
        "${PLUGIN_SDK_DIR}/plugin_sa"
        "${PLUGIN_SDK_DIR}/plugin_sa/game_sa"
        "${PLUGIN_SDK_DIR}/plugin_sa/game_sa/enums"
        "${PLUGIN_SDK_DIR}/plugin_sa/game_sa/rw"
        "${PLUGIN_SDK_DIR}/plugin_sa/game_sa/rw/skel"
        "${PLUGIN_SDK_DIR}/safetyhook"
    )
    target_link_directories(DefinitiveUI-SA PRIVATE
        "${PLUGIN_SDK_DIR}/output/lib"
    )
endif()

if(DXSDK_DIR)
    target_include_directories(DefinitiveUI-SA PRIVATE "${DXSDK_DIR}/Include")
    target_link_directories(DefinitiveUI-SA PRIVATE "${DXSDK_DIR}/Lib/x86")
endif()

if(SAFETYHOOK_DIR)
    # plugin-sdk already bundles safetyhook.hpp; only add SAFETYHOOK_DIR if you need an external copy.
    # target_include_directories(DefinitiveUI-SA PRIVATE "${SAFETYHOOK_DIR}")
    message(STATUS "Skipping external SAFETYHOOK_DIR (${SAFETYHOOK_DIR}) because plugin-sdk bundles safetyhook.hpp")
endif()

if(STB_DIR)
    target_include_directories(DefinitiveUI-SA PRIVATE "${STB_DIR}")
endif()

target_link_libraries(DefinitiveUI-SA PRIVATE
    d3d9
    d3dx9
    $<$<CONFIG:Debug>:plugin_d.lib>
    $<$<NOT:$<CONFIG:Debug>>:plugin.lib>
)
