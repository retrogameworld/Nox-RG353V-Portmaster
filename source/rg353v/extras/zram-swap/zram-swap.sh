#!/bin/bash
# Compressed RAM swap (added for NoX Core / heavy ports). Undo: systemctl disable --now zram-swap; rm this file and the unit.
case "$1" in
  start)
    swapoff /dev/zram0 2>/dev/null || true
    echo 1 > /sys/block/zram0/reset
    echo lzo > /sys/block/zram0/comp_algorithm
    echo 1G > /sys/block/zram0/disksize
    mkswap /dev/zram0 >/dev/null
    swapon -p 100 /dev/zram0
    ;;
  stop)
    swapoff /dev/zram0 2>/dev/null || true
    echo 1 > /sys/block/zram0/reset
    ;;
esac
