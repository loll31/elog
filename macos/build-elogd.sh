#!/bin/bash
#
# Xcode build phase: compiles elogd from the ELOG sources and copies it, together
# with the web resources (themes, scripts, translations, SSL certificates, demo
# logbook and example configuration), into the ELOG.app bundle.
#
# OpenSSL is linked statically so that the app does not depend on Homebrew or
# MacPorts at runtime. The universal OpenSSL built by build-openssl.sh is used if
# present (needed for Intel Macs and older macOS versions), otherwise Homebrew's.
# Set ELOG_OPENSSL_DIR to use a specific OpenSSL install.
#

set -euo pipefail

ELOG_SRC="$(cd "${SRCROOT}/.." && pwd)"
WORK_DIR="${DERIVED_FILE_DIR}/elogd"
CONTENTS_DIR="${TARGET_BUILD_DIR}/${CONTENTS_FOLDER_PATH}"
RESOURCES_DEST="${TARGET_BUILD_DIR}/${UNLOCALIZED_RESOURCES_FOLDER_PATH}/elog"
BINARY_DEST="${CONTENTS_DIR}/MacOS/elogd"

mkdir -p "${WORK_DIR}" "${RESOURCES_DEST}" "${CONTENTS_DIR}/MacOS"

# --- Locate a static OpenSSL ---------------------------------------------------

OPENSSL_DIR=""
for candidate in "${ELOG_OPENSSL_DIR:-}" "${SRCROOT}/build/openssl" /opt/homebrew/opt/openssl@3 \
                 /usr/local/opt/openssl@3 /opt/local; do
    if [[ -n "${candidate}" && -f "${candidate}/lib/libssl.a" && -f "${candidate}/lib/libcrypto.a" ]]; then
        OPENSSL_DIR="${candidate}"
        break
    fi
done
if [[ -n "${OPENSSL_DIR}" && "${OPENSSL_DIR}" != "${SRCROOT}/build/openssl" ]]; then
    echo "warning: using ${OPENSSL_DIR}: elogd only runs on this architecture and macOS version or newer" \
         "(run build-openssl.sh for a universal build)"
fi

SSL_FLAGS=()
SSL_LIBS=()
if [[ -n "${OPENSSL_DIR}" ]]; then
    SSL_FLAGS=(-DHAVE_SSL "-I${OPENSSL_DIR}/include")
    SSL_LIBS=("${OPENSSL_DIR}/lib/libssl.a" "${OPENSSL_DIR}/lib/libcrypto.a")
else
    echo "warning: OpenSSL not found (brew install openssl@3) - elogd is built without HTTPS support"
fi

# --- Directory authentication ----------------------------------------------------
#
# LDAP (OpenLDAP), Kerberos and PAM are part of macOS, so enabling them adds no
# dependency. They are used with "Authentication = LDAP | Kerberos | PAM" in elogd.cfg.

AUTH_FLAGS=(-DHAVE_LDAP -DHAVE_KRB5 -DHAVE_PAM)
AUTH_LIBS=(-lldap -llber -lkrb5 -lpam)

# --- Compile elogd (only when a source file changed) ---------------------------

# git-revision.h is generated next to the objects so the source tree stays clean, with the
# same content as cmake/git-revision.cmake writes (CMake is not needed to build the app).
revision="$(git -C "${ELOG_SRC}" log -n 1 --pretty=format:'%ad - %h' --date=short 2>/dev/null || true)"
echo "#define GIT_REVISION \"${revision}\"" > "${WORK_DIR}/git-revision.h.tmp"
if ! cmp -s "${WORK_DIR}/git-revision.h.tmp" "${WORK_DIR}/git-revision.h"; then
    mv "${WORK_DIR}/git-revision.h.tmp" "${WORK_DIR}/git-revision.h"
else
    rm "${WORK_DIR}/git-revision.h.tmp"
fi

SOURCES=(
    "${ELOG_SRC}/src/elogd.cxx"
    "${ELOG_SRC}/src/elog-image.cxx"
    "${ELOG_SRC}/src/markdown.cxx"
    "${ELOG_SRC}/src/strlcpy.cxx"
    "${ELOG_SRC}/src/auth.cxx"
    "${ELOG_SRC}/src/history.cxx"
    "${ELOG_SRC}/src/crypt.cxx"
    "${ELOG_SRC}/mxml/mxml.cxx"
)

needs_build=0
[[ -f "${WORK_DIR}/elogd" ]] || needs_build=1
for file in "${SOURCES[@]}" "${ELOG_SRC}/src/elogd.h" "${ELOG_SRC}/src/history.h" "${ELOG_SRC}/src/elog-image.h" "${ELOG_SRC}/src/markdown.h" "${ELOG_SRC}/src/strlcpy.h" "${WORK_DIR}/git-revision.h" "$0"; do
    [[ "${file}" -nt "${WORK_DIR}/elogd" ]] && needs_build=1
done

