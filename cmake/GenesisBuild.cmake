# Stamps a build with a hash of the SDK sources (src/Build.h): multiplayer peers and saves use it to
# tell builds apart. Call genesis_build_stamp(<GENESIS folder> <output folder>) and add the output
# folder to the include path of whatever includes GENESIS headers. An edit in src/ runs CMake again.
function(genesis_build_stamp root out)
  if(CMAKE_SCRIPT_MODE_FILE)   # cmake -P: a package is stamped once
    set(watch "")
  else()
    set(watch CONFIGURE_DEPENDS)
  endif()
  file(GLOB sources ${watch} "${root}/src/*.h" "${root}/src/*.cpp")
  # Not in the light package (tools/package): only the site uses them. The id must be the same with and without.
  list(FILTER sources EXCLUDE REGEX "/(GenesisBuild|Pandora|FilmBeasts)\\.h$")
  list(SORT sources)
  set(all "")
  foreach(f IN LISTS sources)
    file(READ "${f}" text)
    string(REPLACE "\r\n" "\n" text "${text}")
    string(SHA256 raw "${text}")
    get_filename_component(name "${f}" NAME)
    string(APPEND all "${name} ${raw}\n")
  endforeach()
  if(watch)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${sources})
  endif()
  string(SHA256 id "${all}")
  string(SUBSTRING "${id}" 0 12 id)
  file(CONFIGURE OUTPUT "${out}/GenesisBuild.h" CONTENT "#pragma once\n#define GENESIS_BUILD \"${id}\"\n" @ONLY)
  message(STATUS "GENESIS build ${id}")
endfunction()
