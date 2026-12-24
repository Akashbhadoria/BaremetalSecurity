# Day 04 — Two-Stage Bootloader (`BOOT` + `APP`), Clean Teardown & `VTOR` Relocation (Arduino UNO Q / STM32U585)

Split the monolithic bare-metal firmware into two independent Cortex-M33 images—an immutable bootloader/recovery image (`BOOT` at `0x08000000`) and a separately linked application (`APP` at `0x08008000`)—with a fixed `.shared` warm-reset mailbox, full peripheral/clock/MPU teardown, and relocated `VTOR` exception dispatch verified on the **Arduino UNO Q (STM32U585)**.

---

## Bootloader Architecture & Slot Design Notes

### 1. The Four Problems Solved by Separating `BOOT` and `APP`

| Problem | Failure Mode Without a Bootloader | How Two-Stage Boot + Slots Solve It |
|---|---|---|
| **Atomicity** | Power drops mid-erase/write while updating the running app, leaving half-erased flash. | Write updates into a separate staging slot (`Slot B`) while `Slot A` stays intact. |
| **Integrity & Authenticity** | Corrupted or tampered binary executes straight out of reset. | `BOOT` validates vector sanity (Day 04), then header, **SHA-256**, and signature before jumping (Day 05). |
| **Rollback / Fallback** | A valid, signed update crashes shortly after boot. | Boot new firmware in *test* mode and revert unless `APP` confirms itself (`image_ok`). |
| **Resilience** | Buggy or compromised application overwrites the bootloader. | Isolate `BOOT` in low flash pages (`0x08000000`) and enforce immutability with hardware Option Bytes (`WRP` / `HDP`). |

### 2. MCUboot Image Format & Slot Strategies
```text
[ Header (e.g., 512 B) ]  -> ih_magic (0x96f3b83d), ih_hdr_size, ih_img_size, ih_ver, flags
[ Firmware Payload     ]  -> Vector table (_estack, _reset) at slot_base + ih_hdr_size
[ TLV Trailer          ]  -> SHA-256 digest, key hash/ID, digital signature
[ Status Trailer (end) ]  -> swap state, copy_done, image_ok
```

| Strategy | How New Firmware Executes | Automatic Rollback? | Trade-Off |
|---|---|---|---|
| **Overwrite-only** | `BOOT` erases `Slot A` and copies `Slot B` into `Slot A`. | **No** | Simplest logic; broken app falls back to recovery mode. |
| **Swap (`swap-move` / scratch)** | Page-by-page `Slot A` ↔ `Slot B` swap tracked in the status trailer. | **Yes** | Both images link at `Slot A`; extra flash wear per swap. |
| **Direct-XIP / Dual-Bank** | Jump directly to whichever slot holds the newest valid image. | **Yes** | Zero copy wear and fastest boot; requires per-slot linking or `SWAP_BANK`. |

* **Test-and-Confirm Loop:** After swapping a new image into `Slot A`, `BOOT` sets `copy_done = 1` and leaves `image_ok = 0xFF`. If the new `APP` crashes or resets before confirming (`image_ok = 1`), `BOOT` reverts to the previous image on the next boot.

---

## STM32U585 Bank 1 Partition Map (Bank 2 Untouched)

Because Day 03 revealed an existing `\x7fELF` header (`0x464c457f`) at the start of Bank 2 (`0x08100000`) and Day 02 stored data at Bank 2 Page 127 (`0x081FE000`), Day 04 stays strictly inside **Bank 1** (1 MB, 128 × 8 KB pages):

| Region | Address Range | Size (8 KB Pages) | Role |
|---|---|---|---|
| **`BOOT`** | `0x08000000`–`0x08007FFF` | 32 KB (Pages 0–3) | Bootloader + Day 03 recovery stub |
| **`SLOT A` (`APP`)** | `0x08008000`–`0x0807FFFF` | 480 KB (Pages 4–63) | Primary application (`VTOR = 0x08008000`) |
| **`SLOT B`** *(reserved)* | `0x08080000`–`0x080F7FFF` | 480 KB (Pages 64–123) | Future staging slot for signed updates |
| **`META / SCRATCH`** *(reserved)* | `0x080F8000`–`0x080FFFFF` | 32 KB (Pages 124–127) | Future update state / trailer pages |
| **`Bank 2`** *(untouched)* | `0x08100000`–`0x081FFFFF` | 1 MB | Existing `\x7fELF` at `0x08100000` + Day 02 quad-word at `0x081FE000` |

