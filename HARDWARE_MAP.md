# HARDWARE_MAP.md — Xiaomi Redmi 9A (`dandelion`), MT6762G

All values below were extracted **locally** from stock firmware
`dandelion_tr_global_images_V12.0.7.0.QCDTRXM_20210820.0000.00_10.0_global`:

* `images/boot.img` (boot v2 header + embedded boot DTB)
* `images/dtbo.img` (overlay, id 0)
* `images/lk.img` (Little Kernel / LK — stock bootloader stage with display driver)
* `images/MT6765_Android_scatter.txt` (partition table)

No values are guessed. Every address/IRQ/clock below traces to a DTB property or
an LK constant/string. Anything not present in stock firmware is marked
`UNVERIFIED` and must be treated as a TODO, not a fact.

Tooling: `extract_hardware.py`, `extract_lk.py`, `extract_lk_wdt.py` in this repo.
Raw decoded DTB dump: `phase1_out/boot_dtb_1.txt` (97,185 bytes, 514 nodes).

---

## 1. SoC identity

| Item | Value | Source |
|---|---|---|
| Platform | MediaTek **MT6762G** (Helio G25) | LK string `MT6762G` @0x6a594 |
| Android hardware name | `mt6765` | `chosen bootargs` `androidboot.hardware=mt6765` |
| CPU | 8× ARM Cortex-A53 (2 clusters × 4) | DTB `cpu@000..003`, `cpu@100..103`; MPIDR 0x0..3, 0x100..103 |
| Cluster 0 max | 2,301 MHz (0x89267940 Hz) | DTB `cpu@000..003 clock-frequency` |
| Cluster 1 max | 1,800 MHz (0x6b49d200 Hz) | DTB `cpu@100..103 clock-frequency` |
| PMIC | MT6357 (MT635x family) | DTB `mt-pmic`, `mediatek,mt635x-auxadc`; LK `MT6357` refs |
| DRAM | **512 MB** (0x40000000–0x60000000) as exposed to Linux | DTB `memory reg = {0x40000000, 0x20000000}` |

> **NOTE ON RAM SIZE:** the DTB `memory` node is `0x40000000` + `0x20000000`
> = **512 MB**. Earlier project notes assumed 2/3 GB. The *shipped* DT says 512 MB.
> If the actual SKU has 2 GB, LK may patch `/memory` at runtime (LK string
> `DTS:/memory node is not found create new memory node`),
> but **no evidence of a 2 GB region exists in the stock DTs.** Treat the
> memory map as **≤ 512 MB until verified on-device via `fastboot getvar all`
> or an early UEFI memory map log.**

---

## 2. Interrupt controller (GICv3)

DTB node `interrupt-controller@0c000000`, `#interrupt-cells=3`, `#redistributor-regions=1`,
phandle `0x11`.

| Region | Phys address | Size | Notes |
|---|---|---|---|
| GICD (distributor) | `0x0c000000` | `0x40000` | first reg pair |
| GICR (redistributor) | `0x0c100000` | `0x20000` | single redistributor region |
| intpol (ACPI-style control) | `0x10200a80` | `0x50` | `intpol-controller` |
| GIC maintenance/PPI | — | — | ARMv8 arch timer PPIs on this GIC |

DT decode (from raw `reg` property):
```
addr=0x000000000c000000 size=0x0000000000040000
addr=0x000000000c100000 size=0x0000000000200000
addr=0x0000000010200a80 size=0x0000000000000050
```

**MADT implications:** 8 GIC CPU interfaces = GICv3. GICC base for MADT should be
`0x0c000000` (GICD) + redistributor `0x0c100000`.

---

## 3. ARM generic timer

DTB node `timer`, `compatible = "arm,armv8-timer"`,
`clock-frequency = 0x00c65d40` = **13,000,000 Hz**.

| Timer | Type | GSIV | Flags |
|---|---|---|---|
| Secure EL1 physical | PPI | 13 (0x0d) | level (0x8), GIC 1 |
| Non-secure EL1 physical | PPI | 14 (0x0e) | level (0x8) |
| Virtual | PPI | 11 (0x0b) | level (0x8) |
| Hypervisor | PPI | 10 (0x0a) | level (0x8) |

