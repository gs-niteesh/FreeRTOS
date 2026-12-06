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

    /* Page aligned in preparation for the Sv39 mappings (step 3/4). */
    .privileged_functions ALIGN( 4K ) :
    {
        __privileged_functions_start__ = .;
        *(privileged_functions)
        . = ALIGN( 4K );
        __privileged_functions_end__ = .;
    } > ram

    .freertos_system_calls :
    {
        __syscalls_flash_start__ = .;
        *(freertos_system_calls)
        . = ALIGN( 4K );
        __syscalls_flash_end__ = .;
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

    .privileged_data ALIGN( 4K ) :
    {
        __privileged_data_start__ = .;
        *(privileged_data)
        . = ALIGN( 4K );
        __privileged_data_end__ = .;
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
