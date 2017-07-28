#!/bin/bash

if [ "$#" -ne 1 ]; then
    echo "$0 system| vendor" >&2
    exit 1
fi

label=$1
srcimg=${label}.img
target=${label}-qemu.img

dd if=/dev/zero of=$target ibs=1024k count=1
dd if=$srcimg of=$target conv=notrunc,sync oflag=append ibs=1024k
dd if=/dev/zero of=$target conv=notrunc bs=1024k count=1 oflag=append
sgdisk -og $target
disksize=$(stat -c%s $target)
end=`expr $disksize \/ 512 - 2048 - 1`
sgdisk -n 1:2048:$end -t 1:8300 -c 1:$label $target
