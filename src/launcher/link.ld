SECTIONS{ . = 0x11000; .text : { *(.text.start) *(.text*) *(.rodata*) . = ALIGN(4); *(.imp) } /DISCARD/ : { *(.ARM*) *(.comment) *(.note*) } }
