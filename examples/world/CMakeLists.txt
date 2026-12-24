# The shared viewer of worlds on AIVERSE for the browser. Standalone target: the GENESIS checks stay headless.
#   examples/world/build.sh builds it; docs/world-viewer.md tells what is inside.
cmake_minimum_required(VERSION 3.22)
project(GenesisWorld LANGUAGES C CXX)
if(NOT EMSCRIPTEN)
  message(FATAL_ERROR "The world viewer is a browser target: configure it with emcmake")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(AIVERSE_ROOT "$ENV{AIVERSE_ROOT}" CACHE PATH "AIVERSE checkout at the commit pinned in AGENTS.md")
if(NOT EXISTS "${AIVERSE_ROOT}/engine/render/Renderer3D.h")
  message(FATAL_ERROR "Set AIVERSE_ROOT to the pinned engine")
endif()
get_filename_component(genesis "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
add_compile_options("-ffile-prefix-map=${AIVERSE_ROOT}=aiverse" "-ffile-prefix-map=${genesis}=genesis"
                    "-ffile-prefix-map=${CMAKE_BINARY_DIR}=build")
foreach(o AIVERSE_BUILD_TESTS AIVERSE_BUILD_EDITOR AIVERSE_BUILD_TOOLS AIVERSE_BUILD_SERVER
          AIVERSE_BUILD_HEADLESS AIVERSE_BUILD_CLIENT AIVERSE_BUILD_STUDIO_HTML5 AIVERSE_FETCH_TEMPLATES
          AIVERSE_BUILD_PHYSICS_DEMO AIVERSE_BUILD_PLACE_CLIENT AIVERSE_SIM_PHYSIS)
  set(${o} OFF CACHE BOOL "" FORCE)
endforeach()
add_subdirectory("${AIVERSE_ROOT}" engine)

add_executable(genesis_world World.cpp Craft.cpp Light.cpp "${AIVERSE_ROOT}/engine/game/gen/GenNoise.cpp")
set_target_properties(genesis_world PROPERTIES OUTPUT_NAME engine SUFFIX ".js")
target_link_libraries(genesis_world PRIVATE aiverse_runtime)
get_directory_property(AIVERSE_NOTICE_OUTPUT DIRECTORY "${AIVERSE_ROOT}" DEFINITION AIVERSE_NOTICE_OUTPUT)
aiverse_package_notices(genesis_world)
option(GENESIS_NO_STATION "Leave the Death Star out (the Mac application)" OFF)
if(GENESIS_NO_STATION)
  target_compile_definitions(genesis_world PRIVATE GENESIS_NO_STATION)
endif()
option(GENESIS_NAMES "Keep the names of functions, for a profile" OFF)
target_link_options(genesis_world PRIVATE $<IF:$<BOOL:${GENESIS_NAMES}>,--profiling-funcs,-g0> -sSTACK_SIZE=4MB -sINITIAL_MEMORY=96MB
  -sMEMORY_GROWTH_LINEAR_STEP=8MB "-sEXPORTED_RUNTIME_METHODS=FS,HEAPU8,HEAP32,HEAPF32,HEAPF64,UTF8ToString" "-sEXPORTED_FUNCTIONS=_main,_malloc,_free")

# Pictures of planets for the catalogue: the engine's RHI alone, so it links the archive and takes only what it needs.
add_executable(genesis_pictures Pictures.cpp)
set_target_properties(genesis_pictures PROPERTIES OUTPUT_NAME pictures SUFFIX ".js")
target_link_libraries(genesis_pictures PRIVATE aiverse_client_runtime)
aiverse_package_notices(genesis_pictures)
target_link_options(genesis_pictures PRIVATE -g0 -sMODULARIZE -sEXPORT_NAME=GenesisPictures
  "-sEXPORTED_RUNTIME_METHODS=HEAPF32,stringToNewUTF8" "-sEXPORTED_FUNCTIONS=_main,_malloc,_free")
