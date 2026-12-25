# Day 5 — Signed Boot and Anti-Rollback (STM32U585)

Two-stage boot on the **STM32U585** (Cortex-M33) with a 1 KB signed image header (`struct img_hdr`), SHA-256 payload integrity check, **Ed25519** signature verification via Monocypher 4.0.2, and a non-volatile monotonic security counter check before jumping to `APP`[cite: 1, 2, 3, 4, 5, 9].

## Flash & SRAM Layout

Bank 2 (`0x08100000`) is left untouched[cite: 6].

| Region | Address Range | Notes | Source |
| :--- | :--- | :--- | :--- |
| `BOOT` | `0x08000000`–`0x08007FFF` (32 KB) | `boot.elf` / `boot.bin`[cite: 1, 6, 9] |
| `APP` Header | `0x08008000`–`0x080083FF` (1 KB) | `struct img_hdr` (`IMG_HDR_SIZE = 0x400`)[cite: 2, 4] |
| `APP` Payload | `0x08008400`–`0x0807FFFF` | `app.elf` / `app.bin`, `VTOR = 0x08008400`[cite: 2, 3, 4, 9] |
| `NV_COUNTER_ADDR` | `0x080F8000` | Bank 1 page 124; erased `0xFFFFFFFF` reads as `0`[cite: 3, 4] |
| `.shared` Mailbox | `0x20000000` (16 B) | `s_boot_magic` (`RECOVERY_MAGIC = 0xB00710AD`)[cite: 1, 2, 6] |
| Main SRAM | `0x20000010`–`0x2002FFFF` | `_estack = 0x20030000` (`LENGTH = 0x2FFF0`)[cite: 1, 2] |

## Header & Signing Format

`image_hdr.h` defines a 112-byte packed `struct img_hdr` placed at the start of the `0x400`-byte header region[cite: 4]:

- `magic` (`0x96F3B83D`), `hdr_size` (`0x400`), `img_size`, `security_counter` — 16-byte prefix (`IMG_PREFIX_LEN`)[cite: 4, 5]
- `sha256[32]` — `SHA-256(header[0..15] || payload)`[cite: 3, 4, 5]
- `sig[64]` — `Ed25519(header[0..15] || sha256)` verified with `ed25519_pubkey` from `pubkey.h`[cite: 3, 4, 5]

`pack_image.py` checks that the `APP` reset vector falls in `[0x08008400, 0x08008400 + len(payload))` before signing[cite: 5].

## Boot Verification Flow (`boot.c`)

1. Initialize platform, stack limit (`MSPLIM`), and SRAM `XN` MPU; check `s_boot_magic` or wait 2 s for `'R'` to enter `recovery_mode()`[cite: 3, 6].
2. Validate `img_hdr` magic, `hdr_size`, and `img_size` (`8 .. APP_END - APP_PAYLOAD`)[cite: 3, 4, 6].
3. Recompute SHA-256 over the 16-byte prefix and payload, then compare against `hdr->sha256`[cite: 3, 4].
4. Verify `hdr->sig` with `crypto_ed25519_check()` over `prefix || digest`[cite: 3, 4].
5. Compare `hdr->security_counter` against `read_min_counter()` at `NV_COUNTER_ADDR`[cite: 3, 4].
6. Validate the payload vector table (`SP`, Thumb `PC`), run `deinit_before_jump()`, and jump via `arch_jump(APP_PAYLOAD, app_sp, app_pc)`[cite: 3, 4].

## Project Files

- `boot.ld` / `app.ld` — Linker scripts (`APP` at `0x08008400`, shared mailbox at `0x20000000`)[cite: 1, 2]
- `common.h` — STM32U585 register definitions, UART/LED helpers, MPU/clock setup[cite: 6]
- `image_hdr.h` — Header layout, addresses, and `_Static_assert` checks[cite: 4]
- `sha256.h` — Header-only SHA-256 implementation[cite: 8]
- `boot.c` — Bootloader, verification, teardown, jump, and recovery console[cite: 3]
- `app.c` — Application with SysTick LED blink, `'!'` recovery reset, and `'f'` SRAM `XN` fault test[cite: 7]
- `pack_image.py` — Host CLI for `keygen`, `pubkey` (`pubkey.h`), and `pack` (requires `cryptography`)[cite: 5]
- `Makefile` — Fetches Monocypher 4.0.2 sources and builds `boot.bin` and `app_signed.bin`[cite: 9]

## Build & Test Commands

```bash
make                # fetches Monocypher 4.0.2, generates key.pem/pubkey.h, builds boot.bin & app_signed.bin
SEC_CNT=2 make      # pack with security_counter = 2
make tamper         # produces app_tampered.bin (1-bit flip at offset 0x410)
make nv2.bin        # 16-byte quad-word counter image (= 2) for rollback tests
make clean          # removes *.elf, *.bin, *.map, *.o
```[cite: 5, 9]

Recovery console commands over UART: `H` (help), `V` (version), `F` (flash/counter info), `M` (dump `0x081FE000`), `X` (reset), `Q` (boot app)[cite: 3, 6].

## Notes

- `Makefile` sets `ARCH = -mcpu=cortex-m33 -mthumb -mfloat-abi=soft`, whereas `app.c` uses `platform_init()` from `common.h` (verify ABI consistency with your toolchain/debug setup)[cite: 6, 7, 9].
- `key.pem` is created with mode `0600`; keep private keys out of version control[cite: 5].
