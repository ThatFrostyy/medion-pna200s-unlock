SECTIONS{ . = 0x11000; .text : { *(.text.start) *(.text*) *(.rodata*) *(.data*) *(.bss*) *(COMMON) . = ALIGN(4); *(.imp) } /DISCARD/ : { *(.ARM*) *(.comment) *(.note*) } }
