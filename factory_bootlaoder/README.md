# Day 03 — ROM Bootloader (AN2606), USB DFU & Bare-Metal Recovery Loader (Arduino UNO Q / STM32U585)

Study of the **STM32U585** factory boot architecture (**AN2606**), the **USB DFU 1.1** state machine, and implementation of a minimal, **interrupt-free polled recovery loader** on the **Arduino UNO Q (Cortex-M33)**—built directly on Day 01's hardened bring-up (`MPU XN`, `MSPLIM`, fault handlers) and Day 02's `FLASH->OPTR` / Bank 2 ECC flash baseline.

---

## Factory Bootloader & USB DFU Reference

### 1. ST System Memory ROM Bootloader (`AN2606`)
From Day 02's readout, `FLASH->OPTR` is **`0x1feff8aa`** (`RDP = 0xAA`, `TZEN = 0`, `SWAP_BANK = 0`, **`nSWBOOT0 = 1`**, **`nBOOT0 = 1`**). With `nSWBOOT0 = 1`, reset samples the physical **`BOOT0`** pin:
* **`BOOT0 = 0`** → executes User Flash (`0x08000000`).
* **`BOOT0 = 1`** → enters immutable ST System Memory ROM (`0x0BF90000` non-secure view), supporting USART, I2C, SPI, FDCAN, and USB DFU (exact pin muxes and detection order defined in **AN2606**).
* **UART Handshake:** Host transmits **`0x7F`** for automatic baud-rate lock; ROM replies **`0x79` (`ACK`)**. Commands are sent as opcode + bitwise complement pairs (e.g., `0x00 0xFF` **Get**, `0x02 0xFD` **Get ID**; verify `DEV_ID` such as `0x0482` against AN2606/RM0456).
* **Auth Model vs. TI MSPM0 BSL:** MSPM0 uses a per-device 256-bit password hash in `NONMAIN` flash; STM32U585 has no per-device ROM password in `RDP Level 0` and instead gates access via lifecycle Option Bytes (`RDP Level 1/2`, `BOOT_LOCK`, `nSWBOOT0`/`nBOOT0`).

### 2. USB DFU 1.1 — The 4 Phases

| Phase | Control Requests | What Happens |
|---|---|---|
| **1. Enumeration** | `GET_DESCRIPTOR` | Host reads descriptors including the DFU Functional Descriptor (`bmAttributes`, `wDetachTimeOut`, `wTransferSize`). |
| **2. Detach & Reset** | `DFU_DETACH` (`0`) | Device resets and re-enumerates in DFU mode (Class `0xFE`, Subclass `0x01`, Protocol `0x02`). STM32 alternate settings expose Flash, Option Bytes, and OTP separately. |
| **3. Block Transfer** | `DFU_DNLOAD` (`1`), `DFU_GETSTATUS` (`3`) | Fixed-size blocks are downloaded while the host polls `dfuDNBUSY` → `dfuDNLOAD_IDLE`. Ends with a zero-length `DFU_DNLOAD`. |
| **4. Manifestation** | `DFU_GETSTATUS` (`3`) | Enters `dfuMANIFEST_SYNC` / `dfuMANIFEST` / `dfuMANIFEST_WAIT_RESET`, commits the image, and resets into the application. |

*(Additional class requests: `DFU_UPLOAD` (`2`), `DFU_CLRSTATUS` (`4`), `DFU_GETSTATE` (`5`), `DFU_ABORT` (`6`).)*

### 3. Local Update Trade-Offs

| Bootloader Type | Survives Wiped Bank 1 Flash? | Physical Access Needed? | Field-Updatable? |
|---|---|---|---|
| **ROM / Serial BSL (`AN2606`)** | **Yes** (Mask ROM) | Yes (`BOOT0` / serial pins) | No (fixed at fab) |
| **USB DFU (ROM)** | **Yes** (Mask ROM) | Yes (USB + `BOOT0` or detach) | No (ROM) / Yes (app DFU) |
| **Recovery Loader (Flash)** | **No** if inside Bank 1 sector 0 *(unless write-protected/separate)* | Usually (UART/USB/button) or host MCU | Yes (via multi-stage boot) |

---

## What This Firmware Implements

