#!/data/data/com.termux/files/usr/bin/bash
# Fallback patch for Geode SDK Platform.cmake
# Only run this if the CMakeLists.txt fix above doesn't work

SDK_CMAKE="$GEODE_SDK/cmake/Platform.cmake"

if [ ! -f "$SDK_CMAKE" ]; then
    echo "[ERROR] Platform.cmake not found at $SDK_CMAKE"
    exit 1
fi

echo "[INFO] Patching $SDK_CMAKE for Termux compatibility..."

# Replace "Unknown platform" fatal error with a warning that treats it as Linux
sed -i 's/message(FATAL_ERROR "Unknown platform")/message(STATUS "[Termux Patch] Unknown platform detected - treating as Linux")/' "$SDK_CMAKE"

echo "[INFO] Patch applied. You may need to re-run cmake."
