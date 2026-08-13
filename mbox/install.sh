#!/data/data/com.termux/files/usr/bin/sh
# Install symlinks for all mbox applets

PREFIX="${1:-/data/data/com.termux/files/usr/bin}"
MBOX="$PREFIX/mbox"

APPLETS="cat cp mv rm ln ls mkdir rmdir touch chmod chown echo printf yes test dd
basename dirname readlink realpath stat sync truncate install md5sum sha256sum
grep head tail wc sort uniq cut tr sed awk diff cmp rev tac nl od hexdump
ps kill killall sleep nice uptime free watch
uname hostname id whoami date cal seq env clear dmesg logname groups users who w last
mesg wall write su sudo chroot nohup setsid setuidgid chpst runsv runsvdir sv
df du mount umount find which xargs
sh cd pwd umask tee halt reboot poweroff mkfifo mknod mktemp true false
wget nc tar gzip gunzip bzip2 bunzip2 zip unzip cpio ar
base64 uudecode uuencode lzop lzcat zcat bzcat dc bc factor shuf
expand unexpand fold fmt join paste split csplit strings sum cksum comm tsort
tty stty reset"

for app in $APPLETS; do
    ln -sf mbox "$PREFIX/$app" 2>/dev/null || true
done

echo "Installed $(echo $APPLETS | wc -w) applets to $PREFIX"
