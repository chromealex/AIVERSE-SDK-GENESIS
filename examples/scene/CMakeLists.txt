# Windowed GENESIS demo scene: planet -> terrain, grove and herd on Renderer3D.
# Standalone on purpose: the root CMakeLists builds only the headless harness and never the full engine.
#   cmake -S examples/scene -B "$BUILD_ROOT/scene" -DAIVERSE_ROOT=... && cmake --build "$BUILD_ROOT/scene" --target genesis_scene
cmake_minimum_required(VERSION 3.22)
# An Intel CMake on Apple silicon (/usr/local Homebrew) targets x86_64 by default, and the scene then runs
# under Rosetta, about 1.4x slower on the CPU: build for the machine's own CPU unless the caller chose
# architectures. Only here: the root checks keep the default, their Python parity is exact on x86_64.
if(CMAKE_HOST_APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
  execute_process(COMMAND sysctl -n hw.optional.arm64 OUTPUT_VARIABLE genesis_arm64
                  OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  if(genesis_arm64 STREQUAL "1")
    set(CMAKE_OSX_ARCHITECTURES arm64 CACHE STRING "Target architecture (Apple silicon)" FORCE)
  endif()
endif()
project(GenesisScene LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(AIVERSE_ROOT "$ENV{AIVERSE_ROOT}" CACHE PATH "Full AIVERSE checkout")
if(NOT EXISTS "${AIVERSE_ROOT}/engine/platform/Plugins.h")
  message(FATAL_ERROR "Set AIVERSE_ROOT to the pinned AIVERSE checkout")
endif()
get_filename_component(genesis "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  add_compile_options("-ffile-prefix-map=${AIVERSE_ROOT}=aiverse" "-ffile-prefix-map=${genesis}=genesis")
endif()
# Only the runtime: no tests, editor, tools, servers or templates. The engine's numeric mode
# (AIVERSE_NUMERIC_MODE, default deterministic) applies to the plugin sources below as well.
foreach(o AIVERSE_BUILD_TESTS AIVERSE_BUILD_EDITOR AIVERSE_BUILD_TOOLS AIVERSE_BUILD_SERVER
          AIVERSE_BUILD_HEADLESS AIVERSE_BUILD_CLIENT AIVERSE_BUILD_STUDIO_HTML5 AIVERSE_FETCH_TEMPLATES
          AIVERSE_BUILD_PHYSICS_DEMO AIVERSE_BUILD_PLACE_CLIENT AIVERSE_COMPILER_CACHE AIVERSE_SIM_PHYSIS)
  set(${o} OFF CACHE BOOL "" FORCE)
endforeach()
add_subdirectory(${AIVERSE_ROOT} engine)
# The plugin is compiled in as sources (same list as the root specimens targets), so its static
# AIVERSE_PLUGIN registrar is kept. Plugins.cpp comes with aiverse_runtime.
# The id of this build of the SDK (src/Build.h): only windows of the same build play together.
include("${genesis}/cmake/GenesisBuild.cmake")
genesis_build_stamp("${genesis}" "${CMAKE_CURRENT_BINARY_DIR}/genesis-build")
include_directories("${CMAKE_CURRENT_BINARY_DIR}/genesis-build")
set(plugin_src Genesis.cpp Profile.cpp Plugin.cpp Habitat.cpp Community.cpp Biosphere.cpp Fauna.cpp
    Origins.cpp Organs.cpp Movement.cpp Gait.cpp GaitReply.cpp)
list(TRANSFORM plugin_src PREPEND "${genesis}/src/")
# Android (tools/android/wild_apk.sh): only genesis_wild, as libmain.so for NativeActivity. No baker:
# the app reads creature GLBs baked on a desktop (AndroidEnv.h, Creatures.h).
if(ANDROID)
  add_library(genesis_wild SHARED WildScene.cpp ${plugin_src})
  set_target_properties(genesis_wild PROPERTIES OUTPUT_NAME main LINK_FLAGS "-u ANativeActivity_onCreate")
  target_include_directories(genesis_wild PRIVATE "${genesis}/src" "${CMAKE_CURRENT_SOURCE_DIR}" "${genesis}/examples/netplay")
  target_link_libraries(genesis_wild PRIVATE aiverse_runtime aiverse_audio)
  target_compile_definitions(genesis_wild PRIVATE "GENESIS_BAKER=\"\"")
  file(STRINGS "${AIVERSE_ROOT}/engine/render/PhysicalSky.h" genesis_sky_planet REGEX "rayleighHeight")
  if(genesis_sky_planet)
    target_compile_definitions(genesis_wild PRIVATE GENESIS_SKY_PLANET=1)
  endif()
  return()
endif()
add_executable(genesis_scene Scene.cpp ${plugin_src})
target_include_directories(genesis_scene PRIVATE "${genesis}/src" "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(genesis_scene PRIVATE aiverse_runtime aiverse_audio)
# Creature baker (Bake.h): the scene runs it as a child process per breed and caches the GLBs.
# Plain double arithmetic; no engine runtime, so the numeric mode does not apply to it.
add_executable(genesis_bake Bake.cpp "${genesis}/src/Gait.cpp" "${AIVERSE_ROOT}/engine/platform/PluginJson.cpp")
target_include_directories(genesis_bake PRIVATE "${genesis}/src" "${AIVERSE_ROOT}")
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(genesis_bake PRIVATE -ffp-contract=off)
endif()
add_dependencies(genesis_scene genesis_bake)
target_compile_definitions(genesis_scene PRIVATE "GENESIS_BAKER=\"$<TARGET_FILE:genesis_bake>\"")
# Game-scale living world with a player (src/Living.h, Crowd.h): thousands of animals, instanced.
add_executable(genesis_wild WildScene.cpp ${plugin_src})
# WildNet.h: two players over TCP (examples/netplay/Net.h).
target_include_directories(genesis_wild PRIVATE "${genesis}/src" "${CMAKE_CURRENT_SOURCE_DIR}" "${genesis}/examples/netplay")
target_link_libraries(genesis_wild PRIVATE aiverse_runtime aiverse_audio)
if(WIN32)
  target_link_libraries(genesis_wild PRIVATE ws2_32)
endif()
add_dependencies(genesis_wild genesis_bake)
target_compile_definitions(genesis_wild PRIVATE "GENESIS_BAKER=\"$<TARGET_FILE:genesis_bake>\"")
# Buildings, stones and corals made in Blender (tools/blender, Craft.h); GENESIS_KIT_DIR overrides it at run time.
target_compile_definitions(genesis_wild PRIVATE "GENESIS_KIT_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/kit\"")
# Planet-shaped physical sky (AIVERSE PR 591): radius, scale heights and dust colour of the
# planet's air when the engine's PhysicalSkySettings has them (Atmosphere.h).
file(STRINGS "${AIVERSE_ROOT}/engine/render/PhysicalSky.h" genesis_sky_planet REGEX "rayleighHeight")
if(genesis_sky_planet)
  target_compile_definitions(genesis_wild PRIVATE GENESIS_SKY_PLANET=1)
  target_compile_definitions(genesis_scene PRIVATE GENESIS_SKY_PLANET=1)
  message(STATUS "genesis: planet-shaped physical sky")
endif()
# GPU twin of the living world's crowd step (CrowdGpu.h) checked bit for bit against the CPU (exit 77: no device).
add_executable(genesis_crowd_gpu CrowdGpuCheck.cpp ${plugin_src})
target_include_directories(genesis_crowd_gpu PRIVATE "${genesis}/src" "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(genesis_crowd_gpu PRIVATE aiverse_runtime)

# Headless terrain-contact regression on real skinned GLBs.
add_executable(genesis_footing FootingCheck.cpp)
target_include_directories(genesis_footing PRIVATE "${genesis}/src" "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(genesis_footing PRIVATE aiverse_runtime)
