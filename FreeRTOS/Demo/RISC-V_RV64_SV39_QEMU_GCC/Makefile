# FreeRTOS RISC-V_SV39 port demo for QEMU virt (RV64).
#
#   make            build build/RTOSDemo.axf
#   make run        run in QEMU (Ctrl-A X to quit)
#   make debug      run in QEMU halted, waiting for GDB on :1234
#
# Toolchain prefix can be overridden, e.g.: make CROSS=riscv-none-elf-

CROSS ?= riscv64-unknown-elf-
CC      = $(CROSS)gcc
QEMU   ?= qemu-system-riscv64

BUILD_DIR       = build
RTOS_SOURCE_DIR = $(abspath ../../Source)
PORT_DIR        = $(RTOS_SOURCE_DIR)/portable/GCC/RISC-V_SV39

ARCHFLAGS = -march=rv64gc -mabi=lp64d -mcmodel=medany

CPPFLAGS = \
	-I . \
	-I $(RTOS_SOURCE_DIR)/include \
	-I $(PORT_DIR)

CFLAGS = $(ARCHFLAGS) -Wall -Wextra -Wno-unused-parameter \
	-ffreestanding -fno-builtin \
	-ffunction-sections -fdata-sections -g

ifdef TEST
    CFLAGS += -DmainTEST=$(TEST)
endif

ifeq ($(DEBUG), 1)
    CFLAGS += -Og -ggdb3
else
    CFLAGS += -O2
endif

LDFLAGS = $(ARCHFLAGS) -nostartfiles -nostdlib -Tlinker.lds \
	-Xlinker --gc-sections -Xlinker -Map=$(BUILD_DIR)/RTOSDemo.map

SRCS = main.c main_blinky.c console.c libc_min.c \
	$(RTOS_SOURCE_DIR)/event_groups.c \
	$(RTOS_SOURCE_DIR)/list.c \
	$(RTOS_SOURCE_DIR)/queue.c \
	$(RTOS_SOURCE_DIR)/stream_buffer.c \
	$(RTOS_SOURCE_DIR)/tasks.c \
	$(RTOS_SOURCE_DIR)/timers.c \
	$(RTOS_SOURCE_DIR)/portable/MemMang/heap_4.c \
	$(RTOS_SOURCE_DIR)/portable/Common/mpu_wrappers_v2.c \
	$(PORT_DIR)/port.c \
	$(PORT_DIR)/portMMU.c \
	$(PORT_DIR)/mpu_wrappers_v2_asm.c

ASMS = start.S \
	$(PORT_DIR)/portASM.S \
	$(PORT_DIR)/portMShim.S

OBJS = $(SRCS:%.c=$(BUILD_DIR)/%.o) $(ASMS:%.S=$(BUILD_DIR)/%.o)
DEPS = $(OBJS:%.o=%.d)

QEMU_FLAGS = -machine virt -smp 1 -m 128M -bios none -nographic \
	-kernel $(BUILD_DIR)/RTOSDemo.axf

$(BUILD_DIR)/RTOSDemo.axf: $(OBJS) linker.lds Makefile
	$(CC) $(LDFLAGS) $(OBJS) -lgcc -o $@

$(BUILD_DIR)/%.o: %.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/%.o: %.S Makefile
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

# v2 wrappers cast small int32 handle indices to/from 64-bit pointers.
$(BUILD_DIR)/$(RTOS_SOURCE_DIR)/portable/Common/mpu_wrappers_v2.o: CFLAGS += -Wno-int-to-pointer-cast -Wno-pointer-to-int-cast

run: $(BUILD_DIR)/RTOSDemo.axf
	$(QEMU) $(QEMU_FLAGS)

debug: $(BUILD_DIR)/RTOSDemo.axf
	$(QEMU) $(QEMU_FLAGS) -s -S

clean:
	rm -rf $(BUILD_DIR)

.PHONY: run debug clean

-include $(DEPS)
