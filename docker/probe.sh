#!/bin/sh
set -e
if command -v dnf >/dev/null 2>&1; then PM=dnf; else PM=yum; fi
echo "PM=$PM"
$PM -y install gcc gcc-c++ make cmake ninja-build perl python3 curl tar xz unzip pkgconf-pkg-config fontconfig-devel freetype-devel > /tmp/install.log 2>&1 || { tail -40 /tmp/install.log; exit 1; }
gcc --version | head -1
g++ --version | head -1
cmake --version | head -1
ninja --version
echo PROBE_OK
