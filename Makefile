# Toolchain
CC = clang
LD = ld.lld
OBJCOPY = llvm-objcopy
MKDIR = mkdir -p
RM = rm -rf
DD = dd
MKFS = mkfs.vfat
MCOPY = mcopy
QEMU = qemu-system-x86_64

# Paths
SRC_DIR = src
TESTS_DIR = tests
BUILD_DIR = build
IMG_DIR = image

# Test selection (default to 001)
TEST_NUM ?= 001_buildtrain
TEST_DIR = $(TESTS_DIR)/$(TEST_NUM)

# Bootloader version compiled into source (prefers git describe)
BOOT_VERSION ?= $(shell git describe --tags --always --dirty 2>/dev/null || echo 0.1)

# Compiler Flags for x86_64 UEFI
CFLAGS = -target x86_64-unknown-windows \
         -ffreestanding \
         -fno-stack-protector \
         -mno-red-zone \
         -fshort-wchar \
         -Wall -Wextra \
		 -I$(SRC_DIR) \
		 -DNABL_VERSION=\"$(BOOT_VERSION)\"

LDFLAGS = -flavor link \
          -subsystem:efi_application \
          -entry:efi_main \
          -dll \
          -nodefaultlib

# Files
LOADER_SRC = $(SRC_DIR)/loader.c
LOADER_OBJ = $(BUILD_DIR)/loader.o
BOOTX64_EFI = $(BUILD_DIR)/BOOTX64.EFI

KERNEL_SRC = $(TEST_DIR)/kernel.c
KERNEL_OBJ = $(BUILD_DIR)/kernel.o
KERNEL_ELF = $(BUILD_DIR)/kernel.elf
KERNEL_BIN = $(BUILD_DIR)/kernel.bin

DISK_IMG = $(BUILD_DIR)/disk.img
OVMF = /usr/share/OVMF/x64/OVMF.4m.fd

# Targets
.PHONY: all clean run test test-001 test-002

all: $(BOOTX64_EFI) $(KERNEL_BIN) $(DISK_IMG)

# Loader compilation
$(LOADER_OBJ): $(LOADER_SRC)
	@$(MKDIR) $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $(LOADER_SRC) -o $(LOADER_OBJ)

$(BOOTX64_EFI): $(LOADER_OBJ)
	$(LD) $(LDFLAGS) -out:$(BOOTX64_EFI) $(LOADER_OBJ)

# Kernel compilation
$(KERNEL_OBJ): $(KERNEL_SRC)
	@$(MKDIR) $(BUILD_DIR)
	$(CC) -ffreestanding \
		-fno-stack-protector \
		-mno-red-zone \
		-c $(KERNEL_SRC) -o $(KERNEL_OBJ)

$(KERNEL_ELF): $(KERNEL_OBJ)
	$(LD) $(KERNEL_OBJ) -o $(KERNEL_ELF)

$(KERNEL_BIN): $(KERNEL_ELF)
	$(OBJCOPY) -O binary $(KERNEL_ELF) $(KERNEL_BIN)

# Disk image creation with loopback mount
$(DISK_IMG): $(BOOTX64_EFI) $(KERNEL_BIN)
	@$(MKDIR) $(IMG_DIR)/EFI/BOOT
	cp $(BOOTX64_EFI) $(IMG_DIR)/EFI/BOOT/
	cp $(KERNEL_BIN) $(IMG_DIR)/
	$(DD) if=/dev/zero of=$(DISK_IMG) bs=1M count=64
	@echo "Creating vfat filesystem..." && \
	  mkfs.vfat $(DISK_IMG) 2>/dev/null || \
	  echo "Note: mkfs.vfat may need installation"
	@echo "Populating disk image..." && \
	  mcopy -i $(DISK_IMG) -s $(IMG_DIR)/* :: 2>/dev/null || \
	  echo "Note: mcopy failed, disk may be empty"

# Run QEMU
run: $(BOOTX64_EFI) $(KERNEL_BIN)
	@$(MKDIR) $(IMG_DIR)/EFI/BOOT
	cp $(BOOTX64_EFI) $(IMG_DIR)/EFI/BOOT/
	cp $(KERNEL_BIN) $(IMG_DIR)/
	$(QEMU) \
		-bios $(OVMF) \
		-drive format=raw,file=fat:rw:$(IMG_DIR) \
		-serial stdio

# Test individual test
test-001:
	@echo "Running test 001_buildtrain..."
	@$(MAKE) clean
	@$(MAKE) TEST_NUM=001_buildtrain run

test-002:
	@echo "Running test 002_framebuffer..."
	@$(MAKE) clean
	@$(MAKE) TEST_NUM=002_framebuffer run

# Run all tests sequentially
test:
	@echo "=== Running NABL Test Suite ==="
	@$(MAKE) test-001
	@echo ""
	@echo "Test 001 complete. Press ENTER for test 002..."
	@read dummy
	@$(MAKE) test-002
	@echo ""
	@echo "=== All tests complete ==="

# Run QEMU with disk image
run-disk: $(DISK_IMG)
	$(QEMU) \
		-bios $(OVMF) \
		-drive format=raw,file=$(DISK_IMG) \
		-serial stdio

# Clean
clean:
	$(RM) $(BUILD_DIR) $(IMG_DIR) $(DISK_IMG)

.DEFAULT_GOAL := all
