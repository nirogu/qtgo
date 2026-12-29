cmake_minimum_required(VERSION 3.20)
project(QtGo VERSION 1.2 LANGUAGES CXX)

include(CTest)
include(GNUInstallDirs)
find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets)

option(QTGO_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(QTGO_ENABLE_SANITIZERS "Enable AddressSanitizer and UBSan" OFF)
option(QTGO_ENABLE_COVERAGE "Measure application coverage with LLVM" OFF)
option(QTGO_REQUIRE_GNUGO "Require GNU Go for integration tests" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
add_library(qtgo_options INTERFACE)
target_compile_definitions(qtgo_options INTERFACE QTGO_VERSION="${PROJECT_VERSION}")
if(MSVC)
  target_compile_options(qtgo_options INTERFACE /W4 $<$<BOOL:${QTGO_WARNINGS_AS_ERRORS}>:/WX>)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(qtgo_options INTERFACE -Wall -Wextra -Wpedantic
    $<$<BOOL:${QTGO_WARNINGS_AS_ERRORS}>:-Werror>)
endif()

if(QTGO_ENABLE_SANITIZERS)
  if(MSVC OR NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    message(FATAL_ERROR "Sanitizers require GCC or Clang")
  endif()
  target_compile_options(qtgo_options INTERFACE -O1 -fsanitize=address,undefined
    -fno-sanitize-recover=all -fno-omit-frame-pointer)
  target_link_options(qtgo_options INTERFACE -fsanitize=address,undefined)
endif()

add_executable(qtgo
  src/main.cpp
  src/about_dialog.hpp
  src/board.hpp
  src/game_record.hpp
  src/game_types.hpp
  src/go.hpp
  src/gomoku.hpp
  src/gomoku_ai.hpp
  src/gomoku_game.hpp
  src/gtp.hpp
  src/history_dialog.hpp
  src/mainwindow.hpp
  src/newgame.hpp
  src/preferences.hpp
  src/saved_game.hpp
  src/settings.hpp
  src/sgf_dialog.hpp
  src/shortcuts.hpp
)
target_link_libraries(qtgo PRIVATE Qt6::Widgets qtgo_options)
qt_add_resources(qtgo app_icon PREFIX "/" FILES desktop/qtgo.png)

if(BUILD_TESTING)
  function(qtgo_test name source module)
    add_executable(qtgo_${name} tests/${source}.cpp tests/helpers.hpp)
    target_include_directories(qtgo_${name} PRIVATE src)
    target_link_libraries(qtgo_${name} PRIVATE Qt6::${module} qtgo_options)
    # The suites rely on assert even in optimized builds.
    if(MSVC)
      target_compile_options(qtgo_${name} PRIVATE /UNDEBUG)
    else()
      target_compile_options(qtgo_${name} PRIVATE -UNDEBUG)
    endif()
    add_test(NAME ${name} COMMAND qtgo_${name})
  endfunction()

  qtgo_test(unit tests Core)
  qtgo_test(integration integration Core)
  qtgo_test(widgets widgets Widgets)
  qt_add_resources(qtgo_widgets widget_icon PREFIX "/" FILES desktop/qtgo.png)
  set_tests_properties(widgets PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

  # Gtp launches gnugo by name. Search the same PATH on each configuration.
  unset(GNUGO_EXECUTABLE CACHE)
  find_program(GNUGO_EXECUTABLE gnugo PATHS ENV PATH NO_DEFAULT_PATH)
  if(NOT GNUGO_EXECUTABLE)
    if(QTGO_REQUIRE_GNUGO OR QTGO_ENABLE_COVERAGE)
      message(FATAL_ERROR "Integration tests require gnugo on PATH")
    endif()
    message(STATUS "Disabling integration tests because gnugo is missing from PATH")
    set_tests_properties(integration PROPERTIES DISABLED TRUE)
  endif()
elseif(QTGO_REQUIRE_GNUGO OR QTGO_ENABLE_COVERAGE)
  message(FATAL_ERROR "Integration tests and coverage require BUILD_TESTING=ON")
endif()

if(QTGO_ENABLE_COVERAGE)
  include(cmake/Coverage.cmake)
endif()
# The Arch source archive omits development tools.
include(cmake/DeveloperTools.cmake OPTIONAL)

# Validate configured destinations and install-time overrides before copying.
include(cmake/CheckInstallPaths.cmake)
install(SCRIPT cmake/CheckInstallPaths.cmake)

install(TARGETS qtgo RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/qtgo)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  install(FILES desktop/qtgo.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
  install(FILES desktop/qtgo.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
  install(FILES desktop/io.github.nirogu.qtgo.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
  install(FILES docs/qtgo.6 DESTINATION ${CMAKE_INSTALL_MANDIR}/man6)
endif()

# CMake's manifest omits DESTDIR. Only retain paths for local removal.
install(CODE [[
  set(record "${CMAKE_CURRENT_LIST_DIR}/qtgo_local_install.txt")
  if("$ENV{DESTDIR}" STREQUAL "")
    file(WRITE "${record}.tmp" "${CMAKE_INSTALL_MANIFEST_FILES}")
    file(RENAME "${record}.tmp" "${record}")
  else()
    file(REMOVE "${record}")
  endif()
]])
add_custom_target(uninstall
  COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Uninstall.cmake"
  VERBATIM)