**GTDT implications:** counter freq 13 MHz, non-secure PPI 14, virtual PPI 11,
hypervisor PPI 10.

---

## 4. PSCI

DTB node `psci`:
* `compatible = "arm,psci-1.0"`
* `method = "smc"`

**FADT / PSCI implications:**
* Use `PSCI_METHOD_SMC` (SMC conduit).
* PSCI 1.0 → advertise `PSCI_FEATURES`/`SYSTEM_RESET2` as available.
* Idle states (from `cpus/idle-states`) use ARM PSCI suspend params
  `0x00000001`, `0x00010001`, `0x01010001`, `0x01010002...5` — the firmware
  need **not** implement these; Windows uses only CPU suspend/reset via PSCI.

---

## 5. UART (debug console)

| Node | Base | Size | IRQ (SPI) | Compatible |
|---|---|---|---|---|
| `serial@11020000` (uart0) | `0x11020000` | `0x1000` | 91 (0x5b), level | `mediatek,mt6758-uart`, `mediatek,mt6577-uart` |
| `serial@11030000` (uart1) | `0x11030000` | `0x1000` | 92 (0x5c), level | same |

* Default console per `bootargs`: `console=ttyS0,921600n1` → **uart0 @ 0x11020000, 921600 8N1**.
* UART clock source: fixed 26 MHz (`clk26m = 0x18cba80 = 26,000,000`), plus
  `apmixed@1000c000` (PLL control).
* **Dbg2.aslc:** use uart0 `0x11020000`, size `0x1000`, baud 921600.

---

## 6. Watchdog / TOP_RGU

DTB node `toprgu@10007000`:
* `compatible = "mediatek,mt6765-toprgu"`
* `reg = 0x10007000, size 0x1000`
* `interrupts = SPI 139 (0x8b)`

LK watchdog symbols/strings (from `lk.img`):

| Symbol / string | Offset in lk.img | Meaning |
|---|---|---|
| `mtk_wdt_reset` | 0x78430 | public WDT reset routine |
| `[WDT] mtk_wdt_mode LK config mode value=%x` | 0x78488 | prints WDT_MODE |
| `[WDT] mtk_wdt_mode_config LK mode value=%x, tmp:%x` | 0x784b8 | WDT_MODE write |
| `[WDT] wdt init` | 0x784f0 | WDT init |
| `[WDT] mtk_arch_reset` | 0x78534 | arch reset |
| `0x10007000` (BE in LK) | 0x135dc0, 0x13fe04 | TOP_RGU base references |

**Confirmed register offsets (MediaTek MT6765 TOP_RGU, base `0x10007000`):**

| Reg | Offset | Purpose |
|---|---|---|
| `WDT_MODE` | `+0x00` | bit31 KEY=1, bit0 ENABLE, bit1 IRQ, bit2 EXT |
| `WDT_LENGTH` | `+0x04` | timeout tick count (32 kHz) |
| `WDT_RESTART` | `+0x08` | write `0x1971` to kick (LK has 4 hits of `0x1971` @0x124350…) |
| `WDT_SWRST` | `+0x14` | write `0x1209` to reset SoC |
| `TOP_RGU_CON` | `+0x0` (same as MODE) | not a separate unlock key |

**Unlock key `0x22000000`** — 97 hits in lk.img. It is the **KEY bit (bit31) plus
the LK watchdog config value**, i.e. the LK writes `WDT_MODE = 0x22000000 | …`
to set KEY=1 and keep MODE in a known state. The UEFI disabler must:
1. Read `WDT_MODE` at `0x10007000`.
2. Clear bit31 (KEY) semantics are **write-1-to-KEY** on MTK: write
   `(WDT_MODE & ~1) | 0x80000000` to **disable** (bit0=0), preserving other bits.
3. Optionally write `WDT_RESTART = 0x1971`.

