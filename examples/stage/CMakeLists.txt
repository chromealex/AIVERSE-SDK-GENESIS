# One model on a small canvas, drawn by AIVERSE: cards of creatures, microbes, "gravity shapes the body" (docs/stage.md).
#   examples/stage/build.sh builds it. Standalone target: the GENESIS checks stay headless.
cmake_minimum_required(VERSION 3.22)
project(GenesisStage LANGUAGES C CXX)
if(NOT EMSCRIPTEN)
  message(FATAL_ERROR "The stage is a browser target: configure it with emcmake")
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

set(packed "${CMAKE_CURRENT_SOURCE_DIR}/meshopt")   # its header comes from the engine
add_executable(genesis_stage Stage.cpp "${AIVERSE_ROOT}/engine/game/gen/GenNoise.cpp"
               "${packed}/vertexcodec.cpp" "${packed}/indexcodec.cpp" "${packed}/vertexfilter.cpp")
target_include_directories(genesis_stage PRIVATE "${AIVERSE_ROOT}/third_party/meshoptimizer/src")
set_target_properties(genesis_stage PROPERTIES OUTPUT_NAME stage-engine SUFFIX ".js")
target_link_libraries(genesis_stage PRIVATE aiverse_runtime)
get_directory_property(AIVERSE_NOTICE_OUTPUT DIRECTORY "${AIVERSE_ROOT}" DEFINITION AIVERSE_NOTICE_OUTPUT)
aiverse_package_notices(genesis_stage)
target_link_options(genesis_stage PRIVATE -g0 -sSTACK_SIZE=4MB -sINITIAL_MEMORY=64MB
  -sMEMORY_GROWTH_LINEAR_STEP=8MB -sMODULARIZE -sEXPORT_NAME=GenesisStageEngine -sENVIRONMENT=web
  "-sEXPORTED_RUNTIME_METHODS=ccall,HEAPU8,HEAPF32,UTF8ToString" "-sEXPORTED_FUNCTIONS=_main,_malloc,_free")
