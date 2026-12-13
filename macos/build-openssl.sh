#!/bin/bash
#
# Builds a universal (arm64 + x86_64) static OpenSSL for the macOS app, so that elogd
# runs on Intel and Apple Silicon Macs and on older macOS versions. The Homebrew build
# only contains the architecture and the macOS version of the build machine.
#
# Result in macos/build/openssl (lib/libssl.a, lib/libcrypto.a, include/), used by
# build-elogd.sh when present. Run once; it is rebuilt only if the version changes.
#
#   OPENSSL_VERSION   default 3.5.10 (3.5 is a long term support branch)
#   MIN_MACOS         default 15.0 (macOS 15, 26 and 27)
#

set -euo pipefail

VERSION="${OPENSSL_VERSION:-3.5.10}"
MIN_MACOS="${MIN_MACOS:-15.0}"
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="${HERE}/build/openssl"
WORK="${HERE}/build/openssl-work"
STAMP="${VERSION} macOS ${MIN_MACOS} arm64 x86_64"

if [[ -f "${OUT}/lib/libssl.a" && "$(cat "${OUT}/BUILD" 2>/dev/null)" == "${STAMP}" ]]; then
    echo "OpenSSL ${STAMP} already built in ${OUT}"
    exit 0
fi

rm -rf "${WORK}" "${OUT}"
mkdir -p "${WORK}/download"

# --- Download and verify --------------------------------------------------------

URL="https://github.com/openssl/openssl/releases/download/openssl-${VERSION}/openssl-${VERSION}.tar.gz"
echo "Downloading ${URL}"
curl -fsSL -o "${WORK}/download/openssl.tar.gz" "${URL}"
curl -fsSL -o "${WORK}/download/openssl.tar.gz.sha256" "${URL}.sha256"
expected="$(awk '{print $1}' "${WORK}/download/openssl.tar.gz.sha256")"
actual="$(shasum -a 256 "${WORK}/download/openssl.tar.gz" | awk '{print $1}')"
if [[ -z "${expected}" || "${expected}" != "${actual}" ]]; then
    echo "error: SHA-256 mismatch for openssl-${VERSION}.tar.gz (expected ${expected}, got ${actual})"
    exit 1
fi
echo "SHA-256 verified: ${actual}"

# --- Build each architecture ----------------------------------------------------

JOBS="$(sysctl -n hw.ncpu)"
for arch in arm64 x86_64; do
    echo "Building OpenSSL ${VERSION} for ${arch} (macOS ${MIN_MACOS}+)"
    mkdir -p "${WORK}/${arch}"
    tar -xzf "${WORK}/download/openssl.tar.gz" -C "${WORK}/${arch}" --strip-components 1
    (
        cd "${WORK}/${arch}"
        ./Configure "darwin64-${arch}-cc" no-shared no-tests no-docs no-apps \
            "-mmacosx-version-min=${MIN_MACOS}" --prefix="${WORK}/install-${arch}" --libdir=lib \
            > "${WORK}/configure-${arch}.log"
        make -j"${JOBS}" build_libs > "${WORK}/make-${arch}.log" 2>&1
        make install_dev > "${WORK}/install-${arch}.log" 2>&1
    )
done

# --- Universal libraries --------------------------------------------------------

# the headers must not depend on the architecture (both are 64-bit, LP64)
if ! diff -r "${WORK}/install-arm64/include" "${WORK}/install-x86_64/include" > /dev/null; then
    echo "error: OpenSSL headers differ between arm64 and x86_64"
    exit 1
fi

mkdir -p "${OUT}/lib"
cp -R "${WORK}/install-arm64/include" "${OUT}/include"
for lib in libssl.a libcrypto.a; do
    lipo -create "${WORK}/install-arm64/lib/${lib}" "${WORK}/install-x86_64/lib/${lib}" -output "${OUT}/lib/${lib}"
done
echo "${STAMP}" > "${OUT}/BUILD"
rm -rf "${WORK}"

echo "OpenSSL ${STAMP} built in ${OUT}"
lipo -info "${OUT}/lib/libssl.a" "${OUT}/lib/libcrypto.a"
