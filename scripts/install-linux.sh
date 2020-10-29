#!/bin/bash
set -eu

DISK_PATH="$1"
MNT_PATH="$2"
KERN_PATH="$3"
INITRAM_PATH="$4"

clean() {
    rm -rf "$INITRAM_PATH" || true
    umount "$MNT_PATH" || true
    rm -rf "$MNT_PATH" || true
}
trap clean EXIT

# mount disk
mkdir -p "$MNT_PATH"
START=$(fdisk -l -u=sectors "$DISK_PATH" | grep "$DISK_PATH"3 | cut -d' ' -f 2)
SECTOR_SIZE=$(fdisk -l -u=sectors "$DISK_PATH" | grep 'Sector size' | cut -d' ' -f 4)
OFFSET=$(($START * $SECTOR_SIZE))
mount -o loop,offset=$OFFSET "$DISK_PATH" "$MNT_PATH"

# install linux+modules: only if kernel is compiled, and qemu is closed
make -C "$KERN_PATH" ARCH=arm64 INSTALL_PATH="$MNT_PATH"/boot \
    INSTALL_MOD_PATH="$MNT_PATH" install modules_install -j$(($(nproc)*2))
VER=$(make -s -C "$KERN_PATH" kernelversion)
for f in vmlinuz initramfs System.map config; do
    ln -f $(ls "$MNT_PATH"/boot/"$f"-"$VER"{+,} 2>/dev/null) "$MNT_PATH"/boot/"$f"-virt
done

# create initramfs
mkdir -p "$INITRAM_PATH"
(cd "$INITRAM_PATH" &&  gzip -cd "$MNT_PATH"/boot/initramfs-virt | cpio -imd --quiet)
make -C "$KERN_PATH" ARCH=arm64 INSTALL_MOD_PATH="$INITRAM_PATH" modules_install -j$(($(nproc)*2))
(cd "$INITRAM_PATH" && find . | cpio --quiet -H newc -o | gzip -9 -n > "$MNT_PATH"/boot/initramfs-"$VER")
ln -f "$MNT_PATH"/boot/initramfs-"$VER" "$MNT_PATH"/boot/initramfs-virt
