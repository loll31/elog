# ELOG download information

---

ELOG is distributed both as source code and as precompiled binaries for
various platforms. The current version is **3.1.6**. Bug fixes and new
features, which are sometimes implemented at the request of a user and
sent to that user for testing, go directly into the git repository. The
binary packages are named **`x.y.z-r`**, where **`r`** is the release
number of the package. The
[web access](https://gitea.psi.ch/ritt/elog) to the source code
contains the complete development history of ELOG, plus the newest fixes
and features which might not yet be in a release. To check out the git
repository, use:

`git clone https://gitea.psi.ch/ritt/elog --recursive`

The option **`--recursive`** also checks out the **`mxml`** library,
which is included as a git submodule. Releases are tagged from version
3.2.0 on (for example **`v3.2.0`**). The "master" branch contains the
newest fixes and features.

Building elogd requires a C++ compiler and [CMake](https://cmake.org)
and is done in the usual way:

``` text
$ cd elog
$ cmake -S . -B build
$ cmake --build build
```

This puts the executables **`elogd`** and **`elog`** into the directory
**`build`**, from where they can be moved to a system directory like
**`/usr/local/sbin/elogd`**, or installed together with all other files
with **`sudo cmake --install build`**. See the
[Administrator's Guide](adminguide.md#installation-from-the-source-code)
for the build options and the installation.

News for each version can be seen in the
[changelog](https://gitea.psi.ch/ritt/elog/src/branch/master/ChangeLog.md).

## Building the Windows version

The Windows executables are built with the
[MinGW-w64](https://www.mingw-w64.org) compiler, which can cross-compile
them on macOS or Linux. First install the compiler:

``` text
$ brew install mingw-w64          # macOS
$ sudo apt install mingw-w64      # Debian, Ubuntu
```

Then build ELOG with the toolchain file for 64-bit Windows:

``` text
$ cd elog
$ cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake -DUSE_SSL=OFF
$ cmake --build build-win
```

This creates **`elogd.exe`** and **`elog.exe`** in the directory
**`build-win`**. The C and C++ runtime libraries are linked statically,
so they run on Windows 10 and 11 without any additional DLLs. For 32-bit Windows, use the toolchain file
**`cmake/mingw-w64-i686.cmake`** instead.

For https support, OpenSSL has to be built for MinGW-w64 as well (or use
**`packaging/dist-windows.sh`**, see below). Then replace
**`-DUSE_SSL=OFF`** with
**`-DOPENSSL_ROOT_DIR=/path/to/openssl-mingw64`**.

!!! note
    Without **`-DUSE_SSL=OFF`** or an OpenSSL for MinGW-w64, CMake stops
    with the error "Could NOT find OpenSSL".

The Windows installer is created from the executables with
[NSIS](https://nsis.sourceforge.io):

``` text
$ brew install makensis           # macOS
$ sudo apt install nsis           # Debian, Ubuntu
$ makensis -DVERSION=<version> elog.nsi
```

This creates **`elog<version>.exe`**. If the executables are not in
**`build-win`**, add **`-DBUILD_DIR=<dir>`**. If **`makensis`** aborts
with "*std::bad_alloc*" on macOS, the shell has no locale set; start it
with **`LC_ALL=en_US.UTF-8 makensis ...`**.

## Building all packages on macOS

On macOS, one command creates the source archive, the Windows installer
and RPM and Debian packages for Intel (x86_64) and ARM (aarch64) Linux:

``` text
$ brew install mingw-w64 makensis lima
$ cd elog
$ cmake -S . -B build
$ cmake --build build --target dist
```

The packages end up in **`build/dist`** (for version 3.1.6 and
release 1, for example **`elog-3.1.6-1.el9.x86_64.rpm`** and
**`elog_3.1.6-1_amd64.deb`**):

- **`elog-<version>-Source.tar.gz`**
- **`elog<version>.exe`**: the Windows installer, with OpenSSL linked
  statically. **`packaging/dist-windows.sh`** downloads OpenSSL once,
  checks its SHA-256 checksum and builds it for MinGW-w64 (this needs
  **`perl`**).
- **`elog-<version>-<release>.el9.x86_64.rpm`** and
  **`.aarch64.rpm`**: built on AlmaLinux 9, for Red Hat, Rocky and Alma 9
- **`elog_<version>-<release>_amd64.deb`** and **`_arm64.deb`**: built
  on Debian 12, also for Ubuntu 22.04 and later

**`packaging/dist-linux.sh`** builds the Linux packages in containers in
a [Lima](https://lima-vm.io) virtual machine, by default the one named
**`radiaweb-dist`**; another can be chosen with the environment variable
**`ELOG_LIMA_INSTANCE`**. A missing machine is created with Debian 12,
and a machine that was stopped is stopped again afterwards. On Apple
silicon, the x86_64 packages are built with Rosetta, which has to be
enabled in the machine (**`limactl edit <name> --rosetta`**).

!!! warning
    Without Rosetta, qemu is used, under which the cmake of AlmaLinux 9
    crashes, so the x86_64 RPM package cannot be built.

**`-DELOG_DIST_WINDOWS=OFF`** or **`-DELOG_DIST_LINUX=OFF`** in the
first cmake command skips the Windows installer or the Linux packages.

## Binary packages

Each release on the [releases](https://gitea.psi.ch/ritt/elog/releases) page contains the source archive,
the Windows installer and the RPM and Debian packages for Intel (x86_64)
and ARM (aarch64) Linux. Versions up to 3.1.6 are in the old
[download area](https://elog.psi.ch/elog/download/).

## Windows Binaries

The Windows binaries are distributed with an automatic
installer, **`elog<version>.exe`**, which is part of the
[latest release](https://gitea.psi.ch/ritt/elog/releases/latest).
Execute the installer to install ELOG and to register the elogd server
as a Windows service. Previous Windows versions are on the
[releases](https://gitea.psi.ch/ritt/elog/releases) page, those up to 3.1.6 in the old
[download area](https://elog.psi.ch/elog/download/windows/).
