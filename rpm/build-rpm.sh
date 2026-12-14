#!/bin/bash
#
# Builds the ELOG RPMs (binary and source package) on an RPM based distribution
# (Rocky/Alma Linux, RHEL, Fedora), with SSL, LDAP, PAM and Kerberos support.
#
# Usage: rpm/build-rpm.sh [version [release]]
#
# Without arguments the version comes from tools/elog-version.sh: version 3.1.6 and
# release 38db190b_1 (original ELOG commit and build number) for the release tag
# v3.1.6-38db190b_1, release 38db190b_0.git<commit> for a commit without release tag.
#
# Requires: git, rpm-build, gcc-c++, make, openssl-devel, openldap-devel, pam-devel,
# krb5-devel. The files are written to rpm/out/RPMS and rpm/out/SRPMS.
#

set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "${ROOT}"

version="${1:-}"
release="${2:-}"
if [[ -z "${version}" ]]; then
    eval "$(tools/elog-version.sh)"
    version="${ELOG_VERSION}"
    if [[ -n "${TAG}" ]]; then
        release="${UPSTREAM_SHORT}_${BUILD_NUMBER}"
    else
        release="${UPSTREAM_SHORT:-unknown}_0.git$(git rev-parse --short=8 HEAD)"
    fi
fi
release="${release:-1}"
name="elog-${version}-${release}"
echo "Building ${name}"

[[ -f mxml/mxml.cxx ]] || { echo "error: the mxml submodule is missing (git submodule update --init)" >&2; exit 1; }

TOP="${ROOT}/rpm/out"
rm -rf "${TOP}"
mkdir -p "${TOP}"/{SOURCES,SPECS,BUILD,RPMS,SRPMS}

# source archive: the repository with the mxml submodule and the git revision, which
# the Makefile cannot determine without .git
STAGE="$(mktemp -d)"
git archive --prefix="${name}/" HEAD | tar -x -C "${STAGE}"
git -C mxml archive --prefix="${name}/mxml/" HEAD | tar -x -C "${STAGE}"
revision="$(git log -n 1 --pretty=format:'%ad - %h' --date=short)"
echo "#define GIT_REVISION \"${revision}\"" > "${STAGE}/${name}/src/git-revision.h"
tar -czf "${TOP}/SOURCES/${name}.tar.gz" -C "${STAGE}" "${name}"
rm -rf "${STAGE}"

sed "s/__GIT__/${revision}/" rpm/elog.spec.in > "${TOP}/SPECS/elog.spec"

rpmbuild -ba --define "_topdir ${TOP}" --define "elogver ${version}" --define "elogrel ${release}" \
    --with ssl --with ldap --with pam --with krb5 "${TOP}/SPECS/elog.spec"

find "${TOP}/RPMS" "${TOP}/SRPMS" -name '*.rpm' -print