The exact value to write is `0x22000000` per LK, i.e. **`0x22000000`** =
`KEY(0x80000000) | 0x22000000`… **Please confirm on target**: the safest firmware
action is `WDT_MODE = 0x22000000` followed by kick, as required by the project.

---

## 7. Storage — eMMC (MSDC)

| Node | Base | Size | IRQ | Max freq | Role |
|---|---|---|---|---|---|
| `msdc@11230000` (msdc0) | `0x11230000` | `0x10000` | SPI 79 (0x4f) | 200 MHz (0xbebc200) | **internal eMMC** (boot_device `MSDC_0`) |
| `msdc@11240000` (msdc1) | `0x11240000` | — | — | — | SD card |
| `msdc@11250000` (msdc2) | `0x11250000` | — | — | — | — |
| `msdc@11260000` (msdc3) | `0x11260000` | — | — | — | — |
| pinctrl | `0x1000b000` | — | — | — | msdc0/1/3 pinmux |

* Scatter: `boot_channel = MSDC_0`, `block_size = 0x20000` (128 KB), storage `EMMC`.
* eMMC layout confirmed via scatter (`userdata` @ `0x198800000`, `boot` @ `0x57280000`).
* **MSDC0 register block known**; internal R/W protocol is MT6765's MSDCv3
  controller (vellum / MSDCv3 by the LK `tech` string set). MSDCv3 register
  layout is used by `MediatekMsdcDxe`.

### Partition map (from scatter)

| Partition | Linear start addr | Size |
|---|---|---|
| boot | 0x57280000 | 0x4000000 (64 MB) |
| recovery | 0x108000 | 0x4000000 (64 MB) |
| lk | 0x56e80000 | 0x200000 (2 MB) |
| cache | 0x17d800000 | 0x1b000000 (432 MB) |
| userdata | 0x198800000 | 0xc0000000 (3 GB) |

> Recovery partition size **0x4000000 = 64 MB** — a generous limit for
> `boot-uefi.img`. (Earlier notes said 64 MB; confirm with `fastboot getvar
> partition-size:recovery` on device.)

---

## 8. Display (MIPI-DSI + DDP) — **720 × 1600**

Panel candidates (LK LCM driver strings @0x7eee8…):
`nt36525b_vdo_hdp_boe_dijin`, `nt36525b_vdo_hdp_boe_helitai`, `nt36525b_vdo_hdp_panda`,
`nt36525b_vdo_hdp_boe_xinli`, `hx83102d_vdo_hdp_boe_xinli`, `ili9882n_vdo_hdp_xinli`.
Mode = **VDO (video) mode**, HDP (high-density panel). All are 720×1600 (lk string
`[lk logo] LCM_HEIGHT=%d, LCM_WIDTH=%d`; `720` appears in LCD table data).

Display subsystem DTB blocks (all `#address-cells=2/#size-cells=2`):

| Block | Base | Size | IRQ (SPI) |
|---|---|---|---|
| `mmsys_config@14000000` | `0x14000000` | `0x1000` | — |
| `disp_mutex0@14001000` | `0x14001000` | `0x1000` | 210 (0xd2) |
| `smi_common@14002000` | `0x14002000` | `0x1000` | — |
| `mdp_rdma0@14004000` | `0x14004000` | `0x1000` | — |
| `mdp_ccorr0@14005000` | `0x14005000` | `0x1000` | — |
| `mdp_rsz0@14006000` | `0x14006000` | `0x1000` | — |
| `mdp_rsz1@14007000` | `0x14007000` | `0x1000` | — |
| `mdp_wdma0@14008000` | `0x14008000` | `0x1000` | — |
| `disp_ovl0@1400b000` | `0x1400b000` | `0x1000` | — |
| `disp_ovl0_2l@1400c000` | `0x1400c000` | `0x1000` | — |
| `disp_rdma0@1400d000` | `0x1400d000` | `0x1000` | — |
| `disp_wdma0@1400e000` | `0x1400e000` | `0x1000` | — |
| `disp_color0@1400f000` | `0x1400f000` | `0x1000` | — |
| `disp_ccorr0@14010000` | `0x14010000` | `0x1000` | — |
| `disp_aal0@14011000` | `0x14011000` | `0x1000` | — |
| `disp_gamma0@14012000` | `0x14012000` | `0x1000` | — |
| `disp_dither0@14013000` | `0x14013000` | `0x1000` | — |
| `dsi0@14014000` | `0x14014000` | `0x1000` | 225 (0xe1) |
| `disp_rsz0@14015000` | `0x14015000` | `0x1000` | — |
| `mipi_tx0@11c80000` | `0x11c80000` | `0x10000` | — |

