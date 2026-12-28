if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  message(FATAL_ERROR "LLVM coverage requires Clang")
endif()
find_program(LLVM_PROFDATA llvm-profdata REQUIRED)
find_program(LLVM_COV llvm-cov REQUIRED)
set(QTGO_COVERAGE_MIN 80 CACHE STRING "Minimum percentage for each coverage metric")

file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/coverage.list" "src:${CMAKE_CURRENT_SOURCE_DIR}/src/*\n")
target_compile_options(qtgo_options INTERFACE -O0 -fprofile-instr-generate -fcoverage-mapping
  "-fprofile-list=${CMAKE_CURRENT_BINARY_DIR}/coverage.list")
target_link_options(qtgo_options INTERFACE -fprofile-instr-generate)

add_custom_target(coverage
  DEPENDS qtgo qtgo_unit qtgo_widgets qtgo_integration
  COMMAND "${CMAKE_COMMAND}"
    "-DAPP=$<TARGET_FILE:qtgo>" "-DSRC=${CMAKE_CURRENT_SOURCE_DIR}/src"
    "-DPROFDATA=${LLVM_PROFDATA}" "-DCOV=${LLVM_COV}" "-DMIN=${QTGO_COVERAGE_MIN}"
    -P "${CMAKE_CURRENT_LIST_DIR}/ReportCoverage.cmake"
  USES_TERMINAL VERBATIM)
