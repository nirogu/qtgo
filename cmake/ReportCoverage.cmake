cmake_minimum_required(VERSION 3.20)
if(NOT MIN MATCHES "^[0-9]+([.][0-9]+)?$" OR MIN GREATER 100)
  message(FATAL_ERROR "QTGO_COVERAGE_MIN must be between 0 and 100")
endif()

set(profiles "${CMAKE_CURRENT_BINARY_DIR}/profiles")
file(GLOB stale "${profiles}/*.profraw")
if(stale)
  file(REMOVE ${stale})
endif()
file(MAKE_DIRECTORY "${profiles}")
set(ENV{LLVM_PROFILE_FILE} "${profiles}/%p-%m.profraw")
execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure --no-tests=error
  COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${PROFDATA}" merge -sparse "${profiles}" -o coverage.profdata
  COMMAND_ERROR_IS_FATAL ANY)

# Use the application's mapping so untested startup code counts toward totals.
set(inputs "${APP}" -instr-profile=coverage.profdata -sources "${SRC}")
execute_process(COMMAND "${COV}" report ${inputs}
  OUTPUT_FILE summary.txt COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${COV}" show -format=html -show-branches=count ${inputs}
  OUTPUT_FILE coverage.html COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${COV}" export -summary-only ${inputs}
  OUTPUT_FILE summary.json COMMAND_ERROR_IS_FATAL ANY)

file(READ summary.txt report)
message("${report}")
file(READ summary.json json)
foreach(metric lines branches functions regions)
  string(JSON percent GET "${json}" data 0 totals ${metric} percent)
  if(NOT percent MATCHES "^[0-9]+([.][0-9]+)?$" OR percent LESS MIN)
    message(SEND_ERROR "${metric} coverage ${percent}% fails the ${MIN}% minimum")
  endif()
endforeach()
