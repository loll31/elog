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

# git-revision.h is generated next to the objects so the source tree stays clean.
if [[ -d "${ELOG_SRC}/.git" ]]; then
    (cd "${ELOG_SRC}" && ./makegit) > "${WORK_DIR}/git-revision.h.tmp"
else
    echo '#define GIT_REVISION "unknown"' > "${WORK_DIR}/git-revision.h.tmp"
fi
if ! cmp -s "${WORK_DIR}/git-revision.h.tmp" "${WORK_DIR}/git-revision.h"; then
    mv "${WORK_DIR}/git-revision.h.tmp" "${WORK_DIR}/git-revision.h"
else
    rm "${WORK_DIR}/git-revision.h.tmp"
fi

SOURCES=(
    "${ELOG_SRC}/src/elogd.cxx"
    "${ELOG_SRC}/src/auth.cxx"
    "${ELOG_SRC}/src/history.cxx"
    "${ELOG_SRC}/src/crypt.cxx"
    "${ELOG_SRC}/mxml/mxml.cxx"
)

needs_build=0
[[ -f "${WORK_DIR}/elogd" ]] || needs_build=1
for file in "${SOURCES[@]}" "${ELOG_SRC}/src/elogd.h" "${ELOG_SRC}/src/history.h" "${WORK_DIR}/git-revision.h" "$0"; do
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
# BuildInfo.plist records the original ELOG version this build is based on and the
# version it was built from. Remotes are recognized by their address, not by their
# name: in a clone of a fork, "origin" is the fork and the original ELOG repository
# is often not a remote at all.
#
# - Original ELOG: ELOG_UPSTREAM_URL (default https://gitea.psi.ch/ritt/elog). The base
#   commit is the merge base with its default branch if it is a remote, otherwise with
#   the "master" branch of this repository, which mirrors the original ELOG.
# - This version: the remote of the current branch, otherwise "origin", otherwise any
#   remote that is not the original ELOG; the current branch, or the tag of a release.

UPSTREAM_URL="${ELOG_UPSTREAM_URL:-https://gitea.psi.ch/ritt/elog}"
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
info UpstreamURL "${UPSTREAM_URL}"

if git -C "${ELOG_SRC}" rev-parse --git-dir > /dev/null 2>&1; then
    GIT=(git -C "${ELOG_SRC}")

    upstream_remote=""
    fork_remote=""
    tracking="$("${GIT[@]}" rev-parse --abbrev-ref '@{u}' 2>/dev/null || true)"
    for remote in "${tracking%%/*}" origin $("${GIT[@]}" remote); do
        url="$("${GIT[@]}" remote get-url "${remote}" 2>/dev/null || true)"
        [[ -z "${url}" ]] && continue
        if [[ "$(web_url "${url}")" == "$(web_url "${UPSTREAM_URL}")" ]]; then
            upstream_remote="${remote}"
        elif [[ -z "${fork_remote}" ]]; then
            fork_remote="${remote}"
        fi
    done

    if [[ -n "${upstream_remote}" ]]; then
        upstream_ref="$("${GIT[@]}" rev-parse --abbrev-ref "${upstream_remote}/HEAD" 2>/dev/null ||
                        echo "${upstream_remote}/master")"
    else
        upstream_ref="${fork_remote:-origin}/master"
    fi
    base="$("${GIT[@]}" merge-base HEAD "${upstream_ref}" 2>/dev/null || true)"
    if [[ -n "${base}" ]]; then
        info UpstreamCommit "${base}"
        info UpstreamDate "$("${GIT[@]}" log -1 --format=%cs "${base}")"
        info ChangeCount "$("${GIT[@]}" rev-list --count --no-merges "${base}..HEAD")"
    fi

    [[ -n "${fork_remote}" ]] && info ForkURL "$(web_url "$("${GIT[@]}" remote get-url "${fork_remote}")")"
    branch="$("${GIT[@]}" rev-parse --abbrev-ref HEAD)"
    if [[ "${branch}" != "HEAD" ]]; then
        info ForkRef "${branch}"
        info ForkRefType branch
    else
        # detached HEAD, for example a clone of a release tag
        tag="$("${GIT[@]}" describe --tags --exact-match HEAD 2>/dev/null || true)"
        info ForkRef "${tag}"
        [[ -n "${tag}" ]] && info ForkRefType tag
    fi
    info ForkCommit "$("${GIT[@]}" rev-parse HEAD)"
    info ForkDate "$("${GIT[@]}" log -1 --format=%cs HEAD)"
    [[ -n "$("${GIT[@]}" status --porcelain --untracked-files=no)" ]] && info ForkModified "1"
fi

# Nested executables must be signed before Xcode signs the app bundle.
if [[ "${CODE_SIGNING_ALLOWED:-YES}" == "YES" ]]; then
    codesign --force --options runtime --timestamp=none \
        --sign "${EXPANDED_CODE_SIGN_IDENTITY:--}" "${BINARY_DEST}"
fi
