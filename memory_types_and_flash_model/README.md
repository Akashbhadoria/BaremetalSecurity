# Day 02 — STM32U585 Memory Map, Option Bytes & 128-Bit ECC Flash Model (Arduino UNO Q)

Bare-metal exploration of the **Arduino UNO Q (STM32U585, Cortex-M33)** memory hierarchy, Option Bytes (`FLASH->OPTR`), dual-bank ECC NOR flash controller, and hardware write-once enforcement—built directly against ST Reference Manual **RM0456** with zero HAL dependencies.

This builds directly on Day 01's 160 MHz bring-up, `LPUART1` console (`/dev/ttyHS1`), `MSPLIM`, fault telemetry, and PMSAv8 `XN` MPU baseline.

---

## Memory Types Mapped to STM32U585

| Memory Type | STM32U585 Equivalent | Who Writes It | Erase Granularity | Typical Endurance | Do Keys Belong Here? |
|---|---|---|---|---|---|
| **Mask ROM** | System Memory (`0x0BF90000`–`0x0BFA8FFF`) | ST at fab (immutable) | None (read-only) | Infinite reads | **No** for per-device secrets (shared across chips); vendor bootloader / RSS only. |
| **NOR Flash** | 2 MB Dual-Bank ECC Flash (`0x08000000`–`0x081FFFFF`) | Debugger, bootloader, or firmware via `FLASH` | **8 KB page** (128 pages/bank); **128-bit (16-byte) quad-word** write | ~10k+ cycles | **Public keys** (write-protected); avoid raw private keys unless isolated (TrustZone / HDP / RDP). |
| **EEPROM** | *None on-chip* (emulated in NOR flash or external I2C/SPI chip) | Firmware or external programmer | 1 byte (external) | ~100k–1M cycles | **No** on external I2C/SPI EEPROM (trivially sniffed/dumped); config or wrapped blobs only. |
| **SRAM** | 768 KB `SRAM1+2+3` (`0x20000000`–`0x200BFFFF`) | CPU / DMA at runtime (volatile) | Byte/word overwrite (lost on power-off) | Unlimited | **Ephemeral/session keys only** — zeroize after use and protect from DMA/debug readout. |
| **Config / `NONMAIN` Flash** | **Option Bytes** (`FLASH->OPTR`, `WRP`, boot addresses) | ST defaults; OEM during provisioning | Dedicated option-byte reload (`OPTSTRT` / `OBL_LAUNCH`) | Flash-grade (rarely changed) | **Policies & locks** (`RDP`, `TZEN`, `WRP`, write-only `OEM1KEY`/`OEM2KEY`), not readable secrets. |
| **OTP / eFuses** | **512-byte OTP** (`0x0BFA0000`–`0x0BFA01FF`) | OEM / factory provisioning (quad-word write) | **None** — permanent once programmed | **1 write** | **Yes — Root of Trust anchor:** ROTPK hash, device identity anchors, monotonic anti-rollback bits. |

---

## What This Firmware Implements

* **Compile-Time Checked `struct flash` (`0x40022000` NS):** Replaces raw offset macros with a typed MMIO struct validated via `_Static_assert(offsetof(...))` against RM0456 (`ACR`, `NSKEYR`, `OPTKEYR`, `NSSR`, `NSCR`, `ECCR`, `OPTR`).
* **Read-Only `FLASH->OPTR` & `OTP` Inspector (`flash_dump_info()`):** Decodes `RDP`, `TZEN`, `SWAP_BANK`, `nSWBOOT0`, and `nBOOT0`, and peeks at `OTP[0]` (`0x0BFA0000`) and Bank 2 Page 127 (`0x081FE000`) without modifying Option Bytes or OTP.
* **Safe Bank 2 Page Erase (`flash_erase_bank2_page()`):** Clears prior write-1-to-clear status flags, unlocks `NSKEYR` (`0x45670123`, `0xCDEF89AB`), selects Bank 2 (`BKER=1`, `PNB=127`), starts the 8 KB erase, waits for `BSY=0`, and immediately re-locks `FLASH->NSCR`.
* **128-Bit Aligned Quad-Word Program (`flash_program_quadword()`):** Enforces 16-byte alignment and strict address bounds (`0x081FE000`–`0x081FFFF0`), writes four consecutive 32-bit words with `dsb()` barriers, waits for `BSY=0` and `WDW=0`, and re-locks `FLASH->NSCR`.
* **Live ECC Write-Once Verification:** Intentionally attempts a second quad-word write to the same address *without* erasing first to observe the STM32U585 hardware error response.

> **Safety Guardrails:** This firmware never touches `OPTKEYR`, `OPTSTRT`, `TZEN`, `RDP`, or the 512-byte OTP block. On STM32U585, setting `RDP = 0xCC` (Level 2) without provisioning `OEM2KEY` permanently locks out debug and boot-ROM access, and OTP bits can never be erased once written.

---

## Flash Layout & Key Registers (Non-Secure)

