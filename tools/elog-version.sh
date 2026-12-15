#!/bin/bash
#
# Version of this ELOG build: <ELOG version>-<original ELOG commit>_<build number>,
# for example 3.1.6-38db190b_1.
#
# - ELOG version: src/elog-version.h
# - original ELOG commit: the last commit of the original ELOG contained in HEAD (merge
#   base with the default branch of https://gitea.psi.ch/ritt/elog if it is a remote,
#   otherwise with the "master" branch of this repository, which mirrors it)
# - build number: release counter on this original commit, given by the tag of HEAD
#   (v3.1.6-38db190b_2 -> 2), starting at 1. A commit without release tag gets the number
#   of the next release on its original commit (TAG is then empty).
#
# Prints shell assignments, to be used with:  eval "$(tools/elog-version.sh)"
#   ELOG_VERSION UPSTREAM_URL UPSTREAM_COMMIT UPSTREAM_SHORT BUILD_NUMBER VERSION TAG
#   UPSTREAM_REMOTE FORK_REMOTE
# ELOG_UPSTREAM_URL overrides the address of the original ELOG.
#

set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
UPSTREAM_URL="${ELOG_UPSTREAM_URL:-https://gitea.psi.ch/ritt/elog}"
GIT=(git -C "${ROOT}")

# git@host:user/repo.git or https://host/user/repo.git -> https://host/user/repo
web_url() {
    sed -E -e 's#^git@([^:]+):#https://\1/#' -e 's#^ssh://git@#https://#' -e 's#\.git$##' -e 's#/$##' <<< "$1"
}

ELOG_VERSION="$(sed -n 's/^#define VERSION "\(.*\)"/\1/p' "${ROOT}/src/elog-version.h")"

# remotes are recognized by their address: in a clone of a fork, "origin" is the fork
UPSTREAM_REMOTE=""
FORK_REMOTE=""
tracking="$("${GIT[@]}" rev-parse --abbrev-ref '@{u}' 2>/dev/null || true)"
for remote in "${tracking%%/*}" origin $("${GIT[@]}" remote); do
    url="$("${GIT[@]}" remote get-url "${remote}" 2>/dev/null || true)"
    [[ -z "${url}" ]] && continue
    if [[ "$(web_url "${url}")" == "$(web_url "${UPSTREAM_URL}")" ]]; then
        UPSTREAM_REMOTE="${remote}"
    elif [[ -z "${FORK_REMOTE}" ]]; then
        FORK_REMOTE="${remote}"
    fi
done

if [[ -n "${UPSTREAM_REMOTE}" ]]; then
    upstream_ref="$("${GIT[@]}" rev-parse --abbrev-ref "${UPSTREAM_REMOTE}/HEAD" 2>/dev/null ||
                    echo "${UPSTREAM_REMOTE}/master")"
elif [[ -n "${FORK_REMOTE}" ]] && "${GIT[@]}" rev-parse --verify -q "${FORK_REMOTE}/master" > /dev/null; then
    upstream_ref="${FORK_REMOTE}/master"
else
    upstream_ref="master"
fi
UPSTREAM_COMMIT="$("${GIT[@]}" merge-base HEAD "${upstream_ref}" 2>/dev/null || true)"
UPSTREAM_SHORT="${UPSTREAM_COMMIT:0:8}"

# release tag of HEAD for this ELOG version and original commit; without one, the number of
# the next release on this original commit (1 for the first one)
TAG=""
BUILD_NUMBER=""
pattern="^v${ELOG_VERSION//./\\.}-${UPSTREAM_SHORT}_([0-9]+)$"
for tag in $("${GIT[@]}" tag --points-at HEAD); do
    if [[ "${tag}" =~ ${pattern} ]]; then
        TAG="${tag}"
        BUILD_NUMBER="${BASH_REMATCH[1]}"
    fi
done
if [[ -z "${TAG}" ]]; then
    last=0
    for tag in $("${GIT[@]}" tag --list "v${ELOG_VERSION}-${UPSTREAM_SHORT}_*"); do
        [[ "${tag}" =~ ${pattern} ]] && (( 10#${BASH_REMATCH[1]} > last )) && last=$(( 10#${BASH_REMATCH[1]} ))
    done
    BUILD_NUMBER=$(( last + 1 ))
fi
VERSION="${ELOG_VERSION}-${UPSTREAM_SHORT:-unknown}_${BUILD_NUMBER}"

for name in ELOG_VERSION UPSTREAM_URL UPSTREAM_COMMIT UPSTREAM_SHORT BUILD_NUMBER VERSION TAG \
            UPSTREAM_REMOTE FORK_REMOTE; do
    printf '%s=%q\n' "${name}" "${!name}"
done
