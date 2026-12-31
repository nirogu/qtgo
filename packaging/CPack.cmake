set(CPACK_PACKAGE_NAME qtgo)
set(CPACK_PACKAGE_VENDOR "QtGo")
set(CPACK_PACKAGE_DESCRIPTION "Play Go with GNU Go or Gomoku with the built-in opponent. Save and review games in SGF format.")
set(CPACK_PACKAGE_RELOCATABLE OFF)
set(CPACK_PACKAGE_CONTACT "Nicolas Rojas <code@nicolasrojas.me>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Play Go and Gomoku against the computer or a friend")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/nirogu/qtgo")
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")

set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_RELEASE 1)
set(CPACK_DEBIAN_PACKAGE_SECTION games)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "qt6-qpa-plugins")
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS gnugo)

set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
set(CPACK_RPM_PACKAGE_DESCRIPTION "${CPACK_PACKAGE_DESCRIPTION}")
set(CPACK_RPM_PACKAGE_LICENSE ISC)
set(CPACK_RPM_PACKAGE_RELEASE_DIST ON)
set(CPACK_RPM_PACKAGE_RECOMMENDS gnugo)
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
  /usr/share/applications /usr/share/icons /usr/share/icons/hicolor
  /usr/share/icons/hicolor/scalable /usr/share/icons/hicolor/scalable/apps
  /usr/share/licenses /usr/share/man /usr/share/man/man6 /usr/share/metainfo)

include(CPack)
