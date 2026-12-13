cmake_minimum_required(VERSION 3.22)
project(GenesisChecks LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(AIVERSE_ROOT "$ENV{AIVERSE_ROOT}" CACHE PATH "Full AIVERSE checkout")
if(NOT EXISTS "${AIVERSE_ROOT}/engine/platform/Plugins.h")
  message(FATAL_ERROR "Set AIVERSE_ROOT to the pinned AIVERSE checkout")
endif()
enable_testing()
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  add_compile_options("-ffile-prefix-map=${AIVERSE_ROOT}=aiverse" "-ffile-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}=genesis")
endif()
# Compile only engine owners used by the headless harness. The actual plugin
# uses the host's engine and has no dependency on the exporter or this harness.
foreach(mode IN ITEMS 0 1)
  add_library(host${mode} STATIC
    ${AIVERSE_ROOT}/engine/core/Fixed.cpp
    ${AIVERSE_ROOT}/engine/platform/Plugins.cpp
    ${AIVERSE_ROOT}/engine/platform/PluginJson.cpp)
  target_compile_definitions(host${mode} PUBLIC AIVERSE_NUMERIC_FLOAT=${mode})
  target_include_directories(host${mode} SYSTEM PUBLIC
    ${AIVERSE_ROOT} ${AIVERSE_ROOT}/libraries/include)
endforeach()
foreach(mode IN ITEMS 0 1)
  add_executable(specimens${mode} examples/Generate.cpp src/Genesis.cpp src/Profile.cpp src/Plugin.cpp src/Habitat.cpp src/Community.cpp src/Biosphere.cpp src/Fauna.cpp src/Origins.cpp src/Organs.cpp src/Movement.cpp
    src/Coevolution.cpp src/PlanetCycle.cpp src/Alternatives.cpp src/Emergence.cpp
    src/Solvents.cpp src/Redox.cpp src/Biochemistry.cpp src/Intelligence.cpp src/Learning.cpp src/EarthReply.cpp src/Elements.cpp src/Minerals.cpp src/Cofactors.cpp src/Chemistry.cpp
    src/OxygenSinks.cpp src/Geochemistry.cpp src/ElementCycle.cpp)
  target_include_directories(specimens${mode} PRIVATE src)
  target_link_libraries(specimens${mode} PRIVATE host${mode})
endforeach()
add_executable(pack tests/Package.cpp ${AIVERSE_ROOT}/tools/aiversebuild/Plugins.cpp)
target_link_libraries(pack PRIVATE host0)
set(project_dir "${CMAKE_BINARY_DIR}/consumer")
set(stage "${CMAKE_BINARY_DIR}/distribution")
set(staged_src "${CMAKE_BINARY_DIR}/package/macos/plugins/genesis/src")
set(files Genesis.cpp Profile.cpp Plugin.cpp Genesis.h Habitat.cpp Habitat.h Community.cpp Community.h Biosphere.cpp Biosphere.h Fauna.cpp Fauna.h Origins.cpp Origins.h
    Organs.cpp Organs.h Movement.cpp Movement.h Physiology.h
    Epoch.h Coevolution.cpp Coevolution.h PlanetCycle.cpp PlanetCycle.h Alternatives.cpp Alternatives.h Emergence.cpp Emergence.h
    Solvents.cpp Solvents.h Redox.cpp Redox.h Biochemistry.cpp Biochemistry.h Intelligence.cpp Intelligence.h Learning.cpp EarthReply.cpp Elements.cpp Elements.h ElementData.h ElementProperties.h
    Minerals.cpp Minerals.h Cofactors.cpp Cofactors.h Chemistry.cpp Ionization.h Equilibrium.h SpeciationData.h
    OxygenSinks.cpp OxygenSinks.h Geochemistry.cpp Geochemistry.h ElementCycle.cpp ElementCycle.h
    Interior.h Stellar.h Glaciation.h Disturbances.h Crises.h PlanetHistory.h Continents.h EventClock.h RegionalClimate.h Atmosphere.h Ocean.h
    Isolation.h SpatialChemistry.h Oxygenation.h Multicellularity.h Inheritance.h Organization.h FoodWeb.h
    Biomass.h Respiration.h VolcanicFlux.h
    Hydrothermal.h Membranes.h OceanOxygen.h NutrientCycles.h Replicators.h
    EarthProcesses.h ProcessClock.h Carbonate.h ChemicalWork.h
    MarineLedger.h MarineCarbonate.h AirSeaCarbon.h SourceBank.h
    ScienceReply.h AtmosphericColumn.h MarineAlkalinity.h SeasonalClimate.h Radiation.h Seawater.h ZonalHeat.h Refugia.h)
list(APPEND files
    Core20Activity.h Core20Ancestry.h Core20Atmosphere.h Core20Bridge.h
    Core20Checkpoint.h Core20Chemistry.h Core20Compute.h Core20Coupling.h
    Core20Evidence.h Core20Flows.h Core20Forcing.h Core20Inheritance.h
    Core20Integration.h Core20Interior.h Core20Ledger.h Core20Maintenance.h
    Core20Metrics.h Core20Ocean.h Core20Population.h Core20Report.h
    Core20Selection.h Core20Transport.h Core20Types.h)
list(APPEND files atmospheric/ColumnTypes.h atmospheric/Longwave.h atmospheric/Shortwave.h atmospheric/Column.h)
list(APPEND files
    Core21Allocation.h Core21Ancestry.h Core21Bounds.h Core21Bridge.h
    Core21Checkpoint.h Core21Climate.h Core21Cost.h Core21Damage.h
    Core21Demand.h Core21Environment.h Core21Forcing.h Core21Inheritance.h
    Core21Integration.h Core21Ledger.h Core21Lifecycle.h Core21Maintenance.h
    Core21Metabolism.h Core21Patches.h Core21Report.h Core21Reproduction.h
    Core21Selection.h Core21Survival.h Core21Transport.h Core21Turnover.h
    Core21Types.h)
set(staged_files ${files})
list(TRANSFORM staged_files PREPEND "${staged_src}/")
list(TRANSFORM files PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/src/")
set(package_stamp "${CMAKE_BINARY_DIR}/packaged.stamp")
set(mirror "${CMAKE_CURRENT_SOURCE_DIR}/research/core20-integration/Mirror.cmake")
add_custom_command(OUTPUT "${package_stamp}" BYPRODUCTS ${staged_files}
  COMMAND ${CMAKE_COMMAND} -E make_directory "${project_dir}/plugins/genesis"
  COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/src" "${project_dir}/plugins/genesis/src"
  COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/plugin.json" "${project_dir}/plugins/genesis"
  COMMAND pack "${AIVERSE_ROOT}" "${project_dir}" "${stage}"
  COMMAND ${CMAKE_COMMAND} "-DFROM=${stage}/macos/plugins/genesis/src" "-DTO=${staged_src}" -P "${mirror}"
  COMMAND ${CMAKE_COMMAND} -E touch "${package_stamp}"
  DEPENDS pack ${files} plugin.json "${mirror}" VERBATIM)
add_custom_target(package_genesis DEPENDS "${package_stamp}")
foreach(mode IN ITEMS 0 1)
  add_library(genesis_package${mode} OBJECT ${staged_files})
  add_dependencies(genesis_package${mode} package_genesis)
  target_include_directories(genesis_package${mode} PUBLIC "${staged_src}")
  target_link_libraries(genesis_package${mode} PUBLIC host${mode})
  add_executable(check${mode} tests/Check.cpp)
  target_link_libraries(check${mode} PRIVATE genesis_package${mode})
  add_test(NAME plugin_${mode} COMMAND check${mode})
  add_executable(core20_${mode} research/core20-integration/driver.cpp)
  target_link_libraries(core20_${mode} PRIVATE genesis_package${mode})
  add_executable(boundaries_${mode} research/core20-integration/boundaries.cpp)
  target_link_libraries(boundaries_${mode} PRIVATE genesis_package${mode})
  add_executable(core21_${mode} research/core21-integration/driver.cpp)
  target_link_libraries(core21_${mode} PRIVATE genesis_package${mode})
  add_test(NAME core21_${mode} COMMAND core21_${mode})
  add_dependencies(check${mode} core21_${mode} core20_${mode} boundaries_${mode})
  add_test(NAME boundaries_${mode} COMMAND boundaries_${mode})
  # Relink test hosts when package metadata changes, even for header-only additions.
  set_property(TARGET check${mode} core21_${mode} core20_${mode} boundaries_${mode} APPEND PROPERTY
      LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt" "${CMAKE_CURRENT_SOURCE_DIR}/plugin.json")
  add_test(NAME core20_${mode} COMMAND core20_${mode})
endforeach()
