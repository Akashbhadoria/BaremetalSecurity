# Day 01 — Bare-Metal Cortex-M33 Bring-Up, LPUART1 & PMSAv8 MPU (Arduino UNO Q / STM32U585)

Zero-HAL, register-level firmware bring-up and CPU core hardening for the **Arduino UNO Q (STM32U585, Arm Cortex-M33 / Armv8-M)** built directly against ST Reference Manual **RM0456** and the Armv8-M Architecture Reference Manual.

This module establishes the boot, logging, fault-telemetry, and memory-protection baseline used across the rest of the firmware security roadmap.

---

## What This Firmware Implements

### 1. Minimal Startup & Memory Initialization
* Custom vector table (`.vectors`) placing `_estack`, `_reset`, `HardFault_Handler`, `MemManage_Handler`, `UsageFault_Handler`, and `SysTick_Handler`.
* Bare-metal `_reset` routine zeroing `.bss` and copying `.data` from flash (`_sidata`) into SRAM before calling `main()` (uses `__attribute__((noreturn))` without `naked` to avoid undefined stack-frame behavior in C).
* Compile-time checked MMIO layout for `RCC` using `struct rcc` and `_Static_assert(offsetof(...))` guards against RM0456.

### 2. Clock Tree, Power & Peripherals
* **160 MHz `SYSCLK` via `PLL1`:** Enables `PWR`, scales VCORE to **Range 1** (`VOS = 11`), configures 4 flash wait states (`FLASH_ACR` latency = `4` for `LPM = 0`), locks `PLL1` from 4 MHz `MSIS` (`M = /1`, `N = 80`, `R = /2`), and switches `SYSCLK` to `PLL1` with timeout fallbacks to 4 MHz.
* **GPIO & `VDDIO2`:** Enables independent Port G I/O power (`PWR_SVMCR.IO2SV`) and drives active-low RGB status LEDs (`PH10`–`PH12`).
* **Polled `LPUART1` & Custom `uart_printf`:** Routes `PG7`/`PG8` to `AF8`, calculates `LPUART1_BRR` dynamically from the active clock (`256 * freq / 115200`), and implements a zero-libc `uart_printf` (`%s`, `%u`, `%d`, `%x`, `%c`, `%%`) safe to call inside fault handlers.
* **`SysTick`:** 1 kHz tick driving a rollover-safe non-blocking LED timer.

### 3. Cortex-M33 Core Hardening & Fault Telemetry
* **Armv8-M PMSAv8 MPU (`W^X`):** Configures Region 0 across STM32U585's non-power-of-2 **768 KB SRAM** (`0x20000000`–`0x200BFFFF`) as Read-Write and **Execute-Never (`XN = 1`)**, using `MPU_MAIR0` (Normal, Non-cacheable), `PRIVDEFENA`, and `dsb`/`isb` barriers.
* **Hardware Stack Limit (`MSPLIM`):** Guards the top of `.bss` (`_ebss`, 8-byte aligned) in hardware so stack overflows trap immediately into `UsageFault` (`STKOF`) instead of silently corrupting global state.
* **Fault Diagnostics:** Enables `MEMFAULTENA` and `USGFAULTENA` in `SCB_SHCSR` so violations report `SCB_CFSR`, `MMFSR`, `SCB_MMFAR`, and `SCB_HFSR` over `LPUART1` instead of entering silent Lockup.
* **Live Verification Stub:** Executes a 2-instruction Thumb stub (`bx lr; nop`) located in `.data` (SRAM) once *before* enabling the MPU (succeeds) and once *after* enabling `XN` (traps into `MemManage_Handler`).

---

## Hardware & Pin Map (Arduino UNO Q / STM32U585)

| Function | Pin | Config | Notes |
|---|---|---|---|
| `LED3_R` | `PH10` | Output (Active Low) | Normal blink / fast blink on `MemManage` fault |
| `LED3_G` | `PH11` | Output (Active Low) | Status LED |
| `LED3_B` | `PH12` | Output (Active Low) | Status LED |
| `LPUART1_TX` | `PG7` | `AF8` | 115200 8N1 console (`VDDIO2` enabled via `IO2SV`) |
| `LPUART1_RX` | `PG8` | `AF8` | 115200 8N1 console |

