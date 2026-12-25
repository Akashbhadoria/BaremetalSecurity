ARCH = -mcpu=cortex-m33 -mthumb -mfloat-abi=soft

CFLAGS = -W -Wall -Wextra -Werror -Wundef -Wshadow -Wdouble-promotion \
         -Wformat-truncation -fno-common -Wconversion -g3 -Os \
         -ffunction-sections -fdata-sections -I. $(ARCH)

# Third-party code: same ABI, without our strict warning set
MONO_CFLAGS = -std=c99 -g3 -Os -ffunction-sections -fdata-sections -I. $(ARCH)

LDFLAGS = -nostartfiles -nostdlib --specs=nano.specs -lc -lgcc -Wl,--gc-sections

MONO_URL = https://raw.githubusercontent.com/LoupVaillant/Monocypher/4.0.2/src
MONO_SRC = monocypher.c monocypher.h monocypher-ed25519.c monocypher-ed25519.h
MONO_OBJ = monocypher.o monocypher-ed25519.o
SEC_CNT ?= 1

.PHONY: all clean tamper

all: boot.bin app_signed.bin

monocypher.c monocypher.h:
	curl -fsSL -o $@ $(MONO_URL)/$@

monocypher-ed25519.c monocypher-ed25519.h:
	curl -fsSL -o $@ $(MONO_URL)/optional/$@

$(MONO_OBJ): %.o: %.c $(MONO_SRC)
	arm-none-eabi-gcc -c $< $(MONO_CFLAGS) -o $@

key.pem:
	python3 pack_image.py keygen

pubkey.h: key.pem
	python3 pack_image.py pubkey

boot.elf: boot.c common.h image_hdr.h sha256.h pubkey.h boot.ld $(MONO_OBJ)
	arm-none-eabi-gcc boot.c $(MONO_OBJ) $(CFLAGS) -Tboot.ld $(LDFLAGS) -Wl,-Map=boot.map -o $@

app.elf: app.c common.h app.ld
	arm-none-eabi-gcc app.c $(CFLAGS) -Tapp.ld $(LDFLAGS) -Wl,-Map=app.map -o $@

%.bin: %.elf
	arm-none-eabi-objcopy -O binary $< $@

app_signed.bin: app.bin key.pem pack_image.py FORCE
	python3 pack_image.py pack app.bin $@ $(SEC_CNT)

FORCE:

# Flip one bit at file offset 0x410 (inside the payload)
tamper: app_signed.bin
	python3 -c "d=bytearray(open('app_signed.bin','rb').read()); d[0x410]^=1; open('app_tampered.bin','wb').write(d)"

# 16-byte (one quad-word) NV counter = 2, for the rollback test
nv2.bin:
	python3 -c "open('nv2.bin','wb').write(b'\x02\x00\x00\x00'+b'\xff'*12)"

clean:
	rm -f *.elf *.bin *.map *.o
