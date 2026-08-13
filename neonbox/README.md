# NeonBox Desktop Environment v1.0

A from-scratch GUI desktop environment for Termux/Linux, inspired by **Openbox** and **Fluxbox**.

## Features

- **Overlapping windows** with z-order management
- **Window decorations**: title bar, close/minimize/maximize buttons, resizable borders
- **Openbox-inspired**: focus-follows-click, edge snapping (maximize on top drag, half-screen on side drag), Alt+Tab window cycling
- **Fluxbox-inspired**: 4 virtual workspaces, slit-style taskbar, workspace switcher, minimal footprint
- **Dark cyberpunk theme**: neon purple (#B026FF) accents, glass-morphism transparency, procedural grid wallpaper
- **Built-in apps**: Terminal, File Manager, Text Editor, Calculator, Snake Game, About, Run dialog
- **Desktop icons** with hover effects
- **Start menu** with app launcher

## Requirements

- SDL2
- SDL2_ttf
- SDL2_image
- DejaVu fonts (or any TTF font)

### Termux

```bash
pkg install sdl2 sdl2-ttf sdl2-image dejavu-fonts-ttf clang make
make
./neonbox
```

### Linux

```bash
sudo apt install libsdl2-dev libsdl2-ttf-dev libsdl2-image-dev dejavu-fonts-ttf
make
./neonbox
```

## Controls

| Key | Action |
|-----|--------|
| Alt+Tab | Cycle windows |
| Alt+F4 | Close focused window |
| Ctrl+Alt+Left/Right | Switch workspace |
| Super/Menu | Toggle start menu |
| Click title bar | Drag window |
| Click borders | Resize window |
| Drag to top edge | Maximize window |
| Drag to left/right edge | Half-screen snap |
| Mouse wheel | Scroll content |

## Architecture

Single-file C implementation (~1000 lines) using SDL2 for rendering and input.
No external window system (X11/Wayland) required - SDL2 handles the display.

## License

Public domain / Unlicense. Do whatever you want.
