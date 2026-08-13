# Buildroot ARM64 X11 + Openbox + systemd

Systemd init, Xorg, Openbox, virtio-gpu framebuffer, opkg.

## Files

- `.github/workflows/buildroot.yml` — GitHub Actions workflow
- `buildroot-config.fragment` — Buildroot packages & config
- `kernel-display.fragment` — Linux kernel display drivers

## Boot

```bash
qemu-system-aarch64 \
  -M virt -cpu cortex-a72 -smp 4 -m 2G \
  -kernel Image \
  -append "root=/dev/vda console=ttyAMA0" \
  -drive file=rootfs.ext4,if=virtio,format=raw \
  -device virtio-gpu-pci \
  -netdev user,id=net0,hostfwd=tcp::2222-:22 \
  -device virtio-net-pci,netdev=net0 \
  -serial stdio -display sdl,gl=on
```

Login: `root` / `root`, then `startx`.
