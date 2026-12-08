/* QEMU virt memory map.  Assembly safe. */

#ifndef PLATFORM_H
#define PLATFORM_H

#define CLINT_BASE          0x02000000
#define MTIMECMP_BASE       0x02004000
#define MTIME_ADDR          0x0200BFF8
#define MTIME_FREQ_HZ       10000000    /* QEMU virt timebase-frequency. */

#define NS16550_BASE        0x10000000

#define PRIM_HART           0

#endif /* PLATFORM_H */
