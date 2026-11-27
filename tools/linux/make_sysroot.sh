#!/bin/sh
# make_sysroot.sh <dir> - an i386 (32-bit x86) sysroot for the Linux build, without root rights (docs/linux_port.md).
#
# Downloads the distribution's i386 packages (Debian / Ubuntu: apt with a private state directory; the host's apt
# configuration and dpkg database are not touched) and unpacks them into <dir>. Point the build at it with
# SK8_LINUX_SYSROOT=<dir>. Test runs on the build machine: LD_LIBRARY_PATH=<dir>/usr/lib/i386-linux-gnu and
# VK_DRIVER_FILES=<an ICD json whose library_path points into the sysroot> (lavapipe: libvulkan_lvp.so).
set -e
R=${1:?usage: make_sysroot.sh <dir>}
SUITE=${SUITE:-$(. /etc/os-release && echo "$VERSION_CODENAME")}
A=${APT32_DIR:-$HOME/.cache/sk8-apt32-$SUITE}
MIRROR=${MIRROR:-http://archive.ubuntu.com/ubuntu}
# the GCC runtime version of that suite (jammy / 22.04: 12, noble / 24.04: 14, resolute / 26.04: 15)
GCCV=${GCCV:-$(case "$SUITE" in jammy) echo 12;; noble) echo 14;; *) echo 15;; esac)}
mkdir -p "$A/state/lists/partial" "$A/cache/archives/partial" "$A/etc/preferences.d" "$A/etc/apt.conf.d" "$R"
: > "$A/status"
cat > "$A/sources.list" <<EOF
deb [arch=i386 signed-by=/usr/share/keyrings/ubuntu-archive-keyring.gpg] $MIRROR $SUITE main universe
deb [arch=i386 signed-by=/usr/share/keyrings/ubuntu-archive-keyring.gpg] $MIRROR $SUITE-updates main universe
deb [arch=i386 signed-by=/usr/share/keyrings/ubuntu-archive-keyring.gpg] $MIRROR $SUITE-security main universe
EOF
O="-o Dir::State=$A/state -o Dir::State::status=$A/status -o Dir::Cache=$A/cache -o Dir::Etc::sourcelist=$A/sources.list
   -o Dir::Etc::sourceparts=- -o Dir::Etc::preferencesparts=$A/etc/preferences.d -o Dir::Etc::parts=$A/etc/apt.conf.d
   -o APT::Architecture=i386 -o APT::Architectures::=i386 -o Debug::NoLocking=1"
apt-get $O update
# build: C/C++ runtime + headers, Vulkan loader, SDL3's optional backends (X11, Wayland, audio, udev, dbus);
# test runs: Mesa's Vulkan drivers (lavapipe)
apt-get $O -y --download-only install libc6-dev libstdc++-$GCCV-dev libgcc-$GCCV-dev libvulkan-dev mesa-vulkan-drivers \
    libx11-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libxss-dev libxfixes-dev libwayland-dev \
    libxkbcommon-dev libdecor-0-dev libpulse-dev libasound2-dev libpipewire-0.3-dev libudev-dev libdbus-1-dev libegl-dev
for d in "$A"/cache/archives/*.deb; do dpkg -x "$d" "$R"; done
# absolute symlinks inside the root (e.g. usr/lib/i386-linux-gnu/libm.so -> /lib/...) point into the host: make them
# relative to the root
find "$R" -type l -lname '/*' | while read -r l; do t=$(readlink "$l"); ln -sfn "$R$t" "$l"; done
echo "sysroot: $R ($(ls "$A"/cache/archives/*.deb | wc -l) packages)"
