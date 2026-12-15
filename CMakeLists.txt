# CMakeLists.txt for ELOG project
cmake_minimum_required(VERSION 3.10)
project(ELOG)

# C++ version
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# compile options
option(USE_SSL  "Use OpenSSL library for https" ON)
option(USE_KRB5 "Use Kerberos library for authentication" OFF)
option(USE_LDAP "Use LDAP library for authentication" OFF)
option(USE_PAM  "Use PAM library for authentication" OFF)
option(USE_ASAN "Compile with the address sanitizer to find memory errors" OFF)

# install directory: programs in <prefix>/bin and sbin, data in <prefix>/elog
if (CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
  set(CMAKE_INSTALL_PREFIX /usr/local CACHE PATH "Install prefix" FORCE)
endif()
set(ELOG_PREFIX ${CMAKE_INSTALL_PREFIX})
set(ELOG_DIR    ${CMAKE_INSTALL_PREFIX}/elog)
set(SYSTEMD_DIR /usr/lib/systemd/system)

# version from src/elog-version.h
file(STRINGS ${CMAKE_SOURCE_DIR}/src/elog-version.h ELOG_VERSION_LINE REGEX "#define VERSION ")
string(REGEX MATCH "[0-9][0-9.]*" ELOG_VERSION "${ELOG_VERSION_LINE}")
set(ELOG_RELEASE 1 CACHE STRING "Release number of the RPM and Debian packages")

#----------------------------------

include_directories(${CMAKE_SOURCE_DIR}/mxml)

# default compiler flags
add_compile_options(-W -Wall -Wno-deprecated-declarations)

# Windows is built with MinGW-w64, usually cross-compiled with
# -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake
if (WIN32)
  # C99 conforming printf/snprintf, Windows 7 API level
  add_compile_definitions(__USE_MINGW_ANSI_STDIO=1 _WIN32_WINNT=0x0601 WINVER=0x0601)
  # regex.h and regex.c from src/, Windows has no POSIX regex library
  include_directories(${CMAKE_SOURCE_DIR}/src)
  # link C/C++ runtime statically, so that no MinGW DLLs are needed
  add_link_options(-static -static-libgcc -static-libstdc++)
endif()

# optional address sanitizer: cmake -DUSE_ASAN=ON, best in a separate build
# directory. Errors are printed to stderr; with ASAN_OPTIONS=halt_on_error=0
# elogd continues after an error and reports further ones.
if (USE_ASAN)
  add_compile_options(-fsanitize=address -fsanitize-recover=address -fno-omit-frame-pointer -g)
  add_link_options(-fsanitize=address)
endif()

# find git
find_package(Git)

# git revision file
set(GIT_REVISION ${CMAKE_SOURCE_DIR}/src/git-revision.h)

# disable warnings for regex.c
set_source_files_properties(${CMAKE_SOURCE_DIR}/src/regex.c PROPERTIES COMPILE_FLAGS "-w -std=gnu89")

# Package finders
list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_LIST_DIR}/cmake)

# optional SSL library
if (USE_SSL)
  add_definitions(-DHAVE_SSL)
  find_package(OpenSSL REQUIRED)
  include_directories(${OPENSSL_INCLUDE_DIR})
endif (USE_SSL)

# optional KRB5 library
if (USE_KRB5)
  add_definitions(-DHAVE_KRB5)
  find_package(Krb5 REQUIRED)
  include_directories(${KRB5_INCLUDE_DIRS})
endif (USE_KRB5)

# optional LDAP library
if (USE_LDAP)
  add_definitions(-DHAVE_LDAP)
  find_package(LDAP REQUIRED)
  include_directories(${LDAP_INCLUDE_DIR})
endif (USE_LDAP)

# optional PAM library
if (USE_PAM)
  add_compile_definitions(HAVE_PAM)
  find_package(PAM REQUIRED)
  include_directories(${PAM_INCLUDE_DIR})
endif (USE_PAM)

