#!/bin/bash
#
# Builds the ELOG RPM on an RPM based distribution (Rocky/Alma Linux, RHEL, Fedora) with
# the CMake packaging of the original ELOG ("dist" target, CPack), with SSL, LDAP, PAM and
# Kerberos support.
#
# The package version is the ELOG version and the release comes from tools/elog-version.sh:
# 38db190b_1 (original ELOG commit and build number) for the release tag v3.1.6-38db190b_1.
# A commit without release tag gets the number of the next release followed by ~git<commit>
# (38db190b_2~git1a2b3c4d), which RPM orders before that release. The distribution is
# appended (elog-3.1.6-38db190b_1.el9.x86_64.rpm).
#
# Requires: git, cmake, make, gcc-c++, rpm-build, openssl-devel, openldap-devel, pam-devel,
# krb5-devel. The RPM is written to build/rpm.
#

set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "${ROOT}"
[[ -f mxml/mxml.cxx ]] || { echo "error: the mxml submodule is missing (git submodule update --init)" >&2; exit 1; }

eval "$(tools/elog-version.sh)"
if [[ -n "${TAG}" ]]; then
    release="${UPSTREAM_SHORT}_${BUILD_NUMBER}"
else
    release="${UPSTREAM_SHORT:-unknown}_${BUILD_NUMBER}~git$(git rev-parse --short=8 HEAD)"
fi
echo "Building elog ${ELOG_VERSION}-${release}"

BUILD="${ROOT}/build/rpm"
rm -rf "${BUILD}"
cmake -S "${ROOT}" -B "${BUILD}" -DCMAKE_BUILD_TYPE=Release -DELOG_RELEASE="${release}" \
    -DUSE_SSL=ON -DUSE_LDAP=ON -DUSE_KRB5=ON -DUSE_PAM=ON
cmake --build "${BUILD}" --parallel "$(nproc 2>/dev/null || echo 2)"
cmake --build "${BUILD}" --target dist

find "${BUILD}" -maxdepth 1 -name '*.rpm' -print
