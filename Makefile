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
QEMU_CPU = host

# Paths
SRC_DIR = src
TESTS_DIR = tests
BUILD_DIR = build

# Bootloader version compiled into source (prefers git describe)
BOOT_VERSION ?= $(shell git describe --tags --always --dirty 2>/dev/null || echo 0.1)
EXTRA_CFLAGS ?=

# Compiler Flags for x86_64 UEFI
BASE_CFLAGS = -target x86_64-unknown-windows \
		 -g -O0 \
		 -gdwarf \
		 -ffreestanding \
         -fno-stack-protector \
         -fno-stack-check \
         -mno-stack-arg-probe \
         -mno-red-zone \
         -fshort-wchar \
         -Wall -Wextra \
		 -I$(SRC_DIR) \
		 -DNABL_VERSION=\"$(BOOT_VERSION)\"
CFLAGS ?=
override CFLAGS += $(BASE_CFLAGS) $(EXTRA_CFLAGS)

LDFLAGS = -flavor link \
          -subsystem:efi_application \
          -entry:efi_main \
          -dll \
          -nodefaultlib
# Add debug info to linker output for GDB
LDFLAGS += -debug:dwarf

# Bootloader files
LOADER_SRC = $(SRC_DIR)/loader.c
LOADER_OBJ = $(BUILD_DIR)/loader.o
BOOTX64_EFI = $(BUILD_DIR)/BOOTX64.EFI
BOOTX64_DEBUG = $(BUILD_DIR)/BOOTX64.debug

