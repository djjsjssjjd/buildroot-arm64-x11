# mbox - Micro Box

A lightweight, static BusyBox-like tool for Termux/Bionic.

## Build

```bash
cd mbox
make
```

## Install

```bash
make install
```

This creates symlinks for all applets in `$PREFIX/bin`.

## Usage

```bash
mbox ls -la
mbox cat file.txt
mbox sh
```

Or via symlinks:
```bash
ls -la
cat file.txt
```

## Applets (60+)

### File Operations
cat, cp, mv, rm, ln, ls, mkdir, rmdir, touch, chmod, chown, echo, printf, yes, test, dd, basename, dirname, readlink, realpath, stat, sync, truncate, install, md5sum, sha256sum

### Text Processing
grep, head, tail, wc, sort, uniq, cut, tr, sed, awk, diff, cmp, rev, tac, nl, od, hexdump

### Process Management
ps, kill, killall, sleep, nice, uptime, free, watch

### System Info
uname, hostname, id, whoami, date, cal, seq, env, clear, dmesg, logname, groups, users, who, w, last, mesg, wall, write, su, sudo, chroot, nohup, setsid, setuidgid, chpst, runsv, runsvdir, sv

### Filesystem
df, du, mount, umount, find, which, xargs

### Shell
sh, cd, pwd, umask, tee

### System Control
halt, reboot, poweroff, mkfifo, mknod, mktemp, true, false

### Networking & Archives
wget, nc, tar, gzip, gunzip, bzip2, bunzip2, zip, unzip, cpio, ar

### Misc
base64, uudecode, uuencode, lzop, lzcat, zcat, bzcat, dc, bc, factor, shuf, expand, unexpand, fold, fmt, join, paste, split, csplit, strings, sum, cksum, comm, tsort, tty, stty, reset

## Adding New Applets

1. Implement `int applet_name(int argc, char **argv)` in any `.c` file
2. Add `APPLET(name)` to `main.c`
3. Add `{"name", applet_name, "usage"}` to the `applets[]` table in `main.c`
4. Rebuild

## Notes

- Built for Bionic/Termux static linking
- No `getpwuid`/`getpwnam` dependencies in core applets
- No `sys/kd.h` or kernel VT headers
- Minimal but functional implementations