# src/git-revision.h with the date and hash of the last commit, updated on
# every build, see cmake/git-revision.cmake
add_custom_target(git_revision_h
  COMMAND ${CMAKE_COMMAND} -DELOG_ROOT=${CMAKE_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/cmake/git-revision.cmake
  BYPRODUCTS ${GIT_REVISION}
  VERBATIM
)

add_executable(elogd 
  ${CMAKE_SOURCE_DIR}/src/elogd.cxx
  ${CMAKE_SOURCE_DIR}/src/elog-image.cxx
  ${CMAKE_SOURCE_DIR}/src/markdown.cxx
  ${CMAKE_SOURCE_DIR}/src/auth.cxx
  ${CMAKE_SOURCE_DIR}/src/history.cxx
  ${CMAKE_SOURCE_DIR}/mxml/mxml.cxx
  ${CMAKE_SOURCE_DIR}/src/strlcpy.cxx
  ${CMAKE_SOURCE_DIR}/src/crypt.cxx
)

add_executable(elog
  ${CMAKE_SOURCE_DIR}/src/elog.cxx
  ${CMAKE_SOURCE_DIR}/src/crypt.cxx
  ${CMAKE_SOURCE_DIR}/src/strlcpy.cxx
)

# "make loc" (or "cmake --build build --target loc") adds new strings from
# elogd.cxx to all language files in resources/. locext has to run on the
# build machine, so this target is not available when cross-compiling.
if (NOT CMAKE_CROSSCOMPILING)
  add_executable(locext EXCLUDE_FROM_ALL ${CMAKE_SOURCE_DIR}/src/locext.cxx)
  file(GLOB LANGUAGE_FILES ${CMAKE_SOURCE_DIR}/resources/eloglang*)
  set(LOC_COMMANDS "")
  foreach(lang ${LANGUAGE_FILES})
    list(APPEND LOC_COMMANDS COMMAND $<TARGET_FILE:locext> src/elogd.cxx ${lang})
  endforeach()
  add_custom_target(loc ${LOC_COMMANDS}
    DEPENDS locext
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Updating language files in resources/"
  )
endif()

# "make helppages" (or "cmake --build build --target helppages") creates the help pages
# resources/eloghelp_*.html of all languages from helpgen/, see
# helpgen/make_help.py
find_program(PYTHON3_EXECUTABLE NAMES python3 python)
if (PYTHON3_EXECUTABLE)
  add_custom_target(helppages
    COMMAND ${PYTHON3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/helpgen/make_help.py
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Creating help pages in resources/"
  )
endif()

# "make docs" (or "cmake --build build --target docs") creates the HTML
# documentation from mkdocs/ in mkdocs/site and the PDF in mkdocs/site/pdf
# with MkDocs, see cmake/docs.cmake
add_custom_target(docs
  COMMAND ${CMAKE_COMMAND} -DELOG_ROOT=${CMAKE_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/cmake/docs.cmake
  VERBATIM
  USES_TERMINAL
)

if (WIN32)
target_sources(elogd PRIVATE
   ${CMAKE_SOURCE_DIR}/src/regex.c
)
endif()

add_dependencies(elogd git_revision_h)
add_dependencies(elog git_revision_h)

if(USE_SSL)
  target_link_libraries(elogd ${OPENSSL_LIBRARIES})
  target_link_libraries(elog ${OPENSSL_LIBRARIES})
endif(USE_SSL)
if(USE_KRB5)
  target_link_libraries(elogd ${KRB5_LIBRARIES})
endif(USE_KRB5)
if(USE_LDAP)
  target_link_libraries(elogd ${LDAP_LIBRARIES})
endif(USE_LDAP)
if(USE_PAM)
  target_link_libraries(elogd ${PAM_LIBRARIES})
endif(USE_PAM)

if (WIN32)
   target_link_libraries(elogd ws2_32 wsock32 advapi32 shlwapi crypt32 bcrypt)
   target_link_libraries(elog ws2_32 wsock32 crypt32)
endif()

#----------------------------------
# installation ("make install" or "cmake --install build")

install(TARGETS elog DESTINATION bin)
install(TARGETS elogd DESTINATION sbin)
install(FILES ${CMAKE_SOURCE_DIR}/man/elog.1 DESTINATION man/man1)
install(FILES ${CMAKE_SOURCE_DIR}/man/elogd.8 DESTINATION man/man8)

install(DIRECTORY ${CMAKE_SOURCE_DIR}/scripts
                  ${CMAKE_SOURCE_DIR}/resources
                  ${CMAKE_SOURCE_DIR}/themes
        DESTINATION elog
        MESSAGE_NEVER
        PATTERN ".DS_Store" EXCLUDE
        PATTERN "*~" EXCLUDE)
install(FILES ${CMAKE_SOURCE_DIR}/logbooks/demo/2001/011108a.log
        DESTINATION elog/logbooks/demo/2001)
install(FILES ${CMAKE_SOURCE_DIR}/elogd.cfg.example DESTINATION elog)

# update the web files of a running server whose files are elsewhere, with
#   cmake -S . -B build -DELOG_SERVER_DIR=/srv/elogs
#   cd build; sudo make resources
# (or "sudo cmake --install build --component server"). This copies only
# scripts/, resources/ and themes/ into ELOG_SERVER_DIR, leaving the
# configuration, logbooks and the systemd service alone. A full
# "make install" does not include it. "make restart" then restarts elogd.
set(ELOG_SERVER_DIR "" CACHE PATH "Directory of a running elogd, updated by \"make resources\"")
if (ELOG_SERVER_DIR)
  add_custom_target(resources
    COMMAND ${CMAKE_COMMAND} --install ${CMAKE_BINARY_DIR} --component server
    COMMENT "Updating the web files in ${ELOG_SERVER_DIR}"
    VERBATIM
  )
else()
  add_custom_target(resources
    COMMAND ${CMAKE_COMMAND} -E echo "Set the directory of the server first: cmake -DELOG_SERVER_DIR=<dir> .."
    COMMAND ${CMAKE_COMMAND} -E false
    VERBATIM
  )
endif()
if (ELOG_SERVER_DIR)
  install(DIRECTORY ${CMAKE_SOURCE_DIR}/scripts
                    ${CMAKE_SOURCE_DIR}/resources
                    ${CMAKE_SOURCE_DIR}/themes
          DESTINATION ${ELOG_SERVER_DIR}
          COMPONENT server
          EXCLUDE_FROM_ALL
          MESSAGE_NEVER
          PATTERN ".DS_Store" EXCLUDE
          PATTERN "*~" EXCLUDE)
endif()

# restart the elogd systemd service, e.g. after "make resources"
add_custom_target(restart
  COMMAND sudo systemctl restart elogd
  COMMENT "Restarting elogd"
  VERBATIM
)

# scripts run after installation and before removal
configure_file(${CMAKE_SOURCE_DIR}/packaging/postinst.in ${CMAKE_BINARY_DIR}/packaging/postinst @ONLY)
configure_file(${CMAKE_SOURCE_DIR}/packaging/prerm.in ${CMAKE_BINARY_DIR}/packaging/prerm @ONLY)

if (CMAKE_SYSTEM_NAME MATCHES Linux)
  configure_file(${CMAKE_SOURCE_DIR}/packaging/elogd.service.in ${CMAKE_BINARY_DIR}/packaging/elogd.service @ONLY)
  install(FILES ${CMAKE_BINARY_DIR}/packaging/elogd.service DESTINATION ${SYSTEMD_DIR})
endif()

if (CMAKE_SYSTEM_NAME MATCHES Darwin)
  install(FILES ${CMAKE_SOURCE_DIR}/elogd.plist
          DESTINATION /Library/LaunchDaemons
          RENAME ch.psi.elogd.plist)
endif()

# for a direct installation (not for packages, which run it on the target
# system), create the elog user, elogd.cfg and SSL certificate if missing
if (NOT WIN32)
  install(CODE "
    if (\"\$ENV{DESTDIR}\" STREQUAL \"\")
      execute_process(COMMAND sh ${CMAKE_BINARY_DIR}/packaging/postinst)
    endif()
  ")
  if (CMAKE_SYSTEM_NAME MATCHES Linux)
    install(CODE "message(\"\nThe elogd service can be started with:\n  sudo systemctl enable --now elogd\n\")")
  elseif (CMAKE_SYSTEM_NAME MATCHES Darwin)
    install(CODE "message(\"\nThe elogd service can be started with:\n  sudo launchctl bootstrap system /Library/LaunchDaemons/ch.psi.elogd.plist\n\")")
  endif()
endif()

#----------------------------------
# packages: "make dist" or "cmake --build build --target dist" creates
# - on Linux: a Debian package (if dpkg is installed), an RPM package (if
#   rpmbuild is installed) and a source archive elog-<version>-Source.tar.gz
# - for Windows (MinGW-w64): the installer elog<version>.exe with NSIS
# - on macOS: all of the above in build/dist, see packaging/dist-*.sh

set(CPACK_PACKAGE_NAME "elog")
set(CPACK_PACKAGE_VERSION ${ELOG_VERSION})
set(CPACK_PACKAGE_VENDOR "Paul Scherrer Institute")
set(CPACK_PACKAGE_CONTACT "Stefan Ritt <stefan.ritt@psi.ch>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "ELOG electronic logbook with integrated web server")
set(CPACK_PACKAGE_DESCRIPTION "ELOG is an electronic logbook with integrated database and web server. \
Entries are written, searched and shown with a web browser, and can contain \
attributes, formatted text and file attachments.")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://elog.psi.ch/elog/")
set(CPACK_RESOURCE_FILE_LICENSE ${CMAKE_SOURCE_DIR}/COPYING)
set(CPACK_PACKAGING_INSTALL_PREFIX ${CMAKE_INSTALL_PREFIX})
set(CPACK_SET_DESTDIR ON)
set(CPACK_STRIP_FILES ON)

# RPM
set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
set(CPACK_RPM_PACKAGE_RELEASE ${ELOG_RELEASE})
set(CPACK_RPM_PACKAGE_RELEASE_DIST ON)
set(CPACK_RPM_PACKAGE_LICENSE "GPL-3.0-or-later")
set(CPACK_RPM_PACKAGE_GROUP "Applications/Internet")
set(CPACK_RPM_PACKAGE_URL ${CPACK_PACKAGE_HOMEPAGE_URL})
set(CPACK_RPM_PACKAGE_DESCRIPTION ${CPACK_PACKAGE_DESCRIPTION})
set(CPACK_RPM_POST_INSTALL_SCRIPT_FILE ${CMAKE_BINARY_DIR}/packaging/postinst)
set(CPACK_RPM_PRE_UNINSTALL_SCRIPT_FILE ${CMAKE_BINARY_DIR}/packaging/prerm)
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
    ${CMAKE_INSTALL_PREFIX} ${CMAKE_INSTALL_PREFIX}/bin ${CMAKE_INSTALL_PREFIX}/sbin
    ${CMAKE_INSTALL_PREFIX}/man ${CMAKE_INSTALL_PREFIX}/man/man1 ${CMAKE_INSTALL_PREFIX}/man/man8
    /usr/lib/systemd /usr/lib/systemd/system)

# Debian
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_RELEASE ${ELOG_RELEASE})
set(CPACK_DEBIAN_PACKAGE_SECTION "web")
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "openssl")
find_program(DPKG_SHLIBDEPS dpkg-shlibdeps)
if (DPKG_SHLIBDEPS)
  set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
endif()
set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA ${CMAKE_BINARY_DIR}/packaging/postinst ${CMAKE_BINARY_DIR}/packaging/prerm)

# source archive, without build directories and local files
set(CPACK_SOURCE_GENERATOR "TGZ")
set(CPACK_SOURCE_PACKAGE_FILE_NAME "elog-${ELOG_VERSION}-Source")
# a literal dot is written as [.], because a backslash ends up unescaped in
# CPackConfig.cmake and makes CPack warn about an invalid escape sequence
set(CPACK_SOURCE_IGNORE_FILES
    "/[.]git" "/[.]idea/" "/build.*/" "/cmake-build-.*/" "/xcode/" "/mkdocs/site/"
    "[.]DS_Store$" "~$" "/src/git-revision[.]h$" "/compile_commands[.]json$")

if (CMAKE_SYSTEM_NAME MATCHES Linux)
  set(CPACK_GENERATOR "")
  set(DIST_COMMANDS "")
  find_program(DPKG dpkg)
  if (DPKG)
    list(APPEND CPACK_GENERATOR "DEB")
  endif()
  find_program(RPMBUILD rpmbuild)
  if (RPMBUILD)
    list(APPEND CPACK_GENERATOR "RPM")
  endif()
  if (CPACK_GENERATOR)
    list(APPEND DIST_COMMANDS COMMAND ${CMAKE_CPACK_COMMAND} --config CPackConfig.cmake)
  else()
    message(STATUS "Neither dpkg nor rpmbuild found, \"dist\" creates only the source archive")
  endif()
  include(CPack)
  add_custom_target(dist
    ${DIST_COMMANDS}
    COMMAND ${CMAKE_CPACK_COMMAND} --config CPackSourceConfig.cmake
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "Creating packages in ${CMAKE_BINARY_DIR}")
  add_dependencies(dist elogd elog)
elseif (WIN32)
  find_program(MAKENSIS makensis)
  if (MAKENSIS)
    add_custom_target(dist
      COMMAND ${CMAKE_COMMAND} -E env LC_ALL=en_US.UTF-8
              ${MAKENSIS} -V2 -DVERSION=${ELOG_VERSION} -DBUILD_DIR=${CMAKE_BINARY_DIR}
              -DOUTDIR=${CMAKE_BINARY_DIR} ${CMAKE_SOURCE_DIR}/elog.nsi
      WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
      COMMENT "Creating Windows installer in ${CMAKE_BINARY_DIR}")
    # the installer contains the documentation built by "make docs"
    add_dependencies(dist elogd elog docs)
  endif()
elseif (APPLE)
  # on macOS, "make dist" creates everything in ${CMAKE_BINARY_DIR}/dist:
  # the source archive, the Windows installer (cross-compiled with MinGW-w64)
  # and RPM and Debian packages for x86_64 and aarch64 (built with Lima)
  option(ELOG_DIST_WINDOWS "Create the Windows installer with \"make dist\"" ON)
  option(ELOG_DIST_LINUX "Create the Linux packages with Lima with \"make dist\"" ON)
  include(CPack)
  set(DIST_COMMANDS COMMAND ${CMAKE_CPACK_COMMAND} --config ${CMAKE_BINARY_DIR}/CPackSourceConfig.cmake
                            -B ${CMAKE_BINARY_DIR}/dist)
  if (ELOG_DIST_WINDOWS)
    list(APPEND DIST_COMMANDS COMMAND sh packaging/dist-windows.sh ${CMAKE_BINARY_DIR} ${ELOG_VERSION})
  endif()
  if (ELOG_DIST_LINUX)
    list(APPEND DIST_COMMANDS COMMAND ${CMAKE_COMMAND} -E env CMAKE=${CMAKE_COMMAND}
                            sh packaging/dist-linux.sh ${CMAKE_BINARY_DIR} ${ELOG_VERSION})
  endif()
  add_custom_target(dist
    ${DIST_COMMANDS}
    COMMAND ${CMAKE_COMMAND} -E remove_directory ${CMAKE_BINARY_DIR}/dist/_CPack_Packages
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    USES_TERMINAL
    COMMENT "Creating packages in ${CMAKE_BINARY_DIR}/dist")
else()
  include(CPack)
  add_custom_target(dist
    COMMAND ${CMAKE_CPACK_COMMAND} --config CPackSourceConfig.cmake
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "Creating source archive in ${CMAKE_BINARY_DIR}")
endif()