### Key Memory & Register Bases (Non-Secure)

| Block | Base Address | Purpose |
|---|---|---|
| `FLASH` | `0x40022000` | Wait states (`FLASH_ACR`) |
| `GPIOA`–`GPIOH` | `0x42020000` (`+0x400/bank`) | Pin modes, `BSRR`, `AFR` |
| `LPUART1` | `0x46002400` | Serial telemetry |
| `PWR` | `0x46020800` | Voltage scaling (`VOSR`) & `VDDIO2` (`SVMCR`) |
| `RCC` | `0x46020C00` | Clocks, `PLL1`, peripheral clock gates |
| `SCB` / `MPU` / `SysTick` | `0xE000E010` / `0xE000ED00` | Core exceptions, `VTOR`, PMSAv8 MPU |
| `SRAM1 + SRAM2 + SRAM3` | `0x20000000`–`0x200BFFFF` | 768 KB contiguous SRAM (protected `XN`) |

---

## Build, Inspect & Run

### 1. Build & Verify Vector Table
```bash
make
rm-none-eabi-gdb -nx firmware.elf (monitor reset halt / load / monitor reset run) + cat /dev/ttyHS1
```
Confirm offset `0x00` holds `_estack` (top of SRAM) and offset `0x04` holds `_reset | 1` (odd address with Thumb bit set).

### 2. Toggle the MPU Fault Test
In `main.c`:
* `#define TEST_MPU_FAULT 1` — executes the SRAM stub before and after enabling the MPU to prove hardware `XN` enforcement.
* `#define TEST_MPU_FAULT 0` — keeps MPU + `MSPLIM` active and enters the normal 500 ms `SysTick` blink loop.

### 3. Expected `LPUART1` Output (`115200 8N1`, `TEST_MPU_FAULT = 1`)
```text
hello
12345
0
4294967295
clk=160000000 Hz, brr=0x56ce4, ok Z
neg=-42 pct=100%
VTOR=0x08000000 MPU_REGIONS=8 stub=0x20000004
1) Calling SRAM before MPU...
   OK (SRAM was executable by default)
2) MPU XN enabled; calling SRAM again...

[MemManage] CFSR=0x00000001 MMFSR=0x00000001 MMFAR=0x...
  IACCVIOL=1 DACCVIOL=0 MMARVALID=0
```
After printing the fault frame, `LED3_R` blinks rapidly via a busy-wait loop (since `SysTick` has lower priority than `MemManage`).

---

## Key Technical Notes & Takeaways

* **Why `MMARVALID = 0` on `IACCVIOL`:** In Armv8-M, `SCB_MMFAR` is only guaranteed valid on **data** access violations (`DACCVIOL`). On instruction-fetch violations (`IACCVIOL`), the faulting address is already the stacked `PC` on the exception frame.
* **PMSAv8 vs. PMSAv7:** Armv8-M replaces Armv7-M's power-of-2 size/alignment rule with 32-byte-aligned base/limit registers (`RBAR`/`RLAR`), allowing a single region to cover STM32U585's 768 KB SRAM. However, overlapping enabled regions are illegal in PMSAv8 and trigger a fault.
* **Why `PRIVDEFENA` is set:** Enabling `MPU_CTRL.ENABLE` alone makes all unmapped regions inaccessible—including Flash and MMIO peripherals. `PRIVDEFENA` preserves the default memory map in privileged mode while enforcing explicit rules on Region 0.
* **Pipeline barriers:** `dsb()` ensures register writes complete before the core proceeds, and `isb()` flushes prefetched instructions so the next instruction obeys the newly enabled MPU policy.

---

## References
* STMicroelectronics **RM0456** — *STM32U5 Series Arm-based 32-bit MCUs Reference Manual*
* Armv8-M Architecture Reference Manual (Cortex-M33 SCB, `MSPLIM`, PMSAv8 MPU)
* Memfault Interrupt — *Fix Bugs and Secure Firmware with the MPU*
