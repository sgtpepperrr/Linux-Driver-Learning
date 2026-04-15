#!/usr/bin/env bash
set -euo pipefail

# Repack minimal BusyBox initramfs for QEMU ARM64 experiments.
# Default paths can be overridden by environment variables.
ROOTFS_DIR="${ROOTFS_DIR:-$HOME/busybox_rootfs}"
OUTPUT="${OUTPUT:-$HOME/initramfs.cpio.gz}"

if [[ ! -d "$ROOTFS_DIR" ]]; then
  echo "[ERROR] ROOTFS_DIR does not exist: $ROOTFS_DIR" >&2
  exit 1
fi

if [[ ! -x "$ROOTFS_DIR/init" ]]; then
  echo "[ERROR] Missing executable init script: $ROOTFS_DIR/init" >&2
  echo "        Create it first and run: chmod +x $ROOTFS_DIR/init" >&2
  exit 1
fi

# Ensure minimal directory layout exists.
mkdir -p \
  "$ROOTFS_DIR/dev" \
  "$ROOTFS_DIR/proc" \
  "$ROOTFS_DIR/sys" \
  "$ROOTFS_DIR/tmp" \
  "$ROOTFS_DIR/etc" \
  "$ROOTFS_DIR/root"

# Create required device nodes if absent.
if [[ ! -e "$ROOTFS_DIR/dev/console" ]]; then
  sudo mknod "$ROOTFS_DIR/dev/console" c 5 1
fi
if [[ ! -e "$ROOTFS_DIR/dev/null" ]]; then
  sudo mknod "$ROOTFS_DIR/dev/null" c 1 3
fi

(
  cd "$ROOTFS_DIR"
  find . -print0 | cpio --null -ov --format=newc | gzip -9 > "$OUTPUT"
)

echo "[OK] initramfs generated: $OUTPUT"