# Auto-discovered tests from tests/*/
TEST_DIRS = $(sort $(patsubst %/,%,$(wildcard $(TESTS_DIR)/*/)))
TEST_NAMES = $(notdir $(TEST_DIRS))
test_id = $(firstword $(subst _, ,$(1)))

TEST_IDS = $(foreach t,$(TEST_NAMES),$(call test_id,$(t)))
KERNEL_TARGETS = $(addprefix kernel-,$(TEST_IDS))
DISK_TARGETS = $(addprefix disk-,$(TEST_IDS))
TEST_TARGETS = $(addprefix test-,$(TEST_IDS))
RUN_TARGET = $(if $(firstword $(TEST_IDS)),test-$(firstword $(TEST_IDS)),)

OVMF = /usr/share/OVMF/x64/OVMF.4m.fd

# Aetherium targets
AETHERIUM_KERNEL = $(BUILD_DIR)/aetherium.bin
AETHERIUM_DISK = $(BUILD_DIR)/disk-aetherium.img

# Targets
.PHONY: all clean run test aetherium run-aetherium $(KERNEL_TARGETS) $(DISK_TARGETS) $(TEST_TARGETS)

all: $(BOOTX64_DEBUG) $(KERNEL_TARGETS) $(DISK_TARGETS)

# Bootloader compilation
$(LOADER_OBJ): $(LOADER_SRC)
	@$(MKDIR) $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $(LOADER_SRC) -o $(LOADER_OBJ)

$(BOOTX64_EFI): $(LOADER_OBJ)
	$(LD) $(LDFLAGS) -out:$(BOOTX64_EFI) $(LOADER_OBJ)

$(BOOTX64_DEBUG): $(BOOTX64_EFI)
	$(OBJCOPY) --only-keep-debug $(BOOTX64_EFI) $(BOOTX64_DEBUG)

# Generate kernel-<id>, disk-<id> and test-<id> targets per tests/<id>_<name>/
define DEFINE_TEST_RULES
kernel-$(1):
	@$(MAKE) -C $(TESTS_DIR)/$(2)

disk-$(1): $(BOOTX64_EFI) kernel-$(1)
	@$(MKDIR) $(BUILD_DIR)/image-$(1)/EFI/BOOT
	cp $(BOOTX64_EFI) $(BUILD_DIR)/image-$(1)/EFI/BOOT/
	cp $(BUILD_DIR)/kernel-$(1).bin $(BUILD_DIR)/image-$(1)/kernel.bin
	mv $(BUILD_DIR)/config.cfg $(BUILD_DIR)/image-$(1)/config.cfg
	$(DD) if=/dev/zero of=$(BUILD_DIR)/disk-$(1).img bs=1M count=64
	@echo "Creating vfat filesystem for test $(1)..."
	@$(MKFS) $(BUILD_DIR)/disk-$(1).img 2>/dev/null || echo "Note: mkfs.vfat may need installation"
	@echo "Populating disk image $(1)..."
	@$(MCOPY) -i $(BUILD_DIR)/disk-$(1).img -s $(BUILD_DIR)/image-$(1)/* :: 2>/dev/null || echo "Note: mcopy failed"

test-$(1): disk-$(1)
	@echo "Running test $(2)..."
	$(QEMU) \
		-bios $(OVMF) \
		-cpu $(QEMU_CPU) -enable-kvm \
		-drive format=raw,file=$(BUILD_DIR)/disk-$(1).img \
		-serial stdio 
endef

$(foreach test_name,$(TEST_NAMES),$(eval $(call DEFINE_TEST_RULES,$(call test_id,$(test_name)),$(test_name))))

# Aetherium build and run
aetherium-kernel:
	@$(MAKE) -C aetherium

aetherium-disk: $(BOOTX64_EFI) aetherium-kernel
	@$(MKDIR) $(BUILD_DIR)/image-aetherium/EFI/BOOT
	cp $(BOOTX64_EFI) $(BUILD_DIR)/image-aetherium/EFI/BOOT/
	cp $(AETHERIUM_KERNEL) $(BUILD_DIR)/image-aetherium/aetherium.bin
	if [ -f $(BUILD_DIR)/config.cfg ]; then cp $(BUILD_DIR)/config.cfg $(BUILD_DIR)/image-aetherium/config.cfg; fi
	$(DD) if=/dev/zero of=$(AETHERIUM_DISK) bs=1M count=64
	@echo "Creating vfat filesystem for aetherium..."
	@$(MKFS) $(AETHERIUM_DISK) 2>/dev/null || echo "Note: mkfs.vfat may need installation"
	@echo "Populating disk image for aetherium..."
	@$(MCOPY) -i $(AETHERIUM_DISK) -s $(BUILD_DIR)/image-aetherium/* :: 2>/dev/null || echo "Note: mcopy failed"

run-aetherium: aetherium-disk
	@echo "Running aetherium..."
	$(QEMU) \
		-bios $(OVMF) \
		-cpu $(QEMU_CPU) -enable-kvm \
		-drive format=raw,file=$(AETHERIUM_DISK) \
		-serial stdio

# Convenience alias
aetherium: run-aetherium

debug-aetherium: aetherium-disk $(BOOTX64_DEBUG)
	@echo "Running aetherium in debug mode..."
	$(QEMU) \
		-bios $(OVMF) \
		-cpu $(QEMU_CPU) -enable-kvm \
		-drive format=raw,file=$(AETHERIUM_DISK) \
		-serial stdio \
		-s -S
		
# Run all tests sequentially
test:
	@echo "=== Running NABL Test Suite ==="
	@set -e; \
	if [ -z "$(TEST_IDS)" ]; then \
		echo "No tests found under $(TESTS_DIR)/"; \
		exit 0; \
	fi; \
	for id in $(TEST_IDS); do \
		$(MAKE) test-$$id; \
		echo ""; \
	done; \
	echo "=== All tests complete ==="

# Convenience target - run default test
run: $(RUN_TARGET)
	@if [ -z "$(RUN_TARGET)" ]; then \
		echo "No tests found under $(TESTS_DIR)/"; \
		exit 1; \
	fi

# Clean
clean:
	$(RM) $(BUILD_DIR)
	@for dir in $(TEST_DIRS); do \
		$(MAKE) -C $$dir clean 2>/dev/null || true; \
	done
.DEFAULT_GOAL := all