### Fixed Cross-Binary SRAM Mailbox (`.shared`)
With two separate ELFs, `.bss` sizes differ, so placing `s_boot_magic` after `.bss` would assign it different addresses in `boot.elf` and `app.elf`. Both `boot.ld` and `app.ld` carve out a fixed 16-byte `shared` region at `0x20000000` and start `sram` at `0x20000010` (`LENGTH = 0x2FFF0`, `_estack = 0x20030000`), guaranteeing `s_boot_magic` resolves to **`0x20000000`** in both images.

---

## Teardown & Cortex-M33 Handoff Sequence

Before branching into `APP`, `boot.c` validates the application vector table (`app_vector_valid()`: non-zero 8-byte-aligned `SP` in SRAM, odd Thumb bit on `PC`, `PC` within `[APP_BASE, APP_END)`) and performs a full reset-like teardown (`deinit_before_jump()`):

1. Drain `LPUART1` (`TC` flag) so the final boot log finishes transmitting.
2. Mask interrupts (`cpsid i`) until `APP` finishes configuring its own vector table and calls `cpsie i`.
3. Stop `SysTick` (`CTRL = 0`, `LOAD = 0`, `VAL = 0`) and clear pending `SysTick` / `PendSV` (`SCB_ICSR` bits 25 & 27).
4. Disable and clear all NVIC external IRQs (`ICER` / `ICPR` blocks).
5. Disable `MPU_CTRL` so `APP` starts from a clean default memory map and enables its own PMSAv8 `XN` MPU. *(Hardware immutability of `BOOT` in production relies on Option Bytes `WRP` / `HDP`, not software MPU rules.)*
6. Disable `LPUART1` and clear pending RX errors/data.
7. Return `SYSCLK` to 4 MHz `MSIS`, disable `PLL1`, and drop `FLASH->ACR` wait states to `0` so `APP`'s `clock_init_160mhz()` can safely reprogram `PLL1CFGR` / `PLL1DIVR`.
8. Execute `arch_jump()` in a register-only inline assembly block: clear **`MSPLIM` = 0** (prevents false `STKOF` when switching stacks), write **`SCB_VTOR = APP_BASE`**, execute `dsb`/`isb`, reset `CONTROL = 0`, load **`MSP = app_sp`**, and branch via `bx app_pc` with zero stack reads after switching `MSP`.

### Build Toolchain Updates (`Makefile`)
* Switched compiler target from `-mcpu=cortex-m4 -mfpu=fpv4-sp-d16` to **`-mcpu=cortex-m33 -mfpu=fpv5-sp-d16`** (matching `CPUID = 0x410fd214`).
* Added `common.h`, `boot.ld`, and `app.ld` as explicit prerequisites so linker edits always trigger rebuilds.
* Shared RM0456 register structs (`RCC`, `FLASH`, `LPUART1`) and helpers live in `common.h` as `static inline` to stay clean under `-Werror`.

---

## Build, Flash & Verify

### 1. Build Both Images
```bash
make clean && make
arm-none-eabi-nm boot.elf | grep -E "s_boot_magic|_ebss|_estack|_reset"
arm-none-eabi-nm app.elf  | grep -E "s_boot_magic|_ebss|_estack|_reset"
```

### 2. Flash via GDB (Captured Session)
```gdb
(gdb) monitor reset halt
CPU in Non-Secure state
[stm32u5.cpu] halted due to breakpoint, current mode: Thread 
xPSR: 0xf9000000 pc: 0x08000aa4 msp: 0x20030000
(gdb) load boot.elf
Loading section .vectors, size 0x270 lma 0x8000000
Loading section .text, size 0xcd8 lma 0x8000270
Loading section .ARM.exidx.text.__udivmoddi4, size 0x8 lma 0x8000f48
Start address 0x08000980, load size 3920
Transfer rate: 1 KB/sec, 1306 bytes/write.
(gdb) load app.elf 
Loading section .vectors, size 0x270 lma 0x8008000
Loading section .text, size 0x970 lma 0x8008270
Loading section .ARM.exidx.text.__udivmoddi4, size 0x8 lma 0x8008be0
Loading section .data, size 0x4 lma 0x8008be8
Start address 0x08008710, load size 3052
Transfer rate: 977 bytes/sec, 763 bytes/write.
(gdb) x/2wx 0x08000000
0x8000000 <tab>:        0x20030000      0x08000981
(gdb) x/2wx 0x08008000
0x8008000:      0x20030000      0x08008711
(gdb) monitor reset run
(gdb) x/4wx 0x081fe000
0x81fe000:      0xdeadbeef      0x12345678      0x00000001      0xcafebabe
```

