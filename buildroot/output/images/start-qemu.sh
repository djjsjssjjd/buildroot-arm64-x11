#!/bin/bash

# QEMU launcher for Buildroot x86_64 images
# Usage: ./start-qemu.sh [kvm|tcg|arm64]

set -e

MODE="${1:-kvm}"
BUILDROOT_DIR="${BUILDROOT_DIR:-./buildroot}"
IMAGES_DIR="${BUILDROOT_DIR}/output/images"

# Detect available image files
KERNEL=""
ROOTFS=""
DISK=""

[ -f "${IMAGES_DIR}/bzImage" ] && KERNEL="${IMAGES_DIR}/bzImage"
[ -f "${IMAGES_DIR}/vmlinuz" ] && KERNEL="${IMAGES_DIR}/vmlinuz"
[ -f "${IMAGES_DIR}/rootfs.ext2" ] && ROOTFS="${IMAGES_DIR}/rootfs.ext2"
[ -f "${IMAGES_DIR}/rootfs.cpio" ] && ROOTFS="${IMAGES_DIR}/rootfs.cpio"
[ -f "${IMAGES_DIR}/disk.img" ] && DISK="${IMAGES_DIR}/disk.img"

# Default config
MEM="2G"
SMP="2"
CPU="host"
MACHINE="q35"
ACCEL="kvm"

# Mode overrides
case "$MODE" in
    kvm)
        echo "[*] KVM mode (native x86_64, fastest)"
        ACCEL="kvm"
        CPU="host"
        ;;
    tcg)
        echo "[*] TCG mode (emulated, slower but portable)"
        ACCEL="tcg"
        CPU="qemu64"
        ;;
    arm64)
        echo "[*] ARM64 cross-emulation (for testing ARM64 builds)"
        MACHINE="virt"
        CPU="cortex-a72"
        ACCEL="tcg"
        KERNEL="${IMAGES_DIR}/Image"  # ARM64 kernel name
        ;;
    *)
        echo "Usage: $0 [kvm|tcg|arm64]"
        exit 1
        ;;
esac

# Build QEMU args
QEMU_ARGS=(
    -machine "$MACHINE"
    -cpu "$CPU"
    -smp "$SMP"
    -m "$MEM"
    -accel "$ACCEL"
    -nographic
    -serial mon:stdio
    -no-reboot
)

# Add kernel if found
if [ -n "$KERNEL" ]; then
    QEMU_ARGS+=(-kernel "$KERNEL")
    QEMU_ARGS+=(-append "console=ttyS0 loglevel=3 root=/dev/vda rw")
fi

# Add rootfs
if [ -n "$DISK" ]; then
    QEMU_ARGS+=(-drive "file=${DISK},format=raw,if=virtio")
elif [ -n "$ROOTFS" ]; then
    if [[ "$ROOTFS" == *.cpio ]]; then
        QEMU_ARGS+=(-initrd "$ROOTFS")
    else
        QEMU_ARGS+=(-drive "file=${ROOTFS},format=raw,if=virtio")
    fi
fi

# Networking
QEMU_ARGS+=(-netdev user,id=net0 -device virtio-net-pci,netdev=net0)

# SSH forwarding (host:2222 -> guest:22)
QEMU_ARGS+=(-netdev user,id=net0,hostfwd=tcp::2222-:22)

# Shared folder (optional, 9p)
if [ -d "./shared" ]; then
    QEMU_ARGS+=(
        -fsdev local,id=share0,path=./shared,security_model=none
        -device virtio-9p-pci,fsdev=share0,mount_tag=shared
    )
fi

echo "[*] Kernel: ${KERNEL:-none}"
echo "[*] Rootfs: ${ROOTFS:-none}"
echo "[*] Disk:   ${DISK:-none}"
echo "[*] Command: qemu-system-x86_64 ${QEMU_ARGS[*]}"

exec qemu-system-x86_64 "${QEMU_ARGS[@]}"

