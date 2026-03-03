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

# Bootloader files
LOADER_SRC = $(SRC_DIR)/loader.c
LOADER_OBJ = $(BUILD_DIR)/loader.o
BOOTX64_EFI = $(BUILD_DIR)/BOOTX64.EFI

# Test kernels
KERNEL_001 = $(BUILD_DIR)/kernel-001.bin
KERNEL_002 = $(BUILD_DIR)/kernel-002.bin
KERNEL_003 = $(BUILD_DIR)/kernel-003.bin

# Disk images
DISK_001 = $(BUILD_DIR)/disk-001.img
DISK_002 = $(BUILD_DIR)/disk-002.img
DISK_003 = $(BUILD_DIR)/disk-003.img

OVMF = /usr/share/OVMF/x64/OVMF.4m.fd

# Targets
.PHONY: all clean run test test-001 test-002 test-003 kernel-001 kernel-002 kernel-003 disk-001 disk-002 disk-003

all: $(BOOTX64_EFI) kernel-001 kernel-002 kernel-003 disk-001 disk-002 disk-003

# Bootloader compilation
$(LOADER_OBJ): $(LOADER_SRC)
	@$(MKDIR) $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $(LOADER_SRC) -o $(LOADER_OBJ)

$(BOOTX64_EFI): $(LOADER_OBJ)
	$(LD) $(LDFLAGS) -out:$(BOOTX64_EFI) $(LOADER_OBJ)

# Kernel compilation - roep Makefile aan in elke test directory
kernel-001:
	@$(MAKE) -C $(TESTS_DIR)/001_buildtrain

kernel-002:
	@$(MAKE) -C $(TESTS_DIR)/002_framebuffer

kernel-003:
	@$(MAKE) -C $(TESTS_DIR)/003_driver

# Disk image creation per test
disk-001: $(BOOTX64_EFI) kernel-001
	@$(MKDIR) $(BUILD_DIR)/image-001/EFI/BOOT
	cp $(BOOTX64_EFI) $(BUILD_DIR)/image-001/EFI/BOOT/
	cp $(KERNEL_001) $(BUILD_DIR)/image-001/kernel.bin
	$(DD) if=/dev/zero of=$(DISK_001) bs=1M count=64
	@echo "Creating vfat filesystem for test 001..."
	@mkfs.vfat $(DISK_001) 2>/dev/null || echo "Note: mkfs.vfat may need installation"
	@echo "Populating disk image 001..."
	@mcopy -i $(DISK_001) -s $(BUILD_DIR)/image-001/* :: 2>/dev/null || echo "Note: mcopy failed"

disk-002: $(BOOTX64_EFI) kernel-002
	@$(MKDIR) $(BUILD_DIR)/image-002/EFI/BOOT
	cp $(BOOTX64_EFI) $(BUILD_DIR)/image-002/EFI/BOOT/
	cp $(KERNEL_002) $(BUILD_DIR)/image-002/kernel.bin
	$(DD) if=/dev/zero of=$(DISK_002) bs=1M count=64
	@echo "Creating vfat filesystem for test 002..."
	@mkfs.vfat $(DISK_002) 2>/dev/null || echo "Note: mkfs.vfat may need installation"
	@echo "Populating disk image 002..."
	@mcopy -i $(DISK_002) -s $(BUILD_DIR)/image-002/* :: 2>/dev/null || echo "Note: mcopy failed"

disk-003: $(BOOTX64_EFI) kernel-003
	@$(MKDIR) $(BUILD_DIR)/image-003/EFI/BOOT
	cp $(BOOTX64_EFI) $(BUILD_DIR)/image-003/EFI/BOOT/
	cp $(KERNEL_003) $(BUILD_DIR)/image-003/kernel.bin
	$(DD) if=/dev/zero of=$(DISK_003) bs=1M count=64
	@echo "Creating vfat filesystem for test 003..."
	@mkfs.vfat $(DISK_003) 2>/dev/null || echo "Note: mkfs.vfat may need installation"
	@echo "Populating disk image 003..."
	@mcopy -i $(DISK_003) -s $(BUILD_DIR)/image-003/* :: 2>/dev/null || echo "Note: mcopy failed"

# Run specific test
test-001: disk-001
	@echo "Running test 001_buildtrain..."
	$(QEMU) \
		-bios $(OVMF) \
		-drive format=raw,file=$(DISK_001) \
		-serial stdio

test-002: disk-002
	@echo "Running test 002_framebuffer..."
	$(QEMU) \
		-bios $(OVMF) \
		-drive format=raw,file=$(DISK_002) \
		-serial stdio

test-003: disk-003
	@echo "Running test 003_driver..."
	$(QEMU) \
		-bios $(OVMF) \
		-drive format=raw,file=$(DISK_003) \
		-serial stdio

# Run all tests sequentially
test:
	@echo "=== Running NABL Test Suite ==="
	@$(MAKE) test-001
	@echo ""
	@echo "Test 001 complete. Press ENTER for test 002..."
	@read dummy
	@$(MAKE) test-002
	@echo ""
	@echo "Test 002 complete. Press ENTER for test 003..."
	@read dummy
	@$(MAKE) test-003
	@echo ""
	@echo "=== All tests complete ==="

# Convenience target - run default test
run: test-001

# Clean
clean:
	$(RM) $(BUILD_DIR)
	@$(MAKE) -C $(TESTS_DIR)/001_buildtrain clean 2>/dev/null || true
	@$(MAKE) -C $(TESTS_DIR)/002_framebuffer clean 2>/dev/null || true
	@$(MAKE) -C $(TESTS_DIR)/003_driver clean 2>/dev/null || true
.DEFAULT_GOAL := all
