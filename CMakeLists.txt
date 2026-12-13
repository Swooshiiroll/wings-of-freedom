cmake_minimum_required(VERSION 3.28)

# The version line is read and written by tools/dev.sh (stack_get_version / stack_set_version):
# keep "project(wings_of_freedom VERSION x.y.z" on one line.
project(wings_of_freedom VERSION 0.1.0
  DESCRIPTION "A pixel-art isometric air-combat game"
  LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# No C++20 modules here: skip CMake's per-file module scan (faster builds, and ccache can cache
# the compiles; it can't with the scan on).
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
# Static MSVC runtime: the exe runs without the player installing the VC++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(WOF_BUILD_GAME "Build the SDL3 game executable (tests only need the core and network libraries)" ON)
option(WOF_WERROR "Treat compiler warnings in this project's code as errors" OFF)

include(CTest)
include(FetchContent)

# Warning flags for this project's own targets (never applied to SDL or doctest).
add_library(wof_warnings INTERFACE)
if(MSVC)
  target_compile_options(wof_warnings INTERFACE /W4 /permissive- /utf-8
    $<$<BOOL:${WOF_WERROR}>:/WX>)
else()
  target_compile_options(wof_warnings INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion
    $<$<BOOL:${WOF_WERROR}>:-Werror>)
endif()

# --- Dependencies: pinned release archives, verified by SHA256 -----------------------------------
if(WOF_BUILD_GAME)
  set(SDL_SHARED OFF CACHE BOOL "" FORCE)
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
  set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
  set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(SDL3
    URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.18/SDL3-3.4.18.tar.gz
    URL_HASH SHA256=9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    EXCLUDE_FROM_ALL)
  FetchContent_MakeAvailable(SDL3)
endif()

# Multiplayer's network (design/multiplayer.md): ENet's UDP transport and Monocypher's signatures,
# built here as plain static libraries from their sources (SOURCE_SUBDIR points nowhere, so their
# own build files are skipped). Outside the game's guard: the unit tests cover src/net.
FetchContent_Declare(enet
  URL https://github.com/lsalzman/enet/archive/refs/tags/v1.3.18.tar.gz
  URL_HASH SHA256=28603c895f9ed24a846478180ee72c7376b39b4bb1287b73877e5eae7d96b0dd
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  SOURCE_SUBDIR none)
FetchContent_Declare(monocypher
  URL https://github.com/LoupVaillant/Monocypher/archive/refs/tags/4.0.2.tar.gz
  URL_HASH SHA256=bc1ca30b1b2654e4e7daf2492c0d204200e55137f23fda6b7142fd7d523bd6b4
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  SOURCE_SUBDIR none)
FetchContent_MakeAvailable(enet monocypher)

add_library(enet STATIC
  ${enet_SOURCE_DIR}/callbacks.c ${enet_SOURCE_DIR}/compress.c ${enet_SOURCE_DIR}/host.c
  ${enet_SOURCE_DIR}/list.c ${enet_SOURCE_DIR}/packet.c ${enet_SOURCE_DIR}/peer.c
  ${enet_SOURCE_DIR}/protocol.c ${enet_SOURCE_DIR}/unix.c ${enet_SOURCE_DIR}/win32.c)
target_include_directories(enet SYSTEM PUBLIC ${enet_SOURCE_DIR}/include)
if(WIN32)
  target_compile_definitions(enet PRIVATE _WINSOCK_DEPRECATED_NO_WARNINGS _CRT_SECURE_NO_WARNINGS)
  # Its headers pull in windows.h: no min/max macros, and only what sockets need.
  target_compile_definitions(enet PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN)
  target_link_libraries(enet PUBLIC ws2_32 winmm)
else()
  # What ENet's own configure would find on Linux.
  target_compile_definitions(enet PRIVATE HAS_FCNTL=1 HAS_POLL=1 HAS_GETADDRINFO=1
    HAS_GETNAMEINFO=1 HAS_GETHOSTBYNAME_R=1 HAS_GETHOSTBYADDR_R=1 HAS_INET_PTON=1
    HAS_INET_NTOP=1 HAS_MSGHDR_FLAGS=1 HAS_SOCKLEN_T=1)
endif()

add_library(monocypher STATIC ${monocypher_SOURCE_DIR}/src/monocypher.c)
target_include_directories(monocypher SYSTEM PUBLIC ${monocypher_SOURCE_DIR}/src)

if(BUILD_TESTING)
  set(DOCTEST_WITH_TESTS OFF CACHE BOOL "" FORCE)
  set(DOCTEST_NO_INSTALL ON CACHE BOOL "" FORCE)
  FetchContent_Declare(doctest
    URL https://github.com/doctest/doctest/releases/download/v2.5.3/doctest-v2.5.3.tar.gz
    URL_HASH SHA256=eb4a39729d091e43d4d593888bf4d145ee9a0f0e13f7404484b6f2fb60d5d50f
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    EXCLUDE_FROM_ALL)
  FetchContent_MakeAvailable(doctest)
endif()

# --- Project -------------------------------------------------------------------------------------
add_subdirectory(src/core)
add_subdirectory(src/net)
if(WOF_BUILD_GAME)
  add_subdirectory(src/game)
  add_subdirectory(src/launcher)
endif()
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
