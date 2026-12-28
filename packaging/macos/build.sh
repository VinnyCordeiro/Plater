#!/usr/bin/env bash
# Cross-compiles Plater for Apple Silicon Macs on x86_64 Linux, with OSXCross,
# the OSXCross Open SDK (no Apple files) and Qt 5 from conda-forge.
#
# Run from the repository root:   bash packaging/macos/build.sh
# Needs: clang lld llvm cmake git curl xz-utils bzip2 python3
# Result: plater-macos-arm64.tar.gz
set -euo pipefail

OSXCROSS_COMMIT=76d9dc15fec98fb87ec3dab9701251a8a37f3bd7
SDK=MacOSX14.3-open-sdk-c5f472a.tar.xz
SDK_SHA256=3c8cfd53c23c0064bd89212228be84428eb58729f7c4358d97069283d07f250a
MICROMAMBA=micromamba-2.3.3-0.tar.bz2
MICROMAMBA_SHA256=e7274528ceb9c20d048a428d6c22d7e02e268f8ffb762c4c365422347c8b8ba2
QT=5.15.15
RCODESIGN=0.29.0

root=$PWD
work=${WORK_DIR:-$root/build-macos}
mkdir -p "$work"
export PATH=${LLVM_BIN:-/usr/lib/llvm-18/bin}:$PATH

# 1. OSXCross with the Open SDK
if [ ! -x "$work/target/bin/osxcross-conf" ]; then
    git init -q "$work/osxcross"
    git -C "$work/osxcross" fetch -q --depth 1 https://github.com/tpoechtrager/osxcross "$OSXCROSS_COMMIT"
    git -C "$work/osxcross" checkout -q FETCH_HEAD
    curl -fsSL -o "$work/osxcross/tarballs/$SDK" \
        "https://github.com/tpoechtrager/osxcross-open-sdk/releases/download/c5f472a/$SDK"
    echo "$SDK_SHA256  $work/osxcross/tarballs/$SDK" | sha256sum -c -
    (cd "$work/osxcross" && UNATTENDED=1 BUILD_FLAVOR=llvm ENABLE_ARCHS=arm64 \
        DEFAULT_DEPLOYMENT_TARGET=11.0 TARGET_DIR="$work/target" ./build.sh)
fi
export PATH=$work/target/bin:$PATH

# 2. Qt: macOS libraries to link against, Linux moc/uic/rcc to run here
export MAMBA_ROOT_PREFIX=$work/conda
curl -fsSL -o "$work/$MICROMAMBA" "https://conda.anaconda.org/conda-forge/linux-64/$MICROMAMBA"
echo "$MICROMAMBA_SHA256  $work/$MICROMAMBA" | sha256sum -c -
tar -xjf "$work/$MICROMAMBA" -C "$work" bin/micromamba
mamba=$work/bin/micromamba
[ -d "$work/qt-mac" ] || CONDA_OVERRIDE_OSX=11.0 "$mamba" create -y -q --platform osx-arm64 \
    -p "$work/qt-mac" -c conda-forge --override-channels "qt-main=$QT"
[ -d "$work/qt-host" ] || "$mamba" create -y -q \
    -p "$work/qt-host" -c conda-forge --override-channels "qt-main=$QT"

# 3. Build
"$work"/target/bin/arm64-apple-darwin*-cmake -S "$root" -B "$work/build" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$work/qt-mac" \
    -DCMAKE_FIND_ROOT_PATH="$work/qt-mac" \
    -DCMAKE_PROJECT_INCLUDE_BEFORE="$root/packaging/macos/qt-host-tools.cmake" \
    -DQT_HOST_BINS="$work/qt-host/bin" \
    -DCMAKE_CXX_FLAGS="-I$root/packaging/macos/glu"
cmake --build "$work/build" --parallel "$(nproc)"

# 4. Bundle, sign (ad hoc, which Apple Silicon requires) and pack
rm -rf "$work/dist"
mkdir -p "$work/dist"
cp -R "$work/build/gui/plater-gui.app" "$work/dist/"
python3 packaging/macos/bundle.py "$work/dist/plater-gui.app" "$work/qt-mac" "$work/conda/pkgs"

name=apple-codesign-$RCODESIGN-x86_64-unknown-linux-musl
base=https://github.com/indygreg/apple-platform-rs/releases/download/apple-codesign%2F$RCODESIGN
curl -fsSL -o "$work/$name.tar.gz" "$base/$name.tar.gz"
curl -fsSL -o "$work/$name.tar.gz.sha256" "$base/$name.tar.gz.sha256"
echo "$(cut -d' ' -f1 "$work/$name.tar.gz.sha256")  $work/$name.tar.gz" | sha256sum -c -
tar -xzf "$work/$name.tar.gz" -C "$work"
"$work/$name/rcodesign" sign "$work/dist/plater-gui.app"

cp "$work/build/plater/plater" LICENSE "$work/dist/"
"$work/$name/rcodesign" sign "$work/dist/plater"
tar -czf "$root/plater-macos-arm64.tar.gz" -C "$work/dist" .
