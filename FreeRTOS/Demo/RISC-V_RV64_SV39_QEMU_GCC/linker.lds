/* QEMU virt: RAM starts at 0x80000000 (default 128 MiB). */
OUTPUT_ARCH( "riscv" )
ENTRY( _start )

MEMORY
{
    ram (rwx) : ORIGIN = 0x80000000, LENGTH = 128M
}

SECTIONS
{
    .text :
    {
        KEEP( *(.text.init) )
        *(.text .text.*)
    } > ram

    .rodata :
    {
        . = ALIGN( 8 );
        *(.rodata .rodata.*)
        *(.srodata .srodata.*)
    } > ram

    .data :
    {
        . = ALIGN( 8 );
        *(.data .data.*)
        __global_pointer$ = . + 0x800;
        *(.sdata .sdata.*)
    } > ram

    .bss (NOLOAD) :
    {
        . = ALIGN( 8 );
        __bss_start = .;
        *(.sbss .sbss.*)
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN( 8 );
        __bss_end = .;
    } > ram

    /* main() stack; the ISR stack is configISR_STACK_SIZE_WORDS. */
    .stack (NOLOAD) :
    {
        . = ALIGN( 16 );
        . += 16K;
        __stack_top = .;
    } > ram

    _end = .;
}
