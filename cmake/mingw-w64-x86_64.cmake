# CMake toolchain file to cross-compile ELOG for 64-bit Windows with MinGW-w64
#
# On macOS: brew install mingw-w64
# On Linux: apt install mingw-w64 (or the equivalent package of your distribution)
#
# Usage:
#   cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake
#   cmake --build build-win
#
# For https support, point OPENSSL_ROOT_DIR to an OpenSSL built for MinGW-w64, e.g.
#   -DOPENSSL_ROOT_DIR=/path/to/openssl-mingw64
# or build without SSL with -DUSE_SSL=OFF

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(TOOLCHAIN_PREFIX x86_64-w64-mingw32)

set(CMAKE_C_COMPILER   ${TOOLCHAIN_PREFIX}-gcc)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PREFIX}-g++)
set(CMAKE_RC_COMPILER  ${TOOLCHAIN_PREFIX}-windres)

# search headers and libraries only in the target environment (the MinGW sysroot and
# OPENSSL_ROOT_DIR), never in the host system, programs only on the host
execute_process(COMMAND ${CMAKE_C_COMPILER} -print-sysroot
                OUTPUT_VARIABLE MINGW_SYSROOT OUTPUT_STRIP_TRAILING_WHITESPACE)
set(CMAKE_FIND_ROOT_PATH ${MINGW_SYSROOT} ${MINGW_SYSROOT}/${TOOLCHAIN_PREFIX})
if (OPENSSL_ROOT_DIR)
  list(APPEND CMAKE_FIND_ROOT_PATH ${OPENSSL_ROOT_DIR})
endif()
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
