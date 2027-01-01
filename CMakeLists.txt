cmake_minimum_required(VERSION 3.20)
project(QtGo VERSION 1.7.1 LANGUAGES CXX)

include(CTest)
include(GNUInstallDirs)
find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets Multimedia)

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
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(qtgo_options INTERFACE -Wall -Wextra -Wpedantic
    $<$<BOOL:${QTGO_WARNINGS_AS_ERRORS}>:-Werror>)
endif()

if(QTGO_ENABLE_SANITIZERS)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    message(FATAL_ERROR "Sanitizers require GCC or Clang")
  endif()
  target_compile_options(qtgo_options INTERFACE -O1 -fsanitize=address,undefined
    -fno-sanitize-recover=all -fno-omit-frame-pointer)
  target_link_options(qtgo_options INTERFACE -fsanitize=address,undefined)
endif()

qt_add_executable(qtgo WIN32 MACOSX_BUNDLE
  src/main.cpp
  src/about_dialog.hpp
  src/board.hpp
  src/confirmation.hpp
  src/game_record.hpp
  src/game_types.hpp
  src/gnugo.hpp
  src/gnugo_dialog.hpp
  src/go.hpp
  src/go_score.hpp
  src/gomoku.hpp
  src/gomoku_ai.hpp
  src/gomoku_game.hpp
  src/gtp.hpp
  src/history_dialog.hpp
  src/mainwindow.hpp
  src/manual_dialog.hpp
  src/new_game_dialog.hpp
  src/preferences.hpp
  src/score_details.hpp
  src/settings.hpp
  src/sgf_dialog.hpp
  src/sgf_reader.hpp
  src/shortcuts.hpp
)
target_link_libraries(qtgo PRIVATE Qt6::Widgets Qt6::Multimedia qtgo_options)
set(qtgo_resources
  desktop/qtgo.png docs/MANUAL.md assets/stone.wav
  packaging/licenses/GPL-3.0-only.txt packaging/licenses/LGPL-3.0-only.txt
  docs/screenshots/new-game.jpg docs/screenshots/score.jpg
  docs/screenshots/gomoku.jpg docs/screenshots/history.jpg)
if(WIN32)
  list(APPEND qtgo_resources packaging/windows/QtEntryPoint.txt)
endif()
qt_add_resources(qtgo app_resources PREFIX "/" FILES ${qtgo_resources})

if(MSVC)
  target_compile_options(qtgo_options INTERFACE /utf-8 /permissive-)
endif()
if(WIN32)
  target_link_libraries(qtgo PRIVATE shell32)
endif()

if(BUILD_TESTING)
  add_executable(qtgo_fake_engine tests/fake_gnugo.cpp)
  function(qtgo_test name module)
    add_executable(qtgo_${name} tests/${name}.cpp tests/helpers.hpp)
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

  qtgo_test(unit Core)
  add_dependencies(qtgo_unit qtgo)
  target_compile_definitions(qtgo_unit PRIVATE QTGO_TEST_APP="$<TARGET_FILE:qtgo>")
  qtgo_test(integration Core)
  qtgo_test(widgets Widgets)
  foreach(suite qtgo_widgets qtgo_integration)
    add_dependencies(${suite} qtgo_fake_engine)
    target_compile_definitions(${suite} PRIVATE QTGO_FAKE_ENGINE="$<TARGET_FILE:qtgo_fake_engine>")
  endforeach()
  target_link_libraries(qtgo_widgets PRIVATE Qt6::Multimedia)
  target_include_directories(qtgo_widgets PRIVATE tests)
  target_sources(qtgo_widgets PRIVATE
    tests/widgets/board.cpp
    tests/widgets/checks.hpp
    tests/widgets/dialogs.cpp
    tests/widgets/engine.cpp
    tests/widgets/gameplay.cpp
    tests/widgets/preferences.cpp
    tests/widgets/sgf.cpp
    tests/widgets/window.hpp
  )
  qt_add_resources(qtgo_widgets widget_resources PREFIX "/" FILES ${qtgo_resources})
  set_tests_properties(widgets PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

  # Integration tests use automatic discovery. Check PATH on each configuration.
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
include(cmake/DeveloperTools.cmake)

if(WIN32 OR APPLE)
  include(packaging/Standalone.cmake)
  return()
endif()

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

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  include(packaging/CPack.cmake)
endif()
