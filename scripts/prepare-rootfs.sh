#!/usr/bin/env bash
set -eu

project_dir="$(cd "$(dirname "$0")/.." && pwd)"
rootfs="$project_dir/rootfs"
busybox_path="$(command -v busybox || true)"

if [ -z "$busybox_path" ]; then
    echo "busybox topilmadi. busybox-static paketini o‘rnating." >&2
    exit 1
fi

mkdir -p "$rootfs/bin" "$rootfs/proc" "$rootfs/sys/fs/cgroup"
install -m 0755 "$busybox_path" "$rootfs/bin/busybox"
echo "Rootfs tayyor: $rootfs"