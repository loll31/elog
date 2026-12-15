#!/bin/sh
# Creates the Windows installer elog<version>.exe on macOS or Linux.
# Called by "make dist" on macOS (see CMakeLists.txt), or by hand:
#   sh packaging/dist-windows.sh <build dir> <version>
#
# Needs MinGW-w64, NSIS and perl (macOS: brew install mingw-w64 makensis).
# OpenSSL is downloaded once, checked and built statically for Windows,
# so elogd.exe and elog.exe need no DLLs.
set -eu

build_root=$1
version=$2
jobs=${CMAKE_BUILD_PARALLEL_LEVEL:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)}
root=$(pwd)

openssl_version=3.5.10
openssl_sha256=809c73022dfbda5dc7c6c6908cb838d59cbbace61c02f4e6b5cbf0b3c456ca03
openssl_url=https://github.com/openssl/openssl/releases/download/openssl-$openssl_version/openssl-$openssl_version.tar.gz
target=x86_64-w64-mingw32

work="$build_root/package"
output="$build_root/dist"
archive="$work/openssl-$openssl_version.tar.gz"
ssl_prefix="$work/openssl-$openssl_version-mingw64"
win_build="$work/windows"

for tool in $target-gcc makensis perl; do
    if ! command -v $tool >/dev/null 2>&1; then
        echo "$tool not found. On macOS install it with 'brew install mingw-w64 makensis'." >&2
        exit 1
    fi
done
mkdir -p "$work" "$output"

# OpenSSL, built once per version
if [ ! -f "$ssl_prefix/lib/libssl.a" ]; then
    if [ ! -f "$archive" ]; then
        curl -fL --retry 3 -o "$archive.part" "$openssl_url"
        mv "$archive.part" "$archive"
    fi
    if ! echo "$openssl_sha256  $archive" | shasum -a 256 -c - >/dev/null; then
        echo "Checksum of $archive is wrong, delete it and try again" >&2
        exit 1
    fi
    src="$work/openssl-$openssl_version"
    rm -rf "$src"
    tar -xzf "$archive" -C "$work"
    (
        cd "$src"
        perl ./Configure mingw64 no-shared no-tests no-docs no-apps \
            --cross-compile-prefix=$target- --prefix="$ssl_prefix" --libdir=lib
        make -j "$jobs" build_libs >/dev/null
        make install_dev >/dev/null
    )
    rm -rf "$src"
fi

# elogd.exe, elog.exe and the installer
cmake -S "$root" -B "$win_build" -DCMAKE_TOOLCHAIN_FILE="$root/cmake/mingw-w64-x86_64.cmake" \
    -DCMAKE_BUILD_TYPE=Release -DOPENSSL_ROOT_DIR="$ssl_prefix" -DOPENSSL_USE_STATIC_LIBS=TRUE >/dev/null
cmake --build "$win_build" --parallel "$jobs"
$target-strip "$win_build/elogd.exe" "$win_build/elog.exe"
cmake --build "$win_build" --target dist
mv "$win_build/elog$version.exe" "$output/"
echo "Created $output/elog$version.exe"
