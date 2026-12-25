# "Terraformer", a puzzle game on the GENESIS SDK (examples/terraformer/README.md).
# Standalone on purpose: the root CMakeLists builds only the headless harness and never the full engine.
#   cmake -S examples/terraformer -B "$BUILD_ROOT/terraformer" -DAIVERSE_ROOT=... && cmake --build "$BUILD_ROOT/terraformer" --target genesis_terraformer
cmake_minimum_required(VERSION 3.22)
project(GenesisTerraformer LANGUAGES C CXX)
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
set(plugin_src Genesis.cpp Profile.cpp Plugin.cpp Habitat.cpp Community.cpp Biosphere.cpp Fauna.cpp
    Origins.cpp Organs.cpp Movement.cpp Gait.cpp GaitReply.cpp)
list(TRANSFORM plugin_src PREPEND "${genesis}/src/")
add_executable(genesis_terraformer Terraformer.cpp ${plugin_src})
target_include_directories(genesis_terraformer PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(genesis_terraformer PRIVATE aiverse_runtime)
