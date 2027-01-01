cmake_minimum_required(VERSION 3.27)
include("${CMAKE_CURRENT_LIST_DIR}/../../packaging/QtArchives.cmake")
file(STRINGS "${LICENSES}/qt/Sources.txt" sources)
foreach(module IN LISTS qt_modules)
  if(NOT "${qt_sources}/${module}-everywhere-src-${qt_version}.tar.xz" IN_LIST sources)
    message(FATAL_ERROR "Missing source link for ${module} ${qt_version}")
  endif()
  list(APPEND notices "qt/${module}.txt")
endforeach()

foreach(path qtgo/LICENSE gnugo/COPYING ThirdParty.txt ${notices}
             qt/LGPL-3.0-only.txt qt/GPL-3.0-only.txt)
  file(SIZE "${LICENSES}/${path}" size)
  if(NOT size)
    message(FATAL_ERROR "Empty license file: ${path}")
  endif()
endforeach()

if(WIN32)
  set(ENV{PATH} "$ENV{SystemRoot}/System32;$ENV{SystemRoot}")
else()
  set(ENV{PATH} "/usr/bin:/bin")
endif()
execute_process(COMMAND "${PROGRAM}" --version OUTPUT_VARIABLE actual
  OUTPUT_STRIP_TRAILING_WHITESPACE TIMEOUT 15 COMMAND_ERROR_IS_FATAL ANY)
if(NOT actual STREQUAL "QtGo ${VERSION}")
  message(FATAL_ERROR "Unexpected version: ${actual}")
endif()

get_filename_component(bin "${PROGRAM}" DIRECTORY)
get_filename_component(suffix "${PROGRAM}" LAST_EXT)
set(commands "name\nboardsize 9\nplay black D4\nlist_stones black\nclear_board\n")
foreach(row RANGE 9 1 -1)
  string(APPEND commands "play black E${row}\nplay white F${row}\n")
endforeach()
file(WRITE game.gtp "${commands}play black PASS\nplay white B5\nplay black PASS\nplay white PASS\nfinal_score\nquit\n")
execute_process(COMMAND "${bin}/gnugo${suffix}" --mode gtp --boardsize 9 --level 10 --komi 6.5
  INPUT_FILE game.gtp OUTPUT_VARIABLE replies TIMEOUT 15 COMMAND_ERROR_IS_FATAL ANY)
if(replies MATCHES "[?]" OR NOT replies MATCHES "= GNU Go" OR
   NOT replies MATCHES "= D4" OR NOT replies MATCHES "= B[+]3[.]5")
  message(FATAL_ERROR "Unexpected GNU Go replies: ${replies}")
endif()

file(WRITE "棋譜 test.sgf" "(;GM[1]SZ[9];B[dd])")
