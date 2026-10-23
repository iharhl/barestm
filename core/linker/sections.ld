/* The Cortex-M loads the stack pointer from vector-table entry 0.
   Starts at the end of RAM. */
_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    /* Interrupt vector table. */
    .isr_vector :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))
        . = ALIGN(4);
    } > FLASH

    ASSERT(ADDR(.isr_vector) == ORIGIN(FLASH),
           "image vector table must start at FLASH origin")

    /* Code and read-only data. LMA == VMA: execute in place from flash. */
    .text :
    {
        . = ALIGN(4);
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    /* Initialised data. VMA in RAM, LMA in flash. */
    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    /* Flash address where the initialized data image is stored. */
    _sidata = LOADADDR(.data);

    /* Zero-initialized data. */
    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    /* Un-initialized data. */
    .noinit (NOLOAD) :
    {
        . = ALIGN(4);
        _snoinit = .;
        *(.noinit*)
        . = ALIGN(4);
        _enoinit = .;
    } > RAM

    /* Heap region for malloc. Unused when the allocator isn't linked. */
    .heap (NOLOAD) :
    {
        . = ALIGN(4);
        _sheap = .;
    } > RAM

    /* Bytes below _estack reserved for MSP. Passed as --defsym=_stack_margin
       (STACK_MARGIN). The malloc heap is [_sheap, _eheap). */
    _eheap = _estack - _stack_margin;
    ASSERT(_sheap <= _eheap,
           "static RAM leaves no room for the handler stack")

    /* Remove metadata that isn't needed on the target. */
    /DISCARD/ :
    {
        *(.comment)
        *(.ARM.attributes)
        *(.note.*)
    }
}
