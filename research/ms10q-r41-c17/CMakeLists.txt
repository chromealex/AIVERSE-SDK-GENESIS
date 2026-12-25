cmake_minimum_required(VERSION 3.22)
project(R41Qualification NONE)
enable_testing()
foreach(mode IN ITEMS 0 1)
  add_test(NAME r41_replay_${mode} COMMAND "${CMAKE_COMMAND}" -E compare_files
    "${STAGE}/r41/six-${mode}-1.json" "${STAGE}/r41/six-${mode}-2.json")
endforeach()
add_test(NAME r41_paired_acceptance COMMAND "${PY}" -B "${CMAKE_CURRENT_SOURCE_DIR}/score.py" "${STAGE}")
