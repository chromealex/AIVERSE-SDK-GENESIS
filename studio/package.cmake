# Stages an installable GENESIS Studio plugin for one host target:
#   cmake -DMANIFEST=studio/plugin.json -DMODULE=<built module> -DTARGET=linux-x86_64 -DOUT=<dir> -P studio/package.cmake
# Writes <OUT>/genesis/plugin.json (only TARGET in entry.native, the real
# SHA-256 in files) and the module next to it. Copy <OUT>/genesis to the
# Studio plugin folder or zip it for the AIVERSE-PACKAGES catalog.
foreach(var MANIFEST MODULE TARGET OUT)
  if(NOT DEFINED ${var})
    message(FATAL_ERROR "Set -D${var}")
  endif()
endforeach()
file(READ "${MANIFEST}" manifest)
string(JSON file ERROR_VARIABLE missing GET "${manifest}" entry native "${TARGET}")
if(missing)
  message(FATAL_ERROR "studio/plugin.json has no native module for ${TARGET}")
endif()
file(SHA256 "${MODULE}" digest)
string(JSON native SET "{}" "${TARGET}" "\"${file}\"")
string(JSON files SET "{}" "${file}" "\"${digest}\"")
string(JSON manifest SET "${manifest}" entry native "${native}")
string(JSON manifest SET "${manifest}" files "${files}")
set(dir "${OUT}/genesis")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")
file(WRITE "${dir}/plugin.json" "${manifest}\n")
file(COPY_FILE "${MODULE}" "${dir}/${file}")
message(STATUS "GENESIS Studio plugin for ${TARGET}: ${dir}")
