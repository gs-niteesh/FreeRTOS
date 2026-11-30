
/***************************************************************************
 * Project           		:  shakti devt board
 * Name of the file	     	:  link.ld
 * Brief Description of file    :  linker file
 * Name of Author    	        :  Sathya Narayanan N & Abhinav ramnath
 * Email ID                     :  sathya281@gmail.com

 Copyright (C) 2020  IIT Madras. All rights reserved.

 This program is free software: you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation, either version 3 of the License, or
 (at your option) any later version.

 This program is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with this program.  If not, see <https://www.gnu.org/licenses/>.

 ***************************************************************************/
OUTPUT_ARCH( "riscv" )
ENTRY(_start)
SECTIONS
{
  . = 0x80000000;
    . = ALIGN(4);
  .text.init : { *(.text.init) }
    . = ALIGN(4);
  .text : { *(.text .text.*) }
    . = ALIGN(4);
  .rodata : {
       __rodata_start = .;
       *(.rodata)
       *(.rodata.*)
       *(.gnu.linkonce.r.*)
       __rodata_end = .;
 }
  .sdata : {
    . = ALIGN(4);
    __global_pointer$ = . + 0x800;
    *(.srodata.cst16) *(.srodata.cst8) *(.srodata.cst4) *(.srodata.cst2) *(.srodata*)
    *(.sdata .sdata.* .gnu.linkonce.s.*)
  }
  .data : {
    . = ALIGN(4);
    __data_start = .;
    *(.data)
    *(.data.*)
    *(.gnu.linkonce.d.*)
    __data_end = .;
 }
 /*
  * FreeRTOS requires a separate stack for ISR in RISC-V
  *
  */
  .bss : {
       . = ALIGN(4);
       __bss_start = .;
       *(.bss)
       *(.bss.*)
		   *(.sbss*)
       *(.gnu.linkonce.b.*)
       *(COMMON)
       . = ALIGN(4);
       __bss_end = .;

   /*
    * FreeRTOS requires a separate stack for ISR in RISC-V.
    * This is only required if configISR_STACK_SIZE_WORDS is not defined.
    * . = ALIGN(16);
    * __freertos_irq_stack_bottom = .;
    * . += IRQ_STACK_SIZE
    * __freertos_irq_stack_top = .;
    */
    }
  .tdata :
  {
    _tls_data = .;
    *(.tdata.begin)
    *(.tdata)
    *(.tdata.end)
    _tls_end = .;
  }
  .tbss :
  {
    *(.tbss)
    *(.tbss.end)
  }
  . = ALIGN(4);
  _end = .;
  . = 0x80000000 + 0x8000000 - 0x400;
  _free_space = . - _end;
  _STACK_SIZE = (_free_space * 50) / 100 ;
  _HEAP_SIZE = _free_space - _STACK_SIZE;
    .stack : {
       _stack_end = .;
       __stack_pointer$ = .;
       _stack = . - _STACK_SIZE;
    }
   . = _stack;
   .heap : {
       _heap = . - _HEAP_SIZE;
       _heap_end = .;
    }

  /* TESLA: keep in sync with TESLA_* in platform.h. The OT location is fixed in RTL. */
  __tesla_pool_start = 0x88000000;
  __tesla_pool_end   = 0x8FF00000;
  __tesla_ot_start   = 0x8FF00000;
  __tesla_ot_end     = 0x8FF00000 + 0x100000;
  ASSERT(_stack_end <= __tesla_pool_start, "firmware stack/heap overlaps TESLA enclave pool")
}

