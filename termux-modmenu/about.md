# Termux Mod Menu

A custom mod menu for Geometry Dash 2.2081, built entirely on Termux using the Geode SDK v5.8.2.

## Features

### Gameplay
- **Noclip** - Pass through all obstacles without dying
- **Auto Retry** - Automatically restart the level on death
- **Instant Complete** - Complete any level instantly (local only)
- **Speed Hack** - Adjust game speed from 0.1x to 5.0x
- **No Spike Death** - Spikes become harmless
- **No Slope Death** - Slopes become harmless

### Visual
- **Show Hitboxes** - Display player and object collision boxes
- **Wave Trail Size** - Customize the size of your wave trail (0.1x - 3.0x)
- **Show FPS** - Display a real-time FPS counter

### Audio
- **Practice Mode Music** - Keep music playing even in practice mode

## Building on Termux

```bash
# Install dependencies
pkg install cmake clang ninja

# Set GEODE_SDK path
export GEODE_SDK=$HOME/geode/sdk

# Build the mod
geode build --android
# or manually:
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build --config RelWithDebInfo
```

## Installation

The built `.geode` file will be in the `build` directory. Copy it to your Geometry Dash mods folder:
```bash
cp build/termux.modmenu.geode ~/storage/shared/Android/media/com.geode.launcher/game/geode/mods/
```

## Credits

Built with [Geode SDK](https://geode-sdk.org) - The ultimate Geometry Dash modding framework.
