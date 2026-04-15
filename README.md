# ARM64 Linux Driver Learning Sandbox (QEMU + BusyBox initramfs)

This repository contains my minimal embedded Linux driver learning setup:

- ARM64 kernel boot in QEMU (`virt` machine)
- Minimal BusyBox-based initramfs
- Kernel driver experiments 

## Repository layout

- `mydev_driver/`: out-of-tree kernel module source
- `busybox_rootfs/init`: initramfs init script
- `scripts/make_initramfs.sh`: reproducible initramfs pack script
- `linux-6.19.11/`: **not tracked** (local kernel source extracted from tarball)

## Environment

- Host OS: Ubuntu
- Target architecture: `arm64`
- Emulator: `qemu-system-aarch64`
- Cross toolchain prefix: `aarch64-linux-gnu-`

## 1) Build Linux kernel (ARM64)

Download and extract the kernel source (for example `linux-6.19.11`) from kernel.org, then:

```bash
cd linux-6.19.11
make ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- defconfig
make ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- -j$(nproc)
```

Kernel image output:

- `linux-6.19.11/arch/arm64/boot/Image`

## 2) Build BusyBox and create initramfs

Build BusyBox (static binary), install into `~/busybox_rootfs`, then ensure `init` exists and is executable.
Use the script in this repo to create required directories/device nodes and pack initramfs:

```bash
chmod +x ~/busybox_rootfs/init
cd ~/linux/driver
./scripts/make_initramfs.sh
```

## 3) Build driver module

```bash
cd mydev_driver
make
```

If needed, copy module into rootfs and repack:

```bash
mkdir -p ~/busybox_rootfs/lib/modules
cp mydev.ko ~/busybox_rootfs/lib/modules/mydev.ko
cd ~/linux/driver
./scripts/make_initramfs.sh
```

## 4) Run QEMU

```bash
qemu-system-aarch64 -M virt -cpu cortex-a57 -smp 1 -m 512M \
  -kernel ~/linux/driver/linux-6.19.11/arch/arm64/boot/Image \
  -initrd ~/initramfs.cpio.gz \
  -nographic \
  -append "console=ttyAMA0 rdinit=/init"
```

Inside guest shell:

```bash
insmod /lib/modules/mydev.ko
ls -l /dev/mydev
```

## License

- This repository is licensed under **GPL-2.0-only** (see `LICENSE`).
- Linux kernel source is not vendored in this repo; obtain it from upstream.
- If distributing binaries built from GPL components (kernel/BusyBox/module), make corresponding source available as required by GPL.
