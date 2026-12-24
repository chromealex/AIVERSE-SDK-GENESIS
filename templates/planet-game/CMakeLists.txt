# Planet Safari, the GENESIS game template (README.md). Copy this folder out of the SDK to start your own
# game; it finds GENESIS in plugins/genesis (your copy) or, inside the SDK checkout, two levels up.
#   cmake -S . -B build -DAIVERSE_ROOT=<engine checkout> -DCMAKE_BUILD_TYPE=Release && cmake --build build --target planet_game
cmake_minimum_required(VERSION 3.22)
# An Intel CMake on Apple silicon (/usr/local Homebrew) targets x86_64 by default, and the game then runs
# under Rosetta: build for the machine's own CPU unless the caller chose architectures.
if(CMAKE_HOST_APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
  execute_process(COMMAND sysctl -n hw.optional.arm64 OUTPUT_VARIABLE arm64_cpu
                  OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  if(arm64_cpu STREQUAL "1")
    set(CMAKE_OSX_ARCHITECTURES arm64 CACHE STRING "Target architecture (Apple silicon)" FORCE)
  endif()
endif()
project(PlanetGame LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(AIVERSE_ROOT "$ENV{AIVERSE_ROOT}" CACHE PATH "AIVERSE checkout at the revision pinned in GENESIS AGENTS.md")
if(NOT EXISTS "${AIVERSE_ROOT}/engine/platform/Plugins.h")
  message(FATAL_ERROR "Set AIVERSE_ROOT to the AIVERSE checkout (git clone https://github.com/chromealex/AIVERSE)")
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/plugins/genesis/plugin.json")
  set(default_genesis "${CMAKE_CURRENT_SOURCE_DIR}/plugins/genesis")
else()
  get_filename_component(default_genesis "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
endif()
set(GENESIS_DIR "${default_genesis}" CACHE PATH "GENESIS SDK checkout")
if(NOT EXISTS "${GENESIS_DIR}/src/Kit.h")
  message(FATAL_ERROR "GENESIS not found: git clone https://github.com/chromealex/AIVERSE-SDK-GENESIS plugins/genesis")
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  add_compile_options("-ffile-prefix-map=${AIVERSE_ROOT}=aiverse" "-ffile-prefix-map=${GENESIS_DIR}=genesis")
endif()
# The engine runtime only: no editor, tools, servers or tests (about 7 minutes on 4 cores, once).
# Its numeric mode (AIVERSE_NUMERIC_FLOAT, default deterministic) applies to the plugin sources too.
foreach(o AIVERSE_BUILD_TESTS AIVERSE_BUILD_EDITOR AIVERSE_BUILD_TOOLS AIVERSE_BUILD_SERVER
          AIVERSE_BUILD_HEADLESS AIVERSE_BUILD_CLIENT AIVERSE_BUILD_STUDIO_HTML5 AIVERSE_FETCH_TEMPLATES
          AIVERSE_BUILD_PHYSICS_DEMO AIVERSE_BUILD_PLACE_CLIENT AIVERSE_COMPILER_CACHE AIVERSE_SIM_PHYSIS)
  set(${o} OFF CACHE BOOL "" FORCE)
endforeach()
add_subdirectory(${AIVERSE_ROOT} engine)
# The plugin is compiled in as sources (plugin.json "cpp": src/*.cpp), so its AIVERSE_PLUGIN registrar is kept.
# Its headers (src/Kit.h, Living.h, Morph*.h, ...) are the C++ side of the SDK.
file(GLOB genesis_sources CONFIGURE_DEPENDS "${GENESIS_DIR}/src/*.cpp")
# The id of this build of the SDK (src/Build.h): it is written into saves and network tickets.
if(EXISTS "${GENESIS_DIR}/cmake/GenesisBuild.cmake")
  include("${GENESIS_DIR}/cmake/GenesisBuild.cmake")
  genesis_build_stamp("${GENESIS_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/genesis-build")
  include_directories("${CMAKE_CURRENT_BINARY_DIR}/genesis-build")
endif()
add_executable(planet_game Game.cpp ${genesis_sources})
# examples/scene: Atmosphere.h only (the planet's air as PRISMA's physical sky and light).
target_include_directories(planet_game PRIVATE "${GENESIS_DIR}/src" "${GENESIS_DIR}/examples/scene")
target_compile_definitions(planet_game PRIVATE GENESIS_SKY_PLANET=1)
target_link_libraries(planet_game PRIVATE aiverse_runtime)
