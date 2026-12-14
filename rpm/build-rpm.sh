#!/bin/bash
#
# Builds the ELOG RPMs (binary and source package) on an RPM based distribution
# (Rocky/Alma Linux, RHEL, Fedora), with SSL, LDAP, PAM and Kerberos support.
#
# Usage: rpm/build-rpm.sh [version [release]]
#
# Without arguments the version comes from the tag of the current commit
# (v3.1.6-mac.1 -> version 3.1.6, release mac.1), or is the ELOG version with
# release 0.<date>git<commit> for a commit without tag.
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
    tag="$(git describe --tags --exact-match HEAD 2>/dev/null || true)"
    if [[ "${tag}" =~ ^v([0-9][0-9.]*)-(.+)$ ]]; then
        version="${BASH_REMATCH[1]}"
        release="${BASH_REMATCH[2]//-/.}"
    else
        version="$(sed -n 's/^#define VERSION "\(.*\)"/\1/p' src/elog-version.h)"
        release="0.$(date +%Y%m%d)git$(git rev-parse --short HEAD)"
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
