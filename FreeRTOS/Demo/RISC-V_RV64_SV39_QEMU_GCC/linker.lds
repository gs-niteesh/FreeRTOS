/* QEMU virt: RAM starts at 0x80000000 (default 128 MiB). */
OUTPUT_ARCH( "riscv" )
ENTRY( _start )

MEMORY
{
    ram (rwx) : ORIGIN = 0x80000000, LENGTH = 128M
}

/*
 * The RISC-V_SV39 port maps these page-aligned ranges:
 *   __kernel_text_*   kernel only, R-X  (boot code, shim, privileged_functions)
 *   __user_text_*     R-X; also U-mode executable in unprivileged task roots
 *   __rodata_*        R--; also U-mode readable in unprivileged task roots
 *   __kernel_data_*   kernel only, RW-  (all data; unprivileged tasks only get
 *                     their stack and their regions)
 */
SECTIONS
{
    .text :
    {
        __kernel_text_start__ = .;
        KEEP( *(.text.init) )
        __privileged_functions_start__ = .;
        *(privileged_functions)
        . = ALIGN( 4K );
        __privileged_functions_end__ = .;
        __kernel_text_end__ = .;
    } > ram

    .user_text :
    {
        __user_text_start__ = .;
        *(.text .text.*)
        __syscalls_flash_start__ = .;
        *(freertos_system_calls)
        __syscalls_flash_end__ = .;
        . = ALIGN( 4K );
        __user_text_end__ = .;
    } > ram

    .rodata :
    {
        __rodata_start__ = .;
        *(.rodata .rodata.*)
        *(.srodata .srodata.*)
        . = ALIGN( 4K );
        __rodata_end__ = .;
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
