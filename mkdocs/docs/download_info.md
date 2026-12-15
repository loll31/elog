# ELOG download information

---

ELOG is distributed both as source code and as precompiled binaries for
various platforms. In addition to major versions, minor releases are
made containing bug fixes or some new and not yet completely debugged
code. This is usually the case if some user asks for some new features,
which are then implemented and sent to the user for testing. The minor
releases are named **`x.y.z-r`** where **`r`** is the release number. A
[web access](https://gitea.psi.ch/ritt/elog) to the source code
contains the complete development history of ELOG, plus the newest fixes
and features which might yet be in a release. To check out the GIT
repository, use:

`git clone https://gitea.psi.ch/ritt/elog --recursive`

No tags are used, so it is recommended to always use the newest release
from the "master" branch.

Building elogd requires the CMake system and is done in the traditional
way:

``` text
$ cd elog
$ mkdir build
$ cd build
$ cmake ..
$ make
```

This will put the executables **`elogd`** and **`elog`** into the build
directory, from where they can be moved to a system directory like
**`/usr/local/sbin/elogd`**

News for each version can be seen in the
[changelog](http://elog.psi.ch/elog/download/ChangeLog)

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
**`build-win`**. They are linked statically and run on Windows 10 and 11
without any additional DLLs. For 32-bit Windows, use the toolchain file
**`cmake/mingw-w64-i686.cmake`** instead.

For https support, OpenSSL has to be built for MinGW-w64 as well (or use
**`packaging/dist-windows.sh`**, see below). Then
replace **`-DUSE_SSL=OFF`** by
**`-DOPENSSL_ROOT_DIR=/path/to/openssl-mingw64`**. Without
**`-DUSE_SSL=OFF`** or an OpenSSL for MinGW-w64, CMake stops with the
error "Could NOT find OpenSSL".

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

The packages end up in **`build/dist`**:

- **`elog-<version>-Source.tar.gz`**
- **`elog<version>.exe`**: the Windows installer, with OpenSSL linked
  statically. **`packaging/dist-windows.sh`** downloads OpenSSL once,
  checks its SHA-256 checksum and builds it for MinGW-w64.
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
enabled in the machine (**`limactl edit <name> --rosetta`**). Without
Rosetta, qemu is used, under which the cmake of AlmaLinux 9 crashes. **`-DELOG_DIST_WINDOWS=OFF`** or
**`-DELOG_DIST_LINUX=OFF`** skips the Windows installer or the Linux
packages.

## Binary packages

Various binary packages are kept in a separate [download repository](https://elog.psi.ch/elog/download/).

## Windows Binaries

The windows binaries are distributed with an automatic
[installer](http://elog.psi.ch/elog/download/windows/elog-latest.exe).
Execute the installer to install ELOG and to register the elogd server
as a windows service. Previous windows versions can be found
[here](http://elog.psi.ch/elog/download/windows/).