| Region / Register | Address | Details |
|---|---|---|
| `Bank 1` (Code & Vectors) | `0x08000000`–`0x080FFFFF` | 1 MB, 128 × 8 KB pages (current firmware runs at `0x08000000`) |
| `Bank 2` (Test Page 127) | `0x081FE000`–`0x081FFFFF` | Last 8 KB page of Bank 2 (safely isolated from firmware) |
| `Bank 2` (Page 126, reserved) | `0x081FC000`–`0x081FDFFF` | Companion page for future ping-pong journaling |
| `OTP` (512 bytes) | `0x0BFA0000`–`0x0BFA01FF` | Factory blank (`0xFFFFFFFF`), left read-only |
| `FLASH` control block | `0x40022000` | `ACR` (`0x000`), `NSKEYR` (`0x008`), `NSSR` (`0x020`), `NSCR` (`0x028`), `OPTR` (`0x040`) |

---

## Build, Flash & Verify

### 1. Build & Load via GDB
```bash
make
arm-none-eabi-gdb -nx firmware.elf
```
Inside GDB:
```gdb
monitor reset halt
load
monitor reset run
```

*(Optional pre-flight check before unlocking `NSKEYR`: run `x/17wx 0x40022000` while halted and confirm `NSCR` at `0x40022028` starts locked and `OPTR` at `0x40022040` ends in `...aa`.)*

### 2. Captured `/dev/ttyHS1` Output (`115200 8N1`)
```text
hello
12345
0
4294967295
clk=160000000 Hz, brr=0x00056ce4, ok Z
neg=-42 pct=100%
VTOR=0x08000000 MPU_REGIONS=8 stub=0x20000004

[FLASH] OPTR=0x1feff8aa
  RDP=0x000000aa (0xAA=L0, 0x55=L0.5, 0xCC=L2) TZEN=0 SWAP_BANK=0
  nSWBOOT0=1 nBOOT0=1
  OTP[0]=0xffffffff  Bank2_P127[0]=0xffffffff

[FLASH] Erasing Bank 2 Page 127 (0x081fe000)...
  erase=1  after[0]=0xffffffff  NSSR=0x00000000
  prog =1  NSSR=0x00000000
  read = 0xdeadbeef 0x12345678 0x00000001 0xcafebabe
  re-write without erase: ok=0 NSSR=0x00000088 (expect PROGERR/PGSERR)
```

### 3. Persistence Verification Across Reset
After resetting the board (without re-running the erase/write), read Bank 2 Page 127 directly from GDB:
```gdb
(gdb) x/4wx 0x081fe000
0x81fe000:      0xdeadbeef      0x12345678      0x00000001      0xcafebabe
```

---

## Decoding the Hardware Results

* **`OPTR = 0x1feff8aa`:**
  * `RDP = 0xAA`: Level 0 (open debug access).
  * `TZEN = 0`: TrustZone disabled (non-secure `0x08xxxxxx` / `0x4xxxxxxx` aliases active).
  * `SWAP_BANK = 0`: Bank 1 mapped at `0x08000000`, Bank 2 at `0x08100000`.
  * `nSWBOOT0 = 1`, `nBOOT0 = 1`: Boot selection follows the physical `BOOT0` pin rather than software `nBOOT0` (used on Day 03 for ST's ROM bootloader).
  * `OTP[0] = 0xffffffff`: Factory-blank, untouched.
* **Why `NSSR = 0x00000088` on the second write:**
  * **Bit 3 (`0x08`, `PROGERR`):** Triggered on `dst[0]` because STM32U585 128-bit ECC ties a hidden syndrome to each quad-word — you cannot re-program an already-written quad-word without erasing its entire 8 KB page first.
  * **Bit 7 (`0x80`, `PGSERR`):** Triggered as `dst[1..3]` continued issuing writes after the aborted quad-word sequence.

---

## Design Notes: Power-Loss Safety & Key Placement

* **Two-Page Ping-Pong Journal (Bank 2 Pages 126 & 127):** Updating a small config record in-place requires erasing an entire 8 KB page, leaving a power-loss window where data is completely wiped. To survive arbitrary power cuts, alternate writes between Page 126 (`0x081FC000`) and Page 127 (`0x081FE000`) using a 16-byte-aligned record (`magic`, monotonic `seq_num`, `payload`, `crc32`): write `seq_num + 1` to the inactive page *before* erasing the old one, and select the highest valid `seq_num` at boot.
* **MPU Coexistence:** With Day 01's PMSAv8 MPU active (`PRIVDEFENA = 1`), SRAM remains `XN = 1` while privileged flash reads (`0x081FE000`) and `FLASH` register writes (`0x40022000`) continue operating normally.

---

## References
* STMicroelectronics **RM0456** — *STM32U5 Series Arm-based 32-bit MCUs Reference Manual* (Embedded Flash Memory, Option Bytes, OTP)
* STMicroelectronics **AN5156** — *Introduction to Security for STM32 MCUs* (Lifecycle & OTP)
* *Flash Memory Guide* — mbedded.ninja