* **Typed `struct lpuart` (`0x46002400` NS):** Replaces raw macros with an RM0456 register struct verified at compile time with `_Static_assert(offsetof(...))` (`CR1`, `BRR`, `RQR`, `ISR`, `ICR`, `RDR`, `TDR`, `PRESC`, size `0x30`).
* **Non-Blocking UART RX with Error Clearing:** `uart_try_read_byte()` clears `PE`, `FE`, `NE`, and `ORE` via `LPUART1->ICR` so line noise cannot stall RX, then polls `RXNE` (`BIT(5)`).
* **Consume-Once `.noinit` Warm-Reset Flag:** Places `s_boot_magic` (`RECOVERY_MAGIC = 0xB00710AD`) in a custom `.noinit (NOLOAD)` SRAM section outside `.bss` so `_reset` preserves it across `SCB_AIRCR.SYSRESETREQ` warm resets, then zeroes it immediately on entry so crashes never loop in recovery.
* **`MSPLIM` Guards `.noinit`:** Updates `stack_limit_init()` to load `_enoinit` (8-byte aligned) into `MSPLIM`, preventing stack overflows from overwriting either `.bss` globals or `s_boot_magic`.
* **Zero-Interrupt Polled Recovery Loader:** Uses polled `SysTick` (`TICKINT = 0`, polling `COUNTFLAG` bit 16) and polled `LPUART1` I/O. Wait for `TC` (`BIT(6)`) before issuing `AIRCR_SYSRESET` (`0x05FA0004`) so the last log byte finishes shifting out cleanly.
* **Two Active Entry Triggers:**
  1. **`.noinit` warm reset (`noinit-magic`):** Send `!` while the normal application runs to write `RECOVERY_MAGIC` and trigger a warm reset straight into recovery.
  2. **2-second boot window (`uart-key`):** Send `R` / `r` during the 2 s green-LED window after reset.
* **Day 01 & Day 02 Continuity:** Runs with `TEST_MPU_FAULT 0` (PMSAv8 `XN` MPU + `MSPLIM` active) and `ENABLE_FLASH_WRITE 0` (guards the unused Day 02 write helpers under `-Werror=unused-function` while keeping read-only `flash_dump_info()`).

### Recovery Commands & Mode LEDs

| Command | Action |
|---|---|
| `H` / `?` | Print command help menu |
| `V` | Print stub version (`day03-v1`), `SYSCLK`, `VTOR`, and `CPUID` |
| `F` | Read-only `FLASH->OPTR`, `OTP[0]`, `Bank1[0..1]`, and `Bank2[0]` dump |
| `M` | Dump Day 02's 128-bit quad-word at Bank 2 Page 127 (`0x081FE000`) |
| `X` | Wait for `TC`, then trigger warm reset via `AIRCR.SYSRESETREQ` |
| `Q` | Exit recovery and continue into the main blink loop |

| Mode | Active LED | Pattern |
|---|---|---|
| **2 s Boot Window** | `LED3_G` (`PH11`) | Solid on |
| **Recovery Loader** | `LED3_B` (`PH12`) | Fast blink (120 ms) |
| **Normal Application** | `LED3_R` (`PH10`) | 500 ms blink *(color can also be changed live in GDB via `s_led`: `0x070A` R / `0x070B` G / `0x070C` B)* |

---

## Linker Placement (`.noinit`) & Build Verification

### `link.ld` Section (Immediately After `.bss`)
```ld
  .noinit (NOLOAD) : {
    . = ALIGN(8);
    _snoinit = .;
    *(.noinit*)
    . = ALIGN(8);
    _enoinit = .;
  } > sram
```
> **Case-Sensitivity Fix:** GNU `ld` memory regions are case-sensitive. The linker script defines lowercase `sram` (`ORIGIN = 0x20000000, LENGTH = 192k`), so an earlier `> SRAM` silently placed `.noinit` at `0x00000000`. Because the `Makefile` did not list `link.ld` as a rebuild dependency, a clean rebuild (`make clean && make`) was required after changing line 36 to `> sram`.

### Verified Symbol Order (`arm-none-eabi-nm`)
```bash
make clean && make
arm-none-eabi-nm firmware.elf | grep -E "sbss|ebss|snoinit|boot_magic|enoinit|estack"
```
```text
20000010 B _ebss
20000018 B _enoinit
20030000 R _estack
20000008 B _sbss
20000010 B _snoinit
20000010 b s_boot_magic
```
Ordering invariant confirmed: `_sbss` (`0x20000008`) < `_ebss` (`0x20000010`) <= `_snoinit` / `s_boot_magic` (`0x20000010`) < `_enoinit` (`0x20000018`) < `_estack` (`0x20030000`).

---

## Flash & Interactive Serial Usage (`/dev/ttyHS1`)

### 1. Load & Run via GDB
```bash
arm-none-eabi-gdb -nx firmware.elf
```
```gdb
monitor reset halt
load
monitor reset run
```

