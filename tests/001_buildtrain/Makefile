# Test 001: Build Train Test
# This Makefile compiles the kernel for test 001

# Toolchain
CC = clang
LD = ld.lld
OBJCOPY = llvm-objcopy

# Paths
BUILD_DIR = ../../build
KERNEL_SRC = kernel.c
LINKER_SCRIPT = linker.ld

# Output files
KERNEL_OBJ = $(BUILD_DIR)/kernel-001.o
KERNEL_ELF = $(BUILD_DIR)/kernel-001.elf
KERNEL_BIN = $(BUILD_DIR)/kernel-001.bin
CONFIG_FILE = $(BUILD_DIR)/config.cfg

# Compiler flags
CFLAGS = -target x86_64-elf \
         -ffreestanding \
         -fno-stack-protector \
         -fno-stack-check \
         -mno-red-zone \
         -Wall -Wextra

# Linker flags
LDFLAGS = -T $(LINKER_SCRIPT)

.PHONY: all clean

all: $(KERNEL_BIN) $(CONFIG_FILE)

$(KERNEL_OBJ): $(KERNEL_SRC)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $(KERNEL_SRC) -o $(KERNEL_OBJ)

$(KERNEL_ELF): $(KERNEL_OBJ) $(LINKER_SCRIPT)
	$(LD) $(LDFLAGS) $(KERNEL_OBJ) -o $(KERNEL_ELF)

$(KERNEL_BIN): $(KERNEL_ELF)
	$(OBJCOPY) -O binary $(KERNEL_ELF) $(KERNEL_BIN)

$(CONFIG_FILE): ../../config.cfg
	@mkdir -p $(BUILD_DIR)
	cp ../../config.cfg $(CONFIG_FILE)

clean:
	rm -f $(KERNEL_OBJ) $(KERNEL_ELF) $(KERNEL_BIN)
