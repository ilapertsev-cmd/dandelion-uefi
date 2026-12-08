#!/usr/bin/env python3
"""
pack_boot_img.py - assemble boot-uefi.img for the Redmi 9A (dandelion).

Layout (see HARDWARE_MAP.md section 11 and DandelionPkg.fdf header):

    0x0000  BootShim.bin, padded to exactly 0x8000 bytes
    0x8000  EDK2 FD payload (FVMAIN_COMPACT at FD offset 0x8000)

The result is wrapped in an Android boot image (v2 header, like the stock
boot.img) so the stock bootloader loads it to kernel_addr = 0x40080000 and
jumps to it with the MMU off - exactly the arm64 Linux boot protocol.

Usage:
    pack_boot_img.py --fd DANDELION_EFI.fd --shim BootShim.bin --out boot-uefi.img
"""

import argparse
import struct
import sys

BOOT_MAGIC = b"ANDROID!"
PAGE_SIZE = 2048
KERNEL_ADDR = 0x40080000
RAMDISK_ADDR = 0x51B00000
SECOND_ADDR = 0x4FF00000
TAGS_ADDR = 0x47880000
SHIM_SIZE = 0x8000
HEADER_V2_SIZE = 1660  # total header size written into the v2 header field
HEADER_V2_BYTES = 1648  # actual byte length of the v2 header (magic + fields)


def pad(data: bytes, size: int, fill: int = 0x00) -> bytes:
    if len(data) > size:
        raise ValueError(f"payload {len(data)} bytes exceeds {size}")
    return data + bytes([fill]) * (size - len(data))


def make_boot_image(kernel: bytes) -> bytes:
    """Pack the kernel payload into an Android boot image (v2 header)."""
    kernel_size = len(kernel)
    kernel_pages = (kernel_size + PAGE_SIZE - 1) // PAGE_SIZE

    fields = struct.pack(
        "<10I",
        kernel_size,        # kernel_size
        KERNEL_ADDR,        # kernel_addr
        0,                  # ramdisk_size
        RAMDISK_ADDR,       # ramdisk_addr
        0,                  # second_size
        SECOND_ADDR,        # second_addr
        TAGS_ADDR,          # tags_addr
        PAGE_SIZE,          # page_size
        2,                  # header_version (v2, matches stock boot.img)
        0,                  # os_version
    )
    fields += b"dandelion\0\0\0".ljust(16, b"\0")                          # name
    fields += b"console=tty0 console=ttyS0,921600n1\0".ljust(512, b"\0")   # cmdline
    fields += b"\0" * 32                                                   # id
    fields += b"androidboot.hardware=mt6765\0".ljust(1024, b"\0")          # extra_cmdline
    # v2 additions: recovery_dtbo_size, recovery_dtbo_offset, header_size.
    fields += struct.pack("<IQI", 0, 0, HEADER_V2_SIZE)
    assert len(fields) == HEADER_V2_BYTES - len(BOOT_MAGIC), len(fields)

    header = BOOT_MAGIC + fields

    out = bytearray()
    out += header
    # The kernel payload is page-aligned after the header (Android mkbootimg
    # convention): pad the header to PAGE_SIZE before the first kernel page.
    header_pages = (len(header) + PAGE_SIZE - 1) // PAGE_SIZE
    out += pad(b"", header_pages * PAGE_SIZE - len(header))
    out += pad(kernel, kernel_pages * PAGE_SIZE)

    return bytes(out)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--fd", required=True, help="DANDELION_EFI.fd from the build")
    parser.add_argument("--shim", required=True, help="BootShim.bin raw binary")
    parser.add_argument("--out", required=True, help="output boot-uefi.img")
    args = parser.parse_args()

    with open(args.fd, "rb") as f:
        fd = f.read()

    with open(args.shim, "rb") as f:
        shim = f.read()

    if len(shim) > SHIM_SIZE:
        print(
            f"error: BootShim.bin is {len(shim)} bytes, must fit {SHIM_SIZE}",
            file=sys.stderr,
        )
        return 1

    # The FD already contains a 0x8000 trampoline region at its base; the
    # packaged image replaces it with BootShim and appends the rest of the FD
    # (FVMAIN_COMPACT) at 0x8000.
    payload = pad(shim, SHIM_SIZE) + fd[SHIM_SIZE:]

    image = make_boot_image(payload)

    with open(args.out, "wb") as f:
        f.write(image)

    print(f"boot-uefi.img: {len(image)} bytes (kernel payload {len(payload)} bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
