/* QEMU virt: RAM starts at 0x80000000 (default 128 MiB). */
OUTPUT_ARCH( "riscv" )
ENTRY( _start )

MEMORY
{
    ram (rwx) : ORIGIN = 0x80000000, LENGTH = 128M
}

/*
 * The RISC-V_SV39 port maps the kernel from these page-aligned ranges:
 *   __kernel_text_start__   .. __kernel_text_end__     R-X
 *   __kernel_rodata_start__ .. __kernel_rodata_end__   R--
 *   __kernel_data_start__   .. __kernel_data_end__     RW-
 */
SECTIONS
{
    .text :
    {
        __kernel_text_start__ = .;
        KEEP( *(.text.init) )
        *(.text .text.*)
    } > ram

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
        __kernel_text_end__ = .;
    } > ram

    .rodata :
    {
        __kernel_rodata_start__ = .;
        *(.rodata .rodata.*)
        *(.srodata .srodata.*)
        . = ALIGN( 4K );
        __kernel_rodata_end__ = .;
    } > ram

    .data :
    {
        __kernel_data_start__ = .;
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
        . = ALIGN( 4K );
        __kernel_data_end__ = .;
    } > ram

    _end = .;
}
