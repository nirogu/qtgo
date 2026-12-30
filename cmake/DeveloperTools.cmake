# Resolve developer tools only when their targets are requested.
file(GLOB format_files CONFIGURE_DEPENDS
  src/*.cpp src/*.hpp tests/*.cpp tests/*.hpp tests/widgets/*.cpp tests/widgets/*.hpp)
add_custom_target(format
  COMMAND clang-format -i ${format_files} VERBATIM)
add_custom_target(format-check
  COMMAND clang-format --dry-run --Werror ${format_files} VERBATIM)

if(CMAKE_EXPORT_COMPILE_COMMANDS)
  set(lint_files src/main.cpp)
  if(BUILD_TESTING)
    file(GLOB test_files CONFIGURE_DEPENDS tests/*.cpp tests/widgets/*.cpp)
    list(APPEND lint_files ${test_files})
  endif()
  # Qt can supply this GCC-only flag in the compilation database.
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(tidy_args --removed-arg=-mno-direct-extern-access)
  endif()
  add_custom_target(lint
    COMMAND clang-tidy ${tidy_args} -p "${CMAKE_CURRENT_BINARY_DIR}" ${lint_files}
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    VERBATIM)
endif()
