ENTRY(_reset)

MEMORY {
  flash(rx)   : ORIGIN = 0x08008000, LENGTH = 480k
  shared(rw)  : ORIGIN = 0x20000000, LENGTH = 16
  sram(rwx)   : ORIGIN = 0x20000010, LENGTH = 0x2FFF0
}

_estack = ORIGIN(sram) + LENGTH(sram);

SECTIONS {
  .vectors : {
    KEEP(*(.vectors))
  } > flash

  .text : {
    *(.text*)
    *(.rodata*)
    . = ALIGN(4);
  } > flash

  .shared (NOLOAD) : {
    . = ALIGN(4);
    _sshared = .;
    KEEP(*(.shared*))
    . = ALIGN(4);
    _eshared = .;
  } > shared

  .data : {
    . = ALIGN(4);
    _sdata = .;
    *(.data*)
    . = ALIGN(4);
    _edata = .;
  } > sram AT > flash
  _sidata = LOADADDR(.data);

  .bss : {
    . = ALIGN(4);
    _sbss = .;
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
  } > sram
}
