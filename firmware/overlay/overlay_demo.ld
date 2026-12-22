/* overlay_demo.ld -- link the demo overlay at the free window base. */
ENTRY(overlay_demo)
SECTIONS
{
    /* AP30 links it at 0x03088000 (--defsym OVERLAY_BASE, see the Makefile). */
    . = DEFINED(OVERLAY_BASE) ? OVERLAY_BASE : 0x0304AE64;
    .text : { *(.text*) *(.rodata*) }
    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.attributes*) *(.comment) *(.note*) }
}
