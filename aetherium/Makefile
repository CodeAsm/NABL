# This Makefile compiles the kernel for the Aetherium Hypervisor.

# Toolchain
CC = clang
LD = ld.lld
OBJCOPY = llvm-objcopy

# Paths
BUILD_DIR = ../build
KERNEL_SRC = main.c
LINKER_SCRIPT = linker.ld

# Source and object files
SRCS = $(KERNEL_SRC) $(shell find include -type f -name '*.c') $(shell find drivers -type f -name '*.c')
SRCS += $(shell find monitor -type f -name '*.c')
OBJS = $(patsubst %.c,$(BUILD_DIR)/%.o,$(SRCS))

# Output files
KERNEL_ELF = $(BUILD_DIR)/aetherium.elf
KERNEL_BIN = $(BUILD_DIR)/aetherium.bin
CONFIG_FILE = $(BUILD_DIR)/config.cfg
EXTRA_CFLAGS ?=

AETHERIUM_VERSION ?= 0.0000.$(shell git describe --tags --always --dirty 2>/dev/null || echo 0.1)
# Compiler flags
BASE_CFLAGS = -target x86_64-elf \
		 -g -O0 \
         -ffreestanding \
         -fno-stack-protector \
         -fno-stack-check \
         -mno-red-zone \
		 -Wall -Wextra \
		 -I. \
		 -I./include \
		 -I./include/helper \
		 -I./drivers
CFLAGS ?=
override CFLAGS += $(BASE_CFLAGS) $(EXTRA_CFLAGS) -DAETHERIUM_VERSION=\"$(AETHERIUM_VERSION)\"

# Linker flags
LDFLAGS = -T $(LINKER_SCRIPT)

.PHONY: all clean

all: $(KERNEL_BIN) $(CONFIG_FILE)

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL_ELF): $(OBJS) $(LINKER_SCRIPT)
	$(LD) $(LDFLAGS) $(OBJS) -o $(KERNEL_ELF)

$(KERNEL_BIN): $(KERNEL_ELF)
	$(OBJCOPY) -O binary $(KERNEL_ELF) $(KERNEL_BIN)

$(CONFIG_FILE): config.cfg
	@mkdir -p $(BUILD_DIR)
	cp config.cfg $(CONFIG_FILE)

clean:
	rm -f $(KERNEL_OBJ) $(KERNEL_ELF) $(KERNEL_BIN)
