# Dandelion UEFI — Tianocore EDK2 for Xiaomi Redmi 9A (dandelion, MT6762G)

UEFI firmware for the Xiaomi Redmi 9A (`dandelion`, MediaTek MT6762G / Helio G25,
8x Cortex-A53), built **from scratch on clean upstream `tianocore/edk2`**.
It is packed as an Android boot image (`boot-uefi.img`) and booted from the
stock recovery/boot slot; the goal is to run Windows PE (ARM64) and UEFI
applications from a ramdisk.

All hardware parameters (GIC, timers, UART, watchdog, eMMC, display) were
extracted from the stock firmware binaries — see **[HARDWARE_MAP.md](HARDWARE_MAP.md)**.
Nothing is guessed; unverified values are marked as TODO there.

## Build (CI)

GitHub Actions (`.github/workflows/build-uefi.yml`) builds on every push:

1. `make -C BaseTools`
2. `build -a AARCH64 -t GCC5 -b RELEASE -p Platform/Xiaomi/DandelionPkg/DandelionPkg.dsc`
3. BootShim (`aarch64-linux-gnu-gcc` + `BootShim.lds`) → `BootShim.bin`
4. `pack_boot_img.py` → **`boot-uefi.img`** (Android boot image v2)

The artifact `boot-uefi` contains `boot-uefi.img` + `HARDWARE_MAP.md`.

## Boot image layout

```
0x40080000  FD base (kernel_addr)   BootShim (0x8000 bytes, padded)
0x40088000  FV base (FD + 0x8000)   FVMAIN_COMPACT: PrePi (SEC) + compressed FvMain (DXE)
```

BootShim: cleans D-cache / invalidates I-cache over the 8 MB FD, sets
`CNTFRQ_EL0 = 13 MHz`, kills the MediaTek TOP_RGU watchdog (0x10007000),
disables MMU/D-cache at the current EL and branches to the FV base, where
GenFv has patched an ARM64 `B` to the SEC entry point.

## Flash (unlocked bootloader, for testing)

```
fastboot flash boot boot-uefi.img
fastboot reboot
```

Keep a copy of your stock `boot.img` and a way to restore it (mtkclient works
even with a corrupted boot partition).

## Status

Work in progress — see the CI badge / Actions tab for the current build state.
