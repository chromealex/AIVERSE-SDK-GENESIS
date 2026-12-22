# Standalone target. Keep the GENESIS verification harness headless.
cmake_minimum_required(VERSION 3.22)
if(CMAKE_HOST_APPLE AND NOT CMAKE_OSX_ARCHITECTURES AND NOT CMAKE_TOOLCHAIN_FILE)
  execute_process(COMMAND sysctl -n hw.optional.arm64 OUTPUT_VARIABLE apple_silicon
                  OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  if(apple_silicon STREQUAL "1")
    set(CMAKE_OSX_ARCHITECTURES arm64 CACHE STRING "Target architecture" FORCE)
  endif()
endif()
project(GenesisLunarNative LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(AIVERSE_ROOT "$ENV{AIVERSE_ROOT}" CACHE PATH "Full AIVERSE checkout")
if(NOT EXISTS "${AIVERSE_ROOT}/engine/render/Renderer3D.h")
  message(FATAL_ERROR "Set AIVERSE_ROOT to the SDK's pinned engine")
endif()
get_filename_component(genesis "${CMAKE_CURRENT_SOURCE_DIR}/../../.." ABSOLUTE)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  add_compile_options("-ffile-prefix-map=${AIVERSE_ROOT}=aiverse"
                      "-ffile-prefix-map=${genesis}=genesis"
                      "-ffile-prefix-map=${CMAKE_BINARY_DIR}=build")
endif()
foreach(o AIVERSE_BUILD_TESTS AIVERSE_BUILD_EDITOR AIVERSE_BUILD_TOOLS AIVERSE_BUILD_SERVER
          AIVERSE_BUILD_HEADLESS AIVERSE_BUILD_CLIENT AIVERSE_BUILD_STUDIO_HTML5 AIVERSE_FETCH_TEMPLATES
          AIVERSE_BUILD_PHYSICS_DEMO AIVERSE_BUILD_PLACE_CLIENT AIVERSE_SIM_PHYSIS)
  set(${o} OFF CACHE BOOL "" FORCE)
endforeach()
# Compact STRATA mesh pages are zstd compressed when the cache is written.
set(AIVERSE_ZSTD_ENCODER ON CACHE BOOL "" FORCE)
add_subdirectory("${AIVERSE_ROOT}" engine)
if(EMSCRIPTEN)
  set(LUNAR_WEB_ASSETS "${CMAKE_BINARY_DIR}/../lunar-web-assets" CACHE PATH "Web GLB input directory")
  add_executable(genesis_lunar_web Web.cpp "${AIVERSE_ROOT}/engine/game/gen/GenNoise.cpp")
  set_target_properties(genesis_lunar_web PROPERTIES OUTPUT_NAME lunar SUFFIX ".js")
  target_link_libraries(genesis_lunar_web PRIVATE aiverse_runtime aiverse_strata_portable)
  get_directory_property(AIVERSE_NOTICE_OUTPUT DIRECTORY "${AIVERSE_ROOT}" DEFINITION AIVERSE_NOTICE_OUTPUT)
  aiverse_package_notices(genesis_lunar_web)
  target_link_options(genesis_lunar_web PRIVATE -g0 -sSTACK_SIZE=4MB -sINITIAL_MEMORY=96MB
    -sMEMORY_GROWTH_LINEAR_STEP=8MB)
  # Only the orbital model blocks startup. The launcher installs surface
  # files in the same VFS after the first interactive frame.
  set_property(TARGET genesis_lunar_web APPEND PROPERTY LINK_DEPENDS "${LUNAR_WEB_ASSETS}/globe.glb")
  target_link_options(genesis_lunar_web PRIVATE "-sEXPORTED_RUNTIME_METHODS=FS"
    "SHELL:--preload-file '${LUNAR_WEB_ASSETS}/globe.glb@/globe.glb'")
  return()
endif()
add_executable(genesis_lunar_native Native.cpp)
target_link_libraries(genesis_lunar_native PRIVATE aiverse_runtime)

# Continuous orbital-to-surface view uses the same captured framebuffer as V1.
add_executable(genesis_lunar_flight Flight.cpp "${AIVERSE_ROOT}/engine/game/gen/GenNoise.cpp")
target_link_libraries(genesis_lunar_flight PRIVATE aiverse_runtime)

# Offline checks reuse the flight build without starting the scene.
add_executable(genesis_lunar_hardware EXCLUDE_FROM_ALL CheckHardware.cpp "${AIVERSE_ROOT}/engine/game/gen/GenNoise.cpp")
target_link_libraries(genesis_lunar_hardware PRIVATE aiverse_runtime)
add_executable(genesis_lunar_materials EXCLUDE_FROM_ALL CheckMaterials.cpp "${AIVERSE_ROOT}/engine/game/gen/GenNoise.cpp")
target_include_directories(genesis_lunar_materials PRIVATE "${AIVERSE_ROOT}")
add_executable(genesis_lunar_charts EXCLUDE_FROM_ALL CheckCharts.cpp "${AIVERSE_ROOT}/engine/game/gen/GenNoise.cpp")
target_link_libraries(genesis_lunar_charts PRIVATE aiverse_runtime)
