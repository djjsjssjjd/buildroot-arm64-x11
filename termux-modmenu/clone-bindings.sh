#!/data/data/com.termux/files/usr/bin/bash
# Clone Geode bindings manually (run this when you have internet)

CPM_CACHE="${CPM_CACHE:-$HOME/.cpm_cache}"
BINDINGS_DIR="$CPM_CACHE/bindings"

mkdir -p "$CPM_CACHE"

echo "Cloning geode-sdk/bindings into $BINDINGS_DIR ..."
if [ -d "$BINDINGS_DIR" ]; then
    echo "Bindings already exist. Pulling latest..."
    cd "$BINDINGS_DIR" && git pull
else
    git clone --depth 1 https://github.com/geode-sdk/bindings.git "$BINDINGS_DIR"
fi

echo "Done. You can now run ./build.sh"