### 2. Two-Way Console (Two-Terminal Built-In Linux Method)
*Terminal 1 (raw 115200 8N1 listener):*
```bash
stty -F /dev/ttyHS1 115200 raw -echo -crtscts -hupcl
cat /dev/ttyHS1
```
*Terminal 2 (send single-byte commands; no Enter required):*
```bash
printf '!' > /dev/ttyHS1   # from app mode: set .noinit magic & warm-reset to recovery
printf 'V' > /dev/ttyHS1   # version, CPUID, VTOR, clock
printf 'F' > /dev/ttyHS1   # OPTR, OTP[0], Bank headers
printf 'M' > /dev/ttyHS1   # Bank 2 Page 127 dump
printf 'H' > /dev/ttyHS1   # help menu
printf 'X' > /dev/ttyHS1   # warm reset (verifies s_boot_magic cleared)
```
*(Alternatively, use a single interactive window such as `picocom -b 115200 /dev/ttyHS1` or `screen /dev/ttyHS1 115200`.)*

---

## Captured `/dev/ttyHS1` Output

```text
[APP] Setting .noinit magic & rebooting to recovery...
hello
12345
0
4294967295
clk=160000000 Hz, brr=0x00056ce4, ok Z
neg=-42 pct=100%
VTOR=0x08000000 MPU_REGIONS=8 stub=0x20000004

=== ENTERING RECOVERY LOADER (noinit-magic) ===

[RECOVERY] Commands:
  H/? : help
  V   : version, CPUID, VTOR, clock
  F   : read-only FLASH->OPTR & Bank headers
  M   : dump Bank 2 Page 127 (0x081FE000)
  X   : warm reset (normal boot)
  Q   : quit recovery -> continue to app
rec> V
  stub=day03-v1 clk=160000000 Hz VTOR=0x08000000 CPUID=0x410fd214
rec> F 
F

[FLASH] OPTR=0x1feff8aa
  RDP=0x000000aa (0xAA=L0, 0x55=L0.5, 0xCC=L2) TZEN=0 SWAP_BANK=0
  nSWBOOT0=1 nBOOT0=1
  OTP[0]=0xffffffff  Bank2_P127[0]=0xdeadbeef
  Bank1[0..1]=0x20030000 0x08000aa5  Bank2[0]=0x464c457f
rec> M
  0x081FE000: 0xdeadbeef 0x12345678 0x00000001 0xcafebabe
rec> H

[RECOVERY] Commands:
  H/? : help
  V   : version, CPUID, VTOR, clock
  F   : read-only FLASH->OPTR & Bank headers
  M   : dump Bank 2 Page 127 (0x081FE000)
  X   : warm reset (normal boot)
  Q   : quit recovery -> continue to app
rec> X
  Resetting via AIRCR.SYSRESETREQ...
hello
12345
0
4294967295
clk=160000000 Hz, brr=0x00056ce4, ok Z
neg=-42 pct=100%
VTOR=0x08000000 MPU_REGIONS=8 stub=0x20000004
[BOOT] Send 'R' within 2s for recovery...
```

---

## Decoding the Hardware Results & Follow-Up Notes

* **Warm-reset handoff verified (`noinit-magic` → `X`):** Typing `!` persisted `RECOVERY_MAGIC` across `AIRCR.SYSRESETREQ` and bypassed the 2 s prompt directly into recovery. Issuing `X` returned to `[BOOT] Send 'R' within 2s for recovery...`, proving `s_boot_magic` was consumed and cleared on entry.
* **`CPUID = 0x410fd214`:** Decodes to **Arm (`0x41`) Cortex-M33 (`0xD21`) r0p4**.
* **`Bank1[0..1] = 0x20030000 0x08000aa5`:** `_estack` followed by `_reset | 1` (Thumb bit set).
* **Day 02 flash data intact:** `M` confirms `0x081FE000` still holds `0xdeadbeef 0x12345678 0x00000001 0xcafebabe`.
* **Heads-up for Day 04 (`Bank2[0] = 0x464c457f`):** Little-endian ASCII `7f 45 4c 46` is **`\x7fELF`**. An ELF image is currently sitting at the start of Bank 2 (`0x08100000`)—leave Bank 2 Page 0 untouched until you inspect what lives there before planning multi-slot layouts.
* **Build cleanup backlog:** Current `Makefile` flags pass `-mcpu=cortex-m4 -mfpu=fpv4-sp-d16` and omit `link.ld` from dependencies; plan to update to `-mcpu=cortex-m33 -mfpu=fpv5-sp-d16` and add `link.ld` as a prerequisite on `firmware.elf`.

---

## References
* STMicroelectronics **AN2606** — *STM32 Microcontroller System Memory Boot Mode* (STM32U575/U585)
* STMicroelectronics **RM0456** — *STM32U5 Series Arm-based 32-bit MCUs Reference Manual* (`LPUART`, `FLASH`, `RCC`)
* USB-IF — *USB Device Firmware Upgrade (DFU) Specification, Rev 1.1*
* MCUboot — *Serial Recovery Protocol* documentation