if [[ ${needs_build} -eq 1 ]]; then
    slices=()
    for arch in ${ARCHS}; do
        echo "Compiling elogd for ${arch}"
        xcrun clang++ -std=c++17 -O2 -w -arch "${arch}" \
            -mmacosx-version-min="${MACOSX_DEPLOYMENT_TARGET}" \
            -iquote "${WORK_DIR}" -I"${ELOG_SRC}/mxml" \
            "${SSL_FLAGS[@]+"${SSL_FLAGS[@]}"}" "${AUTH_FLAGS[@]}" \
            "${SOURCES[@]}" \
            "${SSL_LIBS[@]+"${SSL_LIBS[@]}"}" "${AUTH_LIBS[@]}" \
            -o "${WORK_DIR}/elogd-${arch}"
        slices+=("${WORK_DIR}/elogd-${arch}")
    done
    xcrun lipo -create "${slices[@]}" -output "${WORK_DIR}/elogd"
fi

# --- Copy into the bundle ------------------------------------------------------

cp -f "${WORK_DIR}/elogd" "${BINARY_DEST}"

for dir in resources themes scripts ssl; do
    rsync -a --delete "${ELOG_SRC}/${dir}/" "${RESOURCES_DEST}/${dir}/"
done
rsync -a --delete "${ELOG_SRC}/logbooks/demo/" "${RESOURCES_DEST}/logbooks/demo/"
cp -f "${ELOG_SRC}/elogd.cfg.example" "${RESOURCES_DEST}/elogd.cfg.example"

# --- Version information for the About window ----------------------------------
#
# BuildInfo.plist records the version (tools/elog-version.sh: 3.1.6-38db190b_1), the
# original ELOG commit this build is based on and the repository, branch or tag and
# commit it was built from.

BUILD_INFO="${TARGET_BUILD_DIR}/${UNLOCALIZED_RESOURCES_FOLDER_PATH}/BuildInfo.plist"
rm -f "${BUILD_INFO}"
/usr/bin/plutil -create xml1 "${BUILD_INFO}"

info() {   # info <key> <value>; empty values are left out (no failure under set -e)
    if [[ -n "$2" ]]; then
        /usr/bin/plutil -replace "$1" -string "$2" "${BUILD_INFO}"
    fi
}

# git@host:user/repo.git or https://host/user/repo.git -> https://host/user/repo
web_url() {
    sed -E -e 's#^git@([^:]+):#https://\1/#' -e 's#^ssh://git@#https://#' -e 's#\.git$##' -e 's#/$##' <<< "$1"
}

info ELOGVersion "$(sed -n 's/^#define VERSION "\(.*\)"/\1/p' "${ELOG_SRC}/src/elog-version.h")"
info UpstreamURL "${ELOG_UPSTREAM_URL:-https://gitea.psi.ch/ritt/elog}"

if git -C "${ELOG_SRC}" rev-parse --git-dir > /dev/null 2>&1; then
    GIT=(git -C "${ELOG_SRC}")
    eval "$("${ELOG_SRC}/tools/elog-version.sh")"

    info Version "${VERSION}"
    if [[ -n "${UPSTREAM_COMMIT}" ]]; then
        info UpstreamCommit "${UPSTREAM_COMMIT}"
        info UpstreamDate "$("${GIT[@]}" log -1 --format=%cs "${UPSTREAM_COMMIT}")"
        info ChangeCount "$("${GIT[@]}" rev-list --count --no-merges "${UPSTREAM_COMMIT}..HEAD")"
    fi

    [[ -n "${FORK_REMOTE}" ]] && info ForkURL "$(web_url "$("${GIT[@]}" remote get-url "${FORK_REMOTE}")")"
    # a release shows its tag, other builds their branch (or any tag of a detached HEAD)
    branch="$("${GIT[@]}" rev-parse --abbrev-ref HEAD)"
    if [[ -n "${TAG}" || "${branch}" == "HEAD" ]]; then
        tag="${TAG:-$("${GIT[@]}" describe --tags --exact-match HEAD 2>/dev/null || true)}"
        info ForkRef "${tag}"
        [[ -n "${tag}" ]] && info ForkRefType tag
    else
        info ForkRef "${branch}"
        info ForkRefType branch
    fi
    info ForkCommit "$("${GIT[@]}" rev-parse HEAD)"
    info ForkDate "$("${GIT[@]}" log -1 --format=%cs HEAD)"
    [[ -n "$("${GIT[@]}" status --porcelain --untracked-files=no)" ]] && info ForkModified "1"
fi

# Nested executables must be signed before Xcode signs the app bundle.
if [[ "${CODE_SIGNING_ALLOWED:-YES}" == "YES" ]]; then
    codesign --force --options runtime --timestamp=none \
        --sign "${EXPANDED_CODE_SIGN_IDENTITY:--}" "${BINARY_DEST}"

    # Xcode does not track the files copied by this script: in an incremental build where
    # only they changed, it skips its CodeSign step and the existing signature no longer
    # matches the bundle. So a bundle Xcode signed before is signed again here, keeping
    # its flags and entitlements (a Debug build loads ELOG.debug.dylib, which the hardened
    # runtime would reject). A bundle not signed yet is signed by Xcode after this script.
    if codesign -d "${TARGET_BUILD_DIR}/${WRAPPER_NAME}" > /dev/null 2>&1; then
        codesign --force --timestamp=none --preserve-metadata=identifier,entitlements,flags,runtime \
            --sign "${EXPANDED_CODE_SIGN_IDENTITY:--}" "${TARGET_BUILD_DIR}/${WRAPPER_NAME}"
    fi
fi
