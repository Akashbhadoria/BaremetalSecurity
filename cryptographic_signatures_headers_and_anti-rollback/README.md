# Day 5: Signed Boot and Anti-Rollback (STM32U585, Arduino UNO Q)

BOOT verifies the APP image (SHA-256, Ed25519 signature, security counter) before jumping to it.

## Flash layout (Bank 1; Bank 2 untouched)

| Region       | Address      | Size   |
|--------------|--------------|--------|
| BOOT         | `0x08000000` | 32 KB  |
| Image header | `0x08008000` | 1 KB   |
| APP payload  | `0x08008400` | 479 KB |
| NV counter   | `0x080F8000` | 8 KB   |

The 1 KB header keeps the APP vector table aligned for VTOR.

## Image header

| Offset | Field              | Size |
|--------|--------------------|------|
| 0x00   | magic `0x96F3B83D` | 4    |
| 0x04   | hdr_size `0x400`   | 4    |
| 0x08   | img_size           | 4    |
| 0x0C   | security_counter   | 4    |
| 0x10   | sha256             | 32   |
| 0x30   | sig (Ed25519)      | 64   |

- `sha256 = SHA-256(header[0..15] || payload)`
- `sig = Ed25519(header[0..15] || sha256)`

## Verification order

1. Magic and header size
2. Image size bounds
3. SHA-256
4. Ed25519 signature
5. Anti-rollback (`security_counter >= min_counter`; erased counter = 0)
6. APP vector table (SP and reset PC)

Any failure drops into UART recovery.

## Files

| File | Purpose |
|------|---------|
| `boot.c` | Bootloader with image verification |
| `app.c`, `common.h`, `boot.ld` | Unchanged from Day 4 |
| `app.ld` | APP linked at `0x08008400` |
| `image_hdr.h` | Header definition |
| `sha256.h` | Header-only SHA-256 |
| `pack_image.py` | Key generation and image signing |
| `Makefile` | Fetches Monocypher 4.0.2, builds and signs |

## Build (Arch Linux)

```sh
sudo pacman -S --needed arm-none-eabi-gcc arm-none-eabi-binutils \
    arm-none-eabi-newlib arm-none-eabi-gdb make curl python android-tools
python -m venv .venv && source .venv/bin/activate
pip install cryptography
make clean && make SEC_CNT=1
make tamper nv2.bin
```

`key.pem` is generated on the first build. **Never commit it.** `pubkey.h` is generated from it and compiled into BOOT, so a new key means reflashing BOOT.

## Flash

```sh
adb push app_signed.bin app_tampered.bin nv2.bin /home/arduino/
adb forward tcp:3333 tcp:3333
adb shell arduino-debug
```

In `arm-none-eabi-gdb boot.elf`:

```
target remote :3333
monitor reset halt
load
monitor flash write_image erase /home/arduino/app_signed.bin 0x08008000 bin
monitor reset run
```

## UART console (on the board)

```sh
sudo systemctl stop arduino-router
stty -F /dev/ttyHS1 115200 raw -echo -crtscts -hupcl && cat /dev/ttyHS1
```

## Tests

| Test | How | Expected | Status |
|------|-----|----------|--------|
| Good image | Flash `app_signed.bin` | `Image OK` | Passed |
| Tampered payload | Flash `app_tampered.bin` | `SHA-256 mismatch` | Passed |
| Bad signature | Flip a byte at offset `0x30`, flash | `bad Ed25519 signature` | Not run |
| Rollback | Write `nv2.bin` to `0x080F8000` | `rollback 1 < min 2` | Not run |

Reset the counter after the rollback test:

```
monitor reset halt
monitor flash erase_address 0x080F8000 0x2000
monitor reset run
```

## Verified output

```
[BOOT] day05-v1 clk=160000000 VTOR=0x08000000 shared=0x20000000
[BOOT] Image OK (sec_cnt=1, size=3052)
[BOOT] Jumping -> VTOR=0x08008400 SP=0x20030000 PC=0x08008b11
[APP] day04-v1 running! clk=160000000 VTOR=0x08008400 shared=0x20000000
```

The APP banner still reads `day04-v1` because `app.c` is unchanged.

## Limitations

- BOOT reads the NV counter but never advances it.
- The counter page and BOOT are not write protected, so the APP could erase them.
- Production use needs a protected counter and WRP/HDP on BOOT. Option bytes were not modified here.
