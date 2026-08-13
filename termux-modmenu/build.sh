#!/data/data/com.termux/files/usr/bin/bash
set -e

echo "========================================"
echo "  Termux Mod Menu Builder v1.3.0"
echo "  Target: GD 2.2081 | Geode 5.8.2"
echo "========================================"

if [ -z "$GEODE_SDK" ]; then
    echo "[ERROR] export GEODE_SDK=\$HOME/geode-sdk"
    exit 1
fi

# NEVER use 'geode build' - it forces NDK cross-compiler
# Always use native Termux clang

rm -rf build-android64

cmake -B build \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_CXX_COMPILER=/data/data/com.termux/files/usr/bin/clang++ \
    -DCMAKE_C_COMPILER=/data/data/com.termux/files/usr/bin/clang \
    -DCMAKE_SYSTEM_NAME=Linux \
    -DGEODE_TARGET_PLATFORM=Android64 \
    -G Ninja

sed -i 's/ -lstdc++exp//g; s/ -lGLESv2//g' build/build.ninja
ninja -C build

GEODE_FILE=$(find build -name "*.geode" -type f | head -n 1)
if [ -n "$GEODE_FILE" ]; then
    echo ""
    echo "BUILD SUCCESS: $GEODE_FILE"
    echo "Install: cp $GEODE_FILE ~/storage/shared/Android/media/com.geode.launcher/game/geode/mods/"
else
    echo "[ERROR] .geode not found"
    exit 1
fi
