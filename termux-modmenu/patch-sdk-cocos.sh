#!/data/data/com.termux/files/usr/bin/bash
# Nuclear option: patch Geode SDK's cocos2d to recognize Termux

# Resolve the actual path (cocos uses .. in includes)
SDK_CONFIG="$GEODE_SDK/loader/include/Geode/cocos/platform/CCPlatformConfig.h"

if [ ! -f "$SDK_CONFIG" ]; then
    # Try alternate path
    SDK_CONFIG="$GEODE_SDK/loader/include/Geode/cocos/include/platform/CCPlatformConfig.h"
fi

if [ ! -f "$SDK_CONFIG" ]; then
    echo "[ERROR] CCPlatformConfig.h not found!"
    echo "Searched:"
    echo "  $GEODE_SDK/loader/include/Geode/cocos/platform/CCPlatformConfig.h"
    echo "  $GEODE_SDK/loader/include/Geode/cocos/include/platform/CCPlatformConfig.h"
    echo ""
    echo "Find it manually:"
    echo "  find $GEODE_SDK -name CCPlatformConfig.h"
    exit 1
fi

echo "[INFO] Found CCPlatformConfig.h at: $SDK_CONFIG"
echo "[INFO] Patching for Termux..."

# Replace the fatal error with Android default
sed -i 's/#error  "Cannot recognize the target platform; are you targeting an unsupported platform?"/#define CC_TARGET_OS_ANDROID 1/' "$SDK_CONFIG"

echo "[INFO] Patch applied. CCPlatformConfig.h now defaults to Android."
echo "[INFO] Delete build/ and re-run ./build.sh"
