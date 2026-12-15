# syntax=docker/dockerfile:1
#
# ELOG server with LDAP authentication, on Debian (minideb), built from the sources of this
# repository: ELOG 3.2 with the version history of the entries and the SSL certificate options.
#
# Build from the root of the repository:
#
#   docker build -f docker/Dockerfile -t elog-ldap .
#
# Build arguments:
#   ELOG_VERSION    version shown in /etc/elogd.version (tools/elog-version.sh)
#   ELOG_REVISION   revision shown by elogd, "<date> - <commit>" (the .git directory is not
#                   part of the build context)
#   MAX_N_LIST      maximum number of options of an attribute (ELOG default: 100)
#   TEXT_SIZE       maximum size of the text of an entry in bytes (ELOG default: 250000)
#   CPU_FLAGS       compiler flags for x86_64: by default the binary runs on older CPUs
#                   without AVX (e.g. Intel Celeron J3455); not used for other architectures

ARG DEBIAN=trixie

FROM bitnami/minideb:${DEBIAN} AS builder

ARG MAX_N_LIST=500
ARG TEXT_SIZE=500000
ARG CPU_FLAGS="-march=core2 -mno-avx -mno-avx2 -mno-fma -msse4.1 -msse4.2 -mno-bmi -mno-bmi2"
ARG ELOG_REVISION=""
ARG TARGETARCH

RUN install_packages g++ make cmake libldap-dev libssl-dev

WORKDIR /builddir
COPY . .

# - larger limits for attribute options and entry texts
# - shell commands ("Execute new", -x) run with bash instead of sh
# - revision shown by elogd (cmake/git-revision.cmake keeps an existing git-revision.h
#   outside a git checkout)
RUN set -e; \
    sed -i "s/^#define MAX_N_LIST .*/#define MAX_N_LIST      ${MAX_N_LIST}/" src/elogd.h; \
    sed -i "s/^#define TEXT_SIZE .*/#define TEXT_SIZE    ${TEXT_SIZE}/" src/elogd.h; \
    sed -i 's|"/bin/sh -c |"/bin/bash -c |' src/elogd.cxx; \
    grep -q "^#define MAX_N_LIST *${MAX_N_LIST}$" src/elogd.h; \
    grep -q "^#define TEXT_SIZE *${TEXT_SIZE}$" src/elogd.h; \
    grep -q '"/bin/bash -c ' src/elogd.cxx; \
    echo "#define GIT_REVISION \"${ELOG_REVISION}\"" > src/git-revision.h

# SSL and LDAP: cmake stops if a library is missing (find_package REQUIRED)
RUN set -e; \
    flags=""; \
    if [ "${TARGETARCH:-amd64}" = "amd64" ]; then flags="${CPU_FLAGS}"; fi; \
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS="${flags}" \
          -DUSE_SSL=ON -DUSE_LDAP=ON; \
    cmake --build build --parallel "$(nproc)"; \
    DESTDIR=/staging cmake --install build; \
    mkdir -p /staging/usr/local/elog/ssl; \
    cp ssl/server.crt ssl/server.key /staging/usr/local/elog/ssl/

# elogd must be linked with the LDAP and SSL libraries
RUN set -e; \
    ldd /staging/usr/local/sbin/elogd | tee /tmp/ldd.txt; \
    grep -q libldap /tmp/ldd.txt || { echo "error: elogd is built without LDAP" >&2; exit 1; }; \
    grep -q libssl /tmp/ldd.txt || { echo "error: elogd is built without SSL" >&2; exit 1; }


FROM bitnami/minideb:${DEBIAN}

ARG ELOG_VERSION=""

LABEL org.opencontainers.image.title="elog-ldap" \
      org.opencontainers.image.description="ELOG electronic logbook with LDAP authentication and version history" \
      org.opencontainers.image.source="https://github.com/loll31/elog" \
      org.opencontainers.image.licenses="GPL-3.0-or-later" \
      org.opencontainers.image.version="${ELOG_VERSION}"

RUN install_packages bash imagemagick ghostscript openssl ca-certificates libldap2

# Thumbnails of PDF and PostScript attachments: ImageMagick converts them with Ghostscript,
# but the security policy of Debian forbids these formats. They are allowed again (only
# logged-in users can upload attachments), and a test PDF must convert, or the build stops.
RUN set -e; \
    for policy in /etc/ImageMagick-*/policy.xml; do \
        [ -f "${policy}" ] || continue; \
        sed -i -E '/domain="coder"/{/PDF|"PS"|EPS/d}' "${policy}"; \
    done; \
    convert=$(command -v magick || command -v convert); \
    gs -q -sDEVICE=pdfwrite -o /tmp/test.pdf -c "showpage"; \
    "${convert}" "/tmp/test.pdf[0]" -thumbnail 100 /tmp/test.png; \
    test -s /tmp/test.png; \
    rm /tmp/test.pdf /tmp/test.png; \
    echo "PDF thumbnails OK with ${convert}"

COPY --from=builder /staging/usr/local/elog/ /usr/local/elog/
COPY --from=builder /staging/usr/local/sbin/elogd /usr/local/sbin/elogd
COPY --from=builder /staging/usr/local/bin/elog /usr/local/bin/elog

# default configuration, replaced by a bind mount in production
COPY docker/elogd.cfg /usr/local/elog/elogd.cfg

# elog user with a fixed id, so that mounted files can be given to it (chown 1031)
RUN addgroup --gid 1031 elog && \
    adduser --uid 1031 --gid 1031 --disabled-password --gecos "" --no-create-home elog && \
    cd /usr/local/elog && \
    chown elog:elog elogd.cfg && \
    chown -R elog:elog logbooks && \
    echo "${ELOG_VERSION}" > /etc/elogd.version

EXPOSE 8080

# Debug:
# CMD ["/usr/local/sbin/elogd", "-v", "3", "-p", "8080", "-c", "/usr/local/elog/elogd.cfg"]
CMD ["/usr/local/sbin/elogd", "-p", "8080", "-c", "/usr/local/elog/elogd.cfg"]
