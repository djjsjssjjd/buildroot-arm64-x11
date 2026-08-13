CC = clang
CFLAGS = -target aarch64-none-elf -ffreestanding -O2 -Wall -Wextra -nostdlib -static

all: microos

microos: microos.c
	$(CC) $(CFLAGS) -o microos microos.c

rootfs: microos
	mkdir -p rootfs/bin rootfs/etc rootfs/dev rootfs/proc rootfs/sys rootfs/tmp rootfs/home rootfs/mnt
	cp microos rootfs/bin/
	ln -sf microos rootfs/bin/init
	ln -sf microos rootfs/bin/sh
	ln -sf microos rootfs/bin/microsh
	for a in cat cp ls mv rm mkdir rmdir touch echo pwd ln chmod chown head tail grep find ps kill mount umount df du wc; do \
		ln -sf microos rootfs/bin/$$a; done
	printf "root:x:0:0:root:/root:/bin/sh\nuser:x:1000:1000:user:/home:/bin/sh\n" > rootfs/etc/passwd
	printf "proc /proc proc defaults 0 0\nsysfs /sys sysfs defaults 0 0\ndevtmpfs /dev devtmpfs defaults 0 0\ntmpfs /tmp tmpfs mode=1777,size=64M 0 0\n" > rootfs/etc/fstab
	printf "microos\n" > rootfs/etc/hostname
	printf "Welcome to microos v2.0 — unibinary edition\n" > rootfs/etc/motd
	@echo "[*] rootfs ready"

tarball: rootfs
	tar -cf - -C rootfs . | xz -9 -c > microos-rootfs.tar.xz
	@echo "[*] microos-rootfs.tar.xz built"

clean:
	rm -f microos microos-rootfs.tar.xz
	rm -rf rootfs/

.PHONY: all rootfs tarball clean