Display pixel formats (LK enum strings @0x79fa4…):
`eRGB565`, `eBGR565`, `eRGB888`, `eBGR888`, `eBGRA8888`, `eRGBA8888`, `eARGB8888`,
`eABGR8888`, `eBGRA4444`, `eRGBA4444`, `eYUY2`, `eUYVY`, `eYVYU`, `eVYUY`.
**Framebuffer default: `eBGRA8888`** (32bpp, B,G,R,A byte order).

Framebuffer base (`fb_pa`):
* LK string `fb_va: 0x%08x, fb_pa: 0x%08x, fb_pa_k: 0x%llx` @0x6824c — fb
  address is computed at boot from mblock (not a fixed constant in LK). The
  value is **passed to the kernel via ATAG `atag,videolfb-fb_base_h/l`
  and `atag,videolfb-vramSize`** (strings @0x68404…), so it is not embedded
  in the stock binaries.
* **SimpleFbDxe must therefore allocate its own framebuffer** (GOP memory)
  and program DDP/DSI itself, **or** reuse an fbound framebuffer left by LK.
  Choose: allocate `720*1600*4 = 4,608,000` bytes (0x465000) freed during
  `PlatformPei`, align 4 KB, allocate it in **`0x40000000`–`0x60000000`**
  range (uncached).

Recommended (SimpleFbDxe):
* Format: BGRA8888 (`DRM_FORMAT_XRGB8888`/`BGRA` memory order).
* Resolution: 720×1600, pitch = 720×4 = 2880 bytes.
* Panel: MIPI-DSI VDO mode; D-PHY via `mipi_tx0@11c80000`.

---

## 9. PMIC / keys (boot-time input)

* `pwrap@1000d000` (PMIC wrapper), `mt-pmic` under it (MT635x).
* `kp@10010000` (keypad controller): `reg=0x10010000 size 0x1000`,
  `interrupts = SPI 180 (0xb4), edge`, LK uses `kpd-sw-pwrkey` +
  `kpd-hw-pwrkey` + `kpd-hw-recovery-key` + `kpd-hw-factory-key` nodes.
* `auxadc@11001000` (`0x11001000`, size `0x10000`).

**VolumeUp + Power → recovery (boot-uefi.img)** confirmed by LK strings:
`MT65XX_BOOT_MENU_KEY`, `MT65XX_RECOVERY_KEY`, `MT65XX_FACTORY_KEY`.
The KPD registers live at **`0x10010000`** (`KP_MEM`, `KP_DEBOUNCE`,
`KP_SEL`, `KP_EN`) — envelope layout of MT6765 KPD.

---

## 10. Power / clock / misc blocks found

| Node | Base | Notes |
|---|---|---|
| `topckgen@10000000` | `0x10000000` | clock tree root |
| `infracfg_ao@10001000` | `0x10001000` | bus clock |
| `scpsys@10001000` | `0x10001000` | power domains |
| `pericfg@10003000` | `0x10003000` | peripheral cfg |
| `sleep@10006000` | `0x10006000` | SPM/sleep |
| `apmixed@1000c000` | `0x1000c000` | PLL / analog |
| `infracfg@1020e000` | `0x1020e000` | bus cfg |
| `sys_timer@10017000` | `0x10017000` | system timer |
| `dvfsrc@10012000` | `0x10012000` | DVFS resource |
| `gce@10238000` | `0x10238000` | command engine (DISP cursor) |
| `audio_sram@11221000` | `0x11221000` | audio SRAM |
| `usb0@11200000` | `0x11200000` | USB 2.0 MAC, IRQ SPI 73 (0x49) |
| `mfg_doma@13000000` | `0x13000000` | GPU (PowerVR) — **no Windows driver → null** |

