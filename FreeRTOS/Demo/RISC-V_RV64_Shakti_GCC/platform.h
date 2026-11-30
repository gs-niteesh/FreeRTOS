/*
platform.h - header file for SoS C class SoC on artix7_100t

* Name of Author  : Sathya Narayanan N
* Email ID        : sathya281@gmail.com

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
*/
/*********c-rv64imacfdsu-100t*********
 SPI   * 2
 GPIO  * 0
 UART  * 1
 I2C   * 1
 PLIC  * 1
 CLINT * 1
 AES   * 1
 SHA   * 1

 DDR   : 256MB
 Boot
************************************/

#ifndef PLATFORM_H
#define PLATFORM_H

/*
 *@brief RISCV - C CLASS SOC Memory mapping
 */

#define RISCV_PLIC 1

/*! Core Local Interruptor CLINT */
#define CLINT_BASE 0x02000000
#define MSIP0      0x02000000
#define MSIP1      0x02000004
#define MTIMECMP   0x02004000
#define MTIME      0x0200BFF8
#define CLINT_DIVISOR   256

#define CLOCK_FREQUENCY 40000000

/*!Debugger Offset */
#define DBG_MEM_START 0x00000010

/*!Tightly Coupled Memory(TCM) Offset. Size 256mB */
// #define TCM_MEM_START 0x80000000 /*! DDR3 Memory Start address */
// #define TCM_MEM_SIZE 0x40000000 /*! DDR3 Memory Size */

/*!Percentage of Free Memory to be used as stack (0-100). The remaining space will be used by heap */
#define STACK_PERCENTAGE 50 /*! DDR3 Memory Size */

/*!Percentage of Free Memory to be used as stack (0-100). The remaining space will be used by heap */
#define HEAP_PERCENTAGE 50 /*! DDR3 Memory Size */


/*!Serial Peripheral Interface Offsets */
#define SSPI0_START 0x00020000 /* Serial Peripheral Interface 0 */
#define SSPI1_START 0x00020100 /* Serial Peripheral Interface 1 */

/* Struct to access SSPI registers as 32 bit registers */
#define SSPI0_BASE_ADDRESS  0x00020000 /*! Standard Serial Peripheral Interface 0 Base address*/
//#define SSPI0_BASE_ADDRESS  0x00020100 /*! Standard Serial Peripheral Interface 0 Base address*/
#define SSPI_CLOCK_FREQUENCY 1000000 /*! Standard Serial Peripheral Interface Clock Frequency */
#define SSPI_BASE_OFFSET 0X100
#define SSPI_MAX_COUNT  2 /*! Number of Standard SSPI used in the SOC */


/*!Universal Synchronous Receiver Transmitter Interface Offsets */
#define UART0_START 0x00011300 /*! UART 0 */
#define UART_OFFSET 0x100
#define MAX_UART_COUNT 1

/*! Inter Integrated Circuit (I2C) Interface */
#define I2C0_BASE 0x00040000 /*! I2C Start Address */
#define I2C_OFFSET 0x1400
#define MAX_I2C_COUNT 1

/*  AES    */
#define AES_BASE 0x00061400 /*! AES Start Address */
#define AES_OFFSET 0x1400
#define MAX_AES_COUNT 1

/*  SHA   */
#define SHA_BASE 0x00061200 /*! SHA Start Address */
#define SHA_OFFSET 0x1200
#define MAX_SHA_COUNT 1


/*! TESLA owner table. Base and size are fixed in RTL (OT_SIZE `define), not programmable.
 *  Keep in sync with link.ld. */
#define TESLA_OT_BASE       0x8FF00000UL
#define TESLA_OT_SIZE       0x00100000UL
#define TESLA_OT_PPN_BASE   0x80000UL  /*! base_ppn hardcoded in fa_dtlb.bsv */

/*! Physical pages handed out to enclaves by the SM */
#define TESLA_POOL_BASE     0x88000000UL
#define TESLA_POOL_SIZE     0x07F00000UL  /*! up to TESLA_OT_BASE */

/*! Programmable Logic Interrupt Interface */
#define PLIC_BASE_ADDRESS 0x0C000000 /*! PLIC Interface Start */
#define PLIC_INTERRUPT_1   1	/* UART0   */
#define PLIC_INTERRUPT_2   2	/*RESERVED    */
#define PLIC_INTERRUPT_3   3	/* RESERVED    */
#define PLIC_INTERRUPT_4   4	/* SPI0    */
#define PLIC_INTERRUPT_5   5	/* SPI1    */
#define PLIC_INTERRUPT_6   6	/* SHA_OUT  */
#define PLIC_INTERRUPT_7   7	/* SHA_IN  */
#define PLIC_INTERRUPT_8   8	/* AES_OUT  */
#define PLIC_INTERRUPT_9   9	/* AES_IN  */
#define PLIC_INTERRUPT_10  10	/* I2C0   */
#define PLIC_MAX_INTERRUPT_SRC 11    




#endif
