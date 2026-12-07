#!/bin/sh
# bobris: build GNU binutils 2.34 for tic54x-coff with our patch
# (tools/binutils-tic54x.patch) into ./binutils. Used by ASM=gnu
# (tools/gas54.py).
#
#   tools/build-binutils.sh            (run in the firmware folder)
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
VER=2.34
SHA=f00b0e8803dc9bab1e2165bd568528135be734df3fabf8d0161828cd56028952
WORK=$ROOT/work_binutils
mkdir -p "$WORK"
cd "$WORK"
[ -f binutils-$VER.tar.xz ] || curl -sSfLO https://ftp.gnu.org/gnu/binutils/binutils-$VER.tar.xz
echo "$SHA  binutils-$VER.tar.xz" | sha256sum -c -
rm -rf binutils-$VER build
tar xf binutils-$VER.tar.xz
patch -d binutils-$VER -p1 < "$ROOT/tools/binutils-tic54x.patch"
mkdir build
cd build
../binutils-$VER/configure --target=tic54x-coff --prefix="$ROOT/binutils" \
    --disable-nls --disable-werror --disable-gdb --disable-sim --disable-gprof > configure.log
make -j"$(nproc)" all-gas all-ld all-binutils > make.log
make install-gas install-ld install-binutils > install.log
echo "binutils $VER (tic54x-coff, patched) in $ROOT/binutils"