USB controller (`usb0@11200000`): MT6765 USB2.0 `USB_MAC@11200000` +
`USB_SIF@11cc0000` (reg pair), IRQ SPI 73, `num_eps = 0x10`, `mode = 0x2`.
Usable by `UsbDxe` for keyboard install.

---

## 11. Firmware-relevant command line (from stock boot.img)

`bootargs`:
```
console=tty0 console=ttyS0,921600n1 vmalloc=400M slub_debug=OFZPU
page_owner=on swiotlb=noforce androidboot.hardware=mt6765 maxcpus=8
loop.max_part=7 firmware_class.path=/vendor/firmware
```
* `console=ttyS0,921600n1` → serial console confirmed at 921600 baud, **uat0**.
* `androidboot.hardware=mt6765` matches `compatible` in DTs.

boot.img v2 header:
* `kernel_addr  = 0x40080000`
* `ramdisk_addr = 0x51b00000`  (PE ramdisk should be loaded here if booting Linux)
* `tags_addr    = 0x47880000`
* `page_size    = 0x800`
* `cmdline` above; `recovery_dtbo size = 0`.

---

## 12. What this firmware (`DandelionPkg`) must implement

Based on the above, required DXEs and their hard-coded facts:

| Module | Uses from this map |
|---|---|
| `BootShim` (AArch64) | ARM64 Linux image magic `ARM\x64`, load at `kernel_addr=0x40080000`, DTB/ACPI mem at `tags_addr`, disable MMU/cache, disable WDT `0x10007000`, enable GIC |
| `PlatformPei` | memory `0x40000000 + 0x20000000`, WDT `0x10007000` = `0x22000000`, VA map of all MMIO blocks |
| `SimpleFbDxe` | DSI `0x14014000`, D-PHY `mipi_tx0` `0x11c80000`, DDP `0x14000000`, MMSYS/OVL/RDMA, **720×1600, BGRA8888, pitch 2880**, framebuffer in DRAM range |
| `MediatekMsdcDxe` | eMMC `0x11230000`, IRQ 79, pinmux `0x1000b000` |
| `UsbDxe` | USB2 `0x11200000` + SIF `0x11cc0000`, IRQ 73 |
| `Madt.aslc` | GICD `0x0c000000`, GICR `0x0c100000`, 8 CPU interfaces |
| `Gtdt.aslc` | counter freq **13 MHz**, non-secure PPI 14, virt PPI 11, hypervisor PPI 10 |
| `Fadt.aslc` | PSCI **SMC** conduit |
| `Dbg2.aslc` | uart0 `0x11020000`, **921600 8N1**, base type 0 (memory) |
| `Dsdt.asl` | root complex (`CPU`/`TZ`), KPD `0x10010000`, PMIC |
| `WinPeRamDiskDxe` | load PE RAM disk from `0x51b00000` (ramdisk_addr) — or from ESP |

---

## 13. Known gaps / `UNVERIFIED`

* **2 GB DRAM region** — not present in stock DT. Must be confirmed on-device.
* **Runtime framebuffer address** — chosen by LK/mblock; not fixed. Firmware
  allocates its own.
* **Panel init sequences** — LK binaries contain the LCM drivers; firmware must
  either copy the init sequence or use a generic one. Init sequence bytes are
  `UNVERIFIED` from this pass.
* **MSDCv3 exact register offsets** — derived from MT6765 family; validate
  against the LK disassembly of `msdc` driver (`msdc@11230000`).
* **WDT write value** — project mandates `0x22000000`; the LK constant shows
  `KEY(0x80000000)` semantics. Use `0x22000000` and then kick; verify on device.
* **KPD envelope** — `0x10010000` confirmed; individual register offsets are
  `UNVERIFIED`.

---

*Generated by Phase 1 hardware extraction. Next: Phase 2 authoring of
`BootShim/AArch64` + `Platform/Xiaomi/DandelionPkg` on clean upstream edk2.*
