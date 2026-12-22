# A small stand for the layer of spacecraft: one body, one craft, no ground engine. docs/craft.md, "На AIVERSE".
cmake_minimum_required(VERSION 3.22)
project(GenesisCraftStand LANGUAGES C CXX)
if(NOT EMSCRIPTEN)
  message(FATAL_ERROR "The stand is a browser target: configure it with emcmake")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(AIVERSE_ROOT "$ENV{AIVERSE_ROOT}" CACHE PATH "AIVERSE checkout at the commit pinned in AGENTS.md")
if(NOT EXISTS "${AIVERSE_ROOT}/engine/render/Renderer3D.h")
  message(FATAL_ERROR "Set AIVERSE_ROOT to the pinned engine")
endif()
foreach(o AIVERSE_BUILD_TESTS AIVERSE_BUILD_EDITOR AIVERSE_BUILD_TOOLS AIVERSE_BUILD_SERVER
          AIVERSE_BUILD_HEADLESS AIVERSE_BUILD_CLIENT AIVERSE_BUILD_STUDIO_HTML5 AIVERSE_FETCH_TEMPLATES
          AIVERSE_BUILD_PHYSICS_DEMO AIVERSE_BUILD_PLACE_CLIENT AIVERSE_SIM_PHYSIS AIVERSE_WEB_OPTIMIZE_SIZE)
  set(${o} OFF CACHE BOOL "" FORCE)
endforeach()
add_subdirectory("${AIVERSE_ROOT}" engine)
add_executable(genesis_craft_stand Stand.cpp ../Craft.cpp "${AIVERSE_ROOT}/engine/game/gen/GenNoise.cpp")
set_target_properties(genesis_craft_stand PROPERTIES OUTPUT_NAME stand SUFFIX ".js")
target_link_libraries(genesis_craft_stand PRIVATE aiverse_runtime)
target_link_options(genesis_craft_stand PRIVATE -g0 -sSTACK_SIZE=4MB -sINITIAL_MEMORY=96MB
  "-sEXPORTED_RUNTIME_METHODS=FS,HEAPU8,HEAPF32,HEAPF64,UTF8ToString,stringToNewUTF8")
