# Keep install paths safe to store in a CMake list.
string(ASCII 1 first)
string(ASCII 31 last)
string(ASCII 127 del)
foreach(dir CMAKE_INSTALL_PREFIX CMAKE_INSTALL_BINDIR CMAKE_INSTALL_DATADIR CMAKE_INSTALL_MANDIR)
  if("${${dir}}" MATCHES "[][;${first}-${last}${del}]|\\\\$")
    message(FATAL_ERROR "Unsupported character in ${dir}. Remove control characters, semicolons, square brackets and trailing backslashes.")
  endif()
endforeach()

# CMake converts backslashes in DESTDIR to slashes even on Linux.
if(CMAKE_SCRIPT_MODE_FILE AND CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux" AND "$ENV{DESTDIR}" MATCHES "\\\\")
  message(FATAL_ERROR "Use forward slashes in DESTDIR on Linux")
endif()
