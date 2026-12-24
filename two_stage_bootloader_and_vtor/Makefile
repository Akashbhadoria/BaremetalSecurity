CFLAGS = -W -Wall -Wextra -Werror -Wundef -Wshadow -Wdouble-promotion \
         -Wformat-truncation -fno-common -Wconversion -g3 -Os \
         -ffunction-sections -fdata-sections -I. \
         -mcpu=cortex-m33 -mthumb -mfloat-abi=hard -mfpu=fpv5-sp-d16

LDFLAGS = -nostartfiles -nostdlib --specs=nano.specs -lc -lgcc -Wl,--gc-sections

.PHONY: all clean

all: boot.bin app.bin

boot.elf: boot.c common.h boot.ld
	arm-none-eabi-gcc boot.c $(CFLAGS) -Tboot.ld $(LDFLAGS) -Wl,-Map=boot.map -o $@

app.elf: app.c common.h app.ld
	arm-none-eabi-gcc app.c $(CFLAGS) -Tapp.ld $(LDFLAGS) -Wl,-Map=app.map -o $@

%.bin: %.elf
	arm-none-eabi-objcopy -O binary $< $@

clean:
	rm -f *.elf *.bin *.map
