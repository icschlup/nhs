#!/bin/sh
# Run in disposable amd64 Debian bookworm with gcc, g++, make, python3,
# gcc-aarch64-linux-gnu, g++-aarch64-linux-gnu, libc6-dev-arm64-cross.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
cd "$work"
cp "$here/upstream/nut-2.8.5.tar.gz" nut.tar.gz
echo '18bf32e59eb764b13da3c4fa70384926d7fa584cb31d2fe7f137a570633eeec1  nut.tar.gz' | sha256sum -c -
tar xzf nut.tar.gz
python3 "$here/extend.py" nut-2.8.5
cmp "$here/adapted/gamatronic.c" nut-2.8.5/drivers/gamatronic.c
mkdir arm
cd arm
../nut-2.8.5/configure --build=x86_64-linux-gnu --host=aarch64-linux-gnu --prefix=/usr --datadir=/usr/share/nut --sysconfdir=/etc/nut --with-drvpath=/usr/libexec/nut --with-drivers=gamatronic --without-docs --without-usb --without-ssl --without-snmp --without-modbus --without-neon --without-avahi --without-libltdl --without-python --without-systemd
make -j2 -C common
make -j2 -C drivers gamatronic
aarch64-linux-gnu-strip -o "$here/addon/gamatronic" drivers/gamatronic
echo "Sources and build files: $work"
