# Run with cmake -P in a private build directory. Share Flatpak's source pin.
cmake_minimum_required(VERSION 3.20)
include("${CMAKE_CURRENT_LIST_DIR}/Download.cmake")
file(READ "${CMAKE_CURRENT_LIST_DIR}/flatpak/io.github.nirogu.qtgo.yml" manifest)
string(REGEX MATCH "url: (https://ftp.gnu.org/gnu/gnugo/gnugo-([0-9.]+)\\.tar\\.gz)[ \r\n]+sha256: ([a-f0-9]+)" pin "${manifest}")
if(NOT pin)
  message(FATAL_ERROR "Cannot find the GNU Go source pin")
endif()
set(url "${CMAKE_MATCH_1}")
set(src "${CMAKE_CURRENT_BINARY_DIR}/gnugo-${CMAKE_MATCH_2}")
set(digest "${CMAKE_MATCH_3}")
string(REPLACE "https://ftp.gnu.org/" "https://mirrors.kernel.org/" mirror "${url}")
download_verified(gnugo.tar.gz "${digest}" "${url}" "${mirror}")
file(ARCHIVE_EXTRACT INPUT gnugo.tar.gz)

# GNU Go 3.8 predates CMake policies and reads the removed LOCATION property.
# Name each host tool directly so CMake resolves it in add_custom_command.
file(READ "${src}/CMakeLists.txt" project)
file(WRITE "${src}/CMakeLists.txt"
  "# Modified by QtGo for modern CMake.\ncmake_minimum_required(VERSION 3.20)\n${project}")
set(patterns "${src}/patterns/CMakeLists.txt")
file(READ "${patterns}" rules)
string(REGEX REPLACE "GET_TARGET_PROPERTY\\(([A-Z_]+) ([a-z_]+) LOCATION\\)" "set(\\1 \\2)" rules "${rules}")
file(WRITE "${patterns}" "# Modified by QtGo to use target names.\n${rules}")

# Clang can optimize the comparison against base - width for an empty
# array into a comparison that calls the scoring comparator on garbage.
set(utils "${src}/utils/gg_utils.c")
file(READ "${utils}" code)
set(old "char *end = (char *) base + width * (nel - 1);")
if(NOT code MATCHES "width [*] [(]nel - 1[)]")
  message(FATAL_ERROR "Review the GNU Go 3.8 gg_sort fix for this source")
endif()
string(REPLACE "${old}" "char *end;
  /* QtGo, 2027-01-01: avoid underflow for an empty sort. */
  if (nel < 2)
    return;
  end = (char *) base + width * (nel - 1);" code "${code}")
file(WRITE "${utils}" "${code}")

if(WIN32)
  set(flags "/DWIN32 /D_WINDOWS /D_CRT_SECURE_NO_WARNINGS /D_CRT_NONSTDC_NO_DEPRECATE")
else()
  set(flags "-std=gnu11 -fcommon")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${src}" -B engine -G Ninja
  -DCMAKE_BUILD_TYPE=Release "-DCMAKE_C_FLAGS=${flags}"
  -DHAVE_CURSES_H=OFF -DHAVE_TERM_H=OFF -DHAVE_NCURSES_CURSES_H=OFF
  -DHAVE_NCURSES_TERM_H=OFF COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_COMMAND}" --build engine --target gnugo COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_COMMAND}" --install engine --prefix "${CMAKE_CURRENT_BINARY_DIR}/gnu"
  COMMAND_ERROR_IS_FATAL ANY)
file(COPY "${src}/COPYING" DESTINATION gnu)