*(The 8-byte `.ARM.exidx.text.__udivmoddi4` section in both ELFs is `libgcc` unwind metadata pulled in by the 64-bit baud-rate division; the 4-byte `.data` section in `app.elf` is `sram_stub`.)*

### 3. Captured `/dev/ttyHS1` Output (`115200 8N1`)
*Terminal 1 (`stty -F /dev/ttyHS1 115200 raw -echo -crtscts -hupcl && cat /dev/ttyHS1`), commands sent via `printf` from Terminal 2 (`'!'`, `'f'`, `'q'`, then `'f'` in app mode):*

```text
[BOOT] day04-v1 clk=160000000 VTOR=0x08000000 shared=0x20000000
[BOOT] Send 'R' within 2s for recovery...
[BOOT] Jumping -> APP_BASE=0x08008000 SP=0x20030000 PC=0x08008711

[APP] day04-v1 running! clk=160000000 VTOR=0x08008000 shared=0x20000000
[APP] Keys: '!' = reboot to BOOT recovery | 'f' = test APP MemManage fault

[APP] Writing shared magic & resetting to BOOT...

[BOOT] day04-v1 clk=160000000 VTOR=0x08000000 shared=0x20000000

=== BOOT RECOVERY (noinit-magic) ===

[RECOVERY] H=help V=ver F=flash M=page127 X=reset Q=boot_app
rec> f

[FLASH] OPTR=0x1feff8aa RDP=0x000000aa TZEN=0 SWAP=0 nSWBOOT0=1
  OTP[0]=0xffffffff  Bank2_P127[0]=0xdeadbeef
  APP[0..1]=0x20030000 0x08008711  Bank2[0]=0x464c457f
rec> q
[BOOT] Jumping -> APP_BASE=0x08008000 SP=0x20030000 PC=0x08008711

[APP] day04-v1 running! clk=160000000 VTOR=0x08008000 shared=0x20000000
[APP] Keys: '!' = reboot to BOOT recovery | 'f' = test APP MemManage fault

[APP] Calling SRAM stub (expect [APP MemManage])...

[APP MemManage] VTOR=0x08008000 CFSR=0x00000001 IACCVIOL=1
```

---

## Hardware Verification Summary

* **Two-image footprint:** `boot.elf` occupies **3,920 bytes** (`0x08000000`–`0x08000F50`), leaving ~28 KB free in the 32 KB `BOOT` partition for Day 05 cryptographic verification; `app.elf` occupies **3,052 bytes** starting at `0x08008000`.
* **Clean `VTOR` relocation:** Vector table moved from `0x08000000` (`BOOT`) to `0x08008000` (`APP`), confirmed both by `APP`'s startup print and by `APP`'s `SysTick_Handler` blinking `LED3_G` every 500 ms.
* **Cross-ELF `.shared` handoff:** Both images resolved `shared = 0x20000000`. Sending `!` from `APP` persisted `RECOVERY_MAGIC` (`0xB00710AD`) across `AIRCR.SYSRESETREQ` straight into `BOOT RECOVERY (noinit-magic)`, and sending `q` cleanly resumed `APP`.
* **Fault isolation verified:** Sending `f` inside `APP` invoked `sram_stub`, tripped `APP`'s own PMSAv8 `XN` MPU, and vectored directly into **`[APP MemManage]`** (`VTOR = 0x08008000`, `CFSR = 0x00000001`, `IACCVIOL = 1`).
* **Observed LED quirk on fault:** `LED3_G` stayed solid while `LED3_R` blinked rapidly because `f` arrived while `LED3_G` was on, and `APP`'s `MemManage_Handler()` enters its red-blink loop without calling `led_set(LED3_G, false)` first.
* **Bank 2 intact:** `x/4wx 0x081fe000` retained Day 02's `0xdeadbeef 0x12345678 0x00000001 0xcafebabe`, and `Bank2[0]` remained `0x464c457f` (`\x7fELF`).

---

## References
* Memfault Interrupt — *Device Firmware Update Cookbook* (Stages 1–3: Flash Layout, Minimal Bootloader, Vector Relocation & Handoff)
* MCUboot — *Design Document* (Image Format, TLVs, Swap & Revert State Machine)
* STMicroelectronics **RM0456** — *STM32U5 Series Reference Manual* (`RCC`, `FLASH`, `LPUART`)
* Arm — *Armv8-M Architecture Reference Manual* (`VTOR`, `MSPLIM`, `SCB`, PMSAv8 `MPU`)
