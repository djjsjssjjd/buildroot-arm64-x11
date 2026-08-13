#!/data/data/com.termux/files/usr/bin/bash
# Install Termux Mod Menu to Geode

set -e

MOD_SRC="build/termux.modmenu.android64.so"
MOD_DST="termux.modmenu.geode"

# Try multiple possible paths
PATHS=(
    "$HOME/storage/shared/Android/media/com.geode.launcher/game/geode/mods/$MOD_DST"
    "/sdcard/Android/media/com.geode.launcher/game/geode/mods/$MOD_DST"
    "$HOME/../usr/share/geode/mods/$MOD_DST"
)

if [ ! -f "$MOD_SRC" ]; then
    echo "[ERROR] $MOD_SRC not found! Build first with: ninja -C build"
    exit 1
fi

INSTALLED=false
for path in "${PATHS[@]}"; do
    dir=$(dirname "$path")
    if [ -d "$dir" ] || mkdir -p "$dir" 2>/dev/null; then
        cp "$MOD_SRC" "$path"
        echo "[OK] Installed to: $path"
        INSTALLED=true
        break
    fi
done

if [ "$INSTALLED" = false ]; then
    echo "[ERROR] Could not find Geode mods folder!"
    echo "Searched:"
    for path in "${PATHS[@]}"; do
        echo "  $path"
    done
    echo ""
    echo "Try running: termux-setup-storage"
    echo "Or manually copy: cp $MOD_SRC /sdcard/Android/media/com.geode.launcher/game/geode/mods/$MOD_DST"
    exit 1
fi

echo ""
echo "Restart Geometry Dash to load the mod!"
