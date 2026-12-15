#!/bin/sh
# Creates the RPM (AlmaLinux 9, for RHEL/Rocky/Alma 9) and Debian (Debian 12,
# also for Ubuntu 22.04 and later) packages for x86_64 and aarch64 on macOS.
# Called by "make dist" on macOS (see CMakeLists.txt), or by hand:
#   sh packaging/dist-linux.sh <build dir> <version>
#
# Needs Lima (brew install lima). The packages are built in containers in a
# Lima VM, by default the one of RadiaWeb (ELOG_LIMA_INSTANCE=radiaweb-dist).
# A missing VM is created with Debian 12 and Rosetta, which runs the x86_64
# containers. Without Rosetta, qemu-user-static is installed in the VM, but
# the cmake of AlmaLinux 9 crashes under qemu, so the x86_64 RPM then fails.
# A VM started here is stopped again.
set -eu

build_root=$1
version=$2
jobs=${CMAKE_BUILD_PARALLEL_LEVEL:-4}
instance=${ELOG_LIMA_INSTANCE:-radiaweb-dist}
root=$(pwd)

if ! command -v limactl >/dev/null 2>&1; then
    echo "Install Lima with 'brew install lima' to build Linux packages on macOS." >&2
    exit 1
fi

guest() {
    limactl shell --workdir /tmp "$instance" "$@"
}

stage=
guest_stage=
stop_vm=false
cleanup() {
    result=$?
    if [ -n "$guest_stage" ]; then
        guest rm -rf -- "$guest_stage" || true
    fi
    if [ -n "$stage" ]; then
        rm -rf -- "$stage" || true
    fi
    if [ "$stop_vm" = true ] && ! limactl stop "$instance"; then
        [ "$result" -eq 0 ] && result=1
    fi
    exit "$result"
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

status=$(limactl list --format '{{.Name}} {{.Status}}' | awk -v i="$instance" '$1 == i { print $2 }')
case "$status" in
    Running) ;;
    '')
        limactl start --yes --name="$instance" --vm-type=vz --mount-none \
            --containerd=system --rosetta --disk=16 template:debian-12
        stop_vm=true
        ;;
    *)
        limactl start --yes "$instance"
        stop_vm=true
        ;;
esac

# run containers of the other architecture with Rosetta or qemu
case "$(guest dpkg --print-architecture)" in
    arm64) foreign=qemu-x86_64 ;;
    amd64) foreign=qemu-aarch64 ;;
    *) echo "The Lima VM must be arm64 or amd64." >&2; exit 1 ;;
esac
if [ "$foreign" = qemu-x86_64 ] && guest grep -qx enabled /proc/sys/fs/binfmt_misc/rosetta 2>/dev/null; then
    echo "Running x86_64 containers with Rosetta"
else
    guest sudo flock /run/lock/elog-dist-binfmt sh -ec '
        entry="/proc/sys/fs/binfmt_misc/$1"
        if ! grep -q "^flags: .*F" "$entry" 2>/dev/null; then
            apt-get update
            apt-get install -y --no-install-recommends qemu-user-static binfmt-support
            modprobe binfmt_misc
            systemctl restart binfmt-support
        fi
        grep -qx enabled "$entry"
    ' elog-dist "$foreign"
fi

# sources of the working tree (tracked, submodule and new files), without the host repository
mkdir -p "$build_root/package" "$build_root/dist"
stage=$(mktemp -d "$build_root/package/linux.XXXXXXXX")
(cd src && ../makegit > git-revision.h.tmp && mv git-revision.h.tmp git-revision.h)
{ git ls-files --recurse-submodules; git ls-files -o --exclude-standard; echo src/git-revision.h; } |
    while read -r f; do [ -f "$f" ] && echo "$f"; done |
    COPYFILE_DISABLE=1 tar --no-xattrs -czf "$stage/source.tar.gz" -T -
guest_stage=$(guest mktemp -d /tmp/elog-dist.XXXXXXXX)
limactl copy "$stage/source.tar.gz" "$instance:$guest_stage/"

build() {
    image=$1 arch=$2 generator=$3 setup=$4
    echo "Building $generator package for $arch in $image"
    guest sudo nerdctl run --rm --platform "linux/$arch" --volume "$guest_stage:/dist" "$image" \
        sh -ec '
            eval "$1"
            mkdir /tmp/elog && cd /tmp/elog
            tar -xzf /dist/source.tar.gz
            cmake -S . -B build -DCMAKE_BUILD_TYPE=Release >/dev/null
            cmake --build build --parallel "$3" -- --no-print-directory
            cd build
            cpack -G "$2" -B pkg >/dev/null
            install -m 0644 pkg/*.rpm pkg/*.deb /dist/ 2>/dev/null || true
        ' elog-dist "$setup" "$generator" "$jobs"
}

rpm_setup='dnf -y -q install gcc-c++ make cmake rpm-build openssl-devel >/dev/null'
deb_setup='export DEBIAN_FRONTEND=noninteractive; apt-get update -qq; apt-get install -y -qq --no-install-recommends build-essential cmake dpkg-dev file libssl-dev >/dev/null'
for arch in amd64 arm64; do
    build docker.io/library/almalinux:9 $arch RPM "$rpm_setup"
    build docker.io/library/debian:bookworm-slim $arch DEB "$deb_setup"
done

files=$(guest sh -c "cd $guest_stage && ls *.rpm *.deb")
for f in $files; do
    limactl copy "$instance:$guest_stage/$f" "$build_root/dist/"
    echo "Created $build_root/dist/$f"
done
count=$(echo "$files" | wc -w)
if [ "$count" -ne 4 ]; then
    echo "Expected 4 Linux packages, got $count" >&2
    exit 1
fi
