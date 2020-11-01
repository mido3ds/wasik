#!/bin/bash
set -eu

DISK_PATH="$1"
MNT_PATH="$2"

mkdir -p "$MNT_PATH"
START=$(fdisk -l -u=sectors "$DISK_PATH" | grep "$DISK_PATH"3 | cut -d' ' -f 2)
SECTOR_SIZE=$(fdisk -l -u=sectors "$DISK_PATH" | grep 'Sector size' | cut -d' ' -f 4)
OFFSET=$(($START * $SECTOR_SIZE))
mount -o loop,offset=$OFFSET "$DISK_PATH" "$MNT_PATH"
