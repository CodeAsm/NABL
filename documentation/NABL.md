# New Amsterdam Bootloader (NABL)

Technical specification and implementation documentation.

## Table of Contents

1. [Overview](#overview)
2. [Architecture](#architecture)
3. [Configuration System](#configuration-system)
4. [Kernel Loading](#kernel-loading)
5. [Boot Protocol](#boot-protocol)
6. [Calling Conventions](#calling-conventions)
7. [Boot Information Structure](#boot-information-structure)
8. [Memory Layout](#memory-layout)
9. [Implementation Details](#implementation-details)

## Overview

NABL is a UEFI bootloader designed to boot custom kernels in a UEFI environment. It supports:

- Configuration file-based boot options
- Kernel command line arguments
- Boot information structure passed to kernels
- System V ABI calling convention for kernel entry
- Future support for memory maps, framebuffer, and ACPI

## Architecture

### Compilation Targets

The bootloader has a unique architecture due to UEFI requirements:

- **Bootloader**: Compiled for `x86_64-unknown-windows` target
  - Required for UEFI PE32+ executable format
  - Uses Microsoft x64 calling convention
  - Entry point: `efi_main(EFI_HANDLE, EFI_SYSTEM_TABLE*)`

- **Kernel**: Typically compiled for `x86_64-elf` target
  - Standard ELF binary format
  - Uses System V AMD64 ABI calling convention
  - Entry point: `kernel_entry(BootInfo*)`

This **dual-ABI architecture** requires special handling when transferring control from bootloader to kernel.

## Configuration System

### Config File Location

NABL searches for `config.cfg` in the following locations (in order):

1. `\config.cfg` - Root of EFI partition
2. `\EFI\BOOT\config.cfg` - Same directory as bootloader
3. `\EFI\config.cfg` - EFI directory

If no configuration file is found, default values are used.

### Config File Format

The configuration file uses a simple key-value format:

```ini
# Comments start with #
# Format: key = value

kernel = kernel.bin
args = console=COM1 init=/sbin/init debug
```

### Supported Options

| Option | Description | Default | Example |
|--------|-------------|---------|---------|
| `kernel` | Path to kernel file (relative to EFI partition root) | `kernel.bin` | `kernel = boot\mykernel.elf` |
| `args` or `cmdline` | Kernel command line arguments | Empty string | `args = debug verbose root=/dev/sda1` |

### Parser Behavior

- Lines are trimmed of leading/trailing whitespace
- Empty lines are ignored
- Lines starting with `#` are treated as comments
- Format: `key = value` (spaces around `=` are optional)
- Unknown keys are silently ignored
- Later values override earlier ones
- Maximum config file size: 4096 bytes
- Arguments can be up to 256 wide characters (CHAR16)

### Internal Options Structure

```c
typedef struct {
    CHAR16 kernel_path[256];      // Path to kernel binary
    CHAR16 kernel_args[MAX_KERNEL_ARGS];  // Command line arguments
    int has_config;               // Whether config was loaded
} BootOptions;
```

## Kernel Loading

### Load Process

1. **File System Access**
   - Obtain `EFI_LOADED_IMAGE_PROTOCOL` from bootloader's image handle
   - Get `EFI_SIMPLE_FILE_SYSTEM_PROTOCOL` from boot device
   - Open root volume using `OpenVolume()`

2. **Configuration Loading**
   - Search for `config.cfg` in known locations
   - Parse configuration file if found
   - Update `BootOptions` structure

3. **Kernel File Loading**
   - Open kernel file specified in config (default: `kernel.bin`)
   - Load kernel into memory at fixed address: `0x100000` (1 MB)
   - Read in chunks of 4096 bytes
   - Maximum kernel size: 16 MB
   - Verify kernel is not empty

4. **Control Transfer**
   - Setup `BootInfo` structure
   - Switch calling convention from Windows to System V
   - Jump to kernel entry point

### Load Address

The kernel is always loaded at a fixed physical address:

```c
#define KERNEL_LOAD_ADDR 0x100000  // 1 MB
```

This address is chosen to:
- Avoid real-mode memory (0x0 - 0x100000)
- Provide predictable entry point
- Allow kernel to relocate itself if needed

### Binary Format

Currently, NABL loads **flat binary** files, not ELF executables. The kernel must be converted to raw binary:

```bash
llvm-objcopy -O binary kernel.elf kernel.bin
```

The bootloader:
- Does **not** parse ELF headers
- Does **not** perform relocation
- Simply loads the entire file to `KERNEL_LOAD_ADDR`
- Jumps to the first byte (entry point must be first in binary)

**Future Enhancement**: Full ELF loader with:
- ELF header parsing
- Program header processing
- Relocation support
- Entry point from ELF header

## Boot Protocol

### Protocol Version

Current version: **1**

The boot protocol defines how the bootloader communicates with the kernel.

### Magic Number

NABL uses the magic number: `0x4E41424C` (ASCII "NABL")

Kernels should verify this value to ensure they were loaded by NABL:

```c
if (boot_info->loader_magic == 0x4E41424C) {
    // Valid NABL boot
}
```

## Calling Conventions

### The ABI Problem

UEFI requires PE32+ executables, which use the **Microsoft x64 calling convention**:
- First argument: RCX
- Second argument: RDX
- Third argument: R8
- Fourth argument: R9
- Stack for additional arguments
- Caller cleans up stack

Most kernels expect the **System V AMD64 ABI**:
- First argument: RDI
- Second argument: RSI
- Third argument: RDX
- Fourth argument: RCX
- Fifth argument: R8
- Sixth argument: R9

### Solution: Inline Assembly

NABL uses inline assembly to explicitly set up the System V calling convention before jumping to the kernel:

```c
__asm__ volatile (
    "movq %0, %%rdi\n\t"   // Load boot_info pointer into RDI (System V first arg)
    "jmp *%1\n\t"          // Jump to kernel entry point
    :
    : "r"(&boot_info), "r"((uint64_t)KERNEL_LOAD_ADDR)
    : "rdi"
);
```

This ensures the `BootInfo` pointer is correctly passed in RDI regardless of the bootloader's calling convention.

### Why Not `__attribute__((sysv_abi))`?

While GCC/Clang support `__attribute__((sysv_abi))` to specify calling convention, using explicit inline assembly:
- Is more reliable across compilers
- Makes the ABI transition explicit and documented
- Avoids potential compiler optimization issues
- Clearly shows we're doing a one-way jump (no return)

## Boot Information Structure

### Structure Definition

```c
typedef struct {
    uint64_t loader_magic;          // Magic value: 0x4E41424C ("NABL")
    uint64_t version;               // Boot protocol version (currently 1)
    CHAR16 *cmdline;                // Kernel command line arguments
    EFI_SYSTEM_TABLE *system_table; // UEFI System Table pointer
    void *memory_map;               // Memory map (reserved for future)
    void *framebuffer_info;         // Framebuffer info (reserved for future)
    void *acpi_table;               // ACPI RSDP (reserved for future)
} BootInfo;
```

### Field Descriptions

#### loader_magic
- **Type**: `uint64_t`
- **Value**: `0x4E41424C` (ASCII "NABL")
- **Purpose**: Identifies the bootloader
- **Usage**: Kernel should verify this value

#### version
- **Type**: `uint64_t`
- **Value**: `1` (current protocol version)
- **Purpose**: Protocol version for compatibility checking
- **Usage**: Kernel can check version to determine available features

#### cmdline
- **Type**: `CHAR16*` (Wide character string)
- **Value**: Pointer to command line string from config.cfg
- **Encoding**: UTF-16LE (UEFI wide character)
- **Lifetime**: Valid until kernel returns or calls ExitBootServices
- **Usage**: Kernel parses for boot arguments
- **Note**: May be empty string (single null terminator) if no args specified

#### system_table
- **Type**: `EFI_SYSTEM_TABLE*`
- **Value**: Pointer to UEFI System Table
- **Purpose**: Allows kernel to use UEFI Boot Services
- **Lifetime**: Boot Services valid until ExitBootServices called
- **Usage**: Access to:
  - `BootServices` - Memory allocation, protocol access
  - `ConOut` - Console output
  - `RuntimeServices` - Available post-boot
  - Configuration tables (ACPI, SMBIOS, etc.)

#### memory_map
- **Type**: `void*`
- **Current Value**: `NULL` (not implemented)
- **Future**: Will contain UEFI memory map
- **Purpose**: Memory region information for kernel

#### framebuffer_info
- **Type**: `void*`
- **Current Value**: `NULL` (not implemented)
- **Future**: Will contain graphics framebuffer information
- **Purpose**: Graphics initialization data

#### acpi_table
- **Type**: `void*`
- **Current Value**: `NULL` (not implemented)
- **Future**: Will contain ACPI RSDP pointer
- **Purpose**: System configuration and power management

### Static Storage

The `BootInfo` structure is declared as `static` in the bootloader:

```c
static BootInfo boot_info;
```

This ensures:
- The structure persists after the bootloader's stack frame is destroyed
- The pointer remains valid when the kernel executes
- Memory is not in a temporary stack location

## Memory Layout

### Current Memory Map

```
0x00000000 - 0x000FFFFF  Real-mode memory, BIOS, VGA (1 MB)
0x00100000 - 0x01100000  Kernel loaded here (16 MB max)
0x01100000 - ?           Free memory (depends on system)
?          - ?           UEFI firmware reserved regions
?          - ?           Runtime services code/data
```

### Kernel Load Region

```
Address: 0x100000 (1 MB)
Max Size: 16 MB (0x1000000 bytes)
End: 0x1100000
```

### BootInfo Location

The `BootInfo` structure is in the bootloader's data section, which is in UEFI Boot Services memory. The kernel receives a pointer to this structure.

**Important**: If the kernel calls `ExitBootServices()`, it must copy any needed data from the `BootInfo` structure first, as Boot Services memory will be reclaimed.

### Future: Memory Map Support

Planned implementation will provide:

```c
typedef struct {
    uint32_t type;           // EFI_MEMORY_TYPE
    uint64_t phys_start;     // Physical address
    uint64_t virt_start;     // Virtual address (if mapped)
    uint64_t num_pages;      // Number of 4K pages
    uint64_t attribute;      // Memory attributes
} MemoryMapEntry;

typedef struct {
    uint32_t entry_size;     // Size of each entry
    uint32_t entry_count;    // Number of entries
    MemoryMapEntry entries[];// Variable length array
} MemoryMap;
```

## Implementation Details

### String Utilities

NABL implements custom wide-character string functions (UEFI uses UTF-16):

```c
UINTN strlen16(const CHAR16 *str);
void strcpy16(CHAR16 *dest, const CHAR16 *src);
int strcmp16(const CHAR16 *s1, const CHAR16 *s2);
int strncmp16(const CHAR16 *s1, const CHAR16 *s2, UINTN n);
CHAR16 *strchr16(CHAR16 *str, CHAR16 c);
void trim_line16(CHAR16 *str);
```

These avoid dependencies on external libraries and work correctly with UEFI's wide character strings.

### Config Parser

The parser is a simple state machine:

1. Read config file into buffer (max 4096 bytes)
2. Convert bytes to wide characters
3. Process line by line:
   - Accumulate characters until newline
   - Trim whitespace
   - Skip empty lines and comments
   - Split on `=` character
   - Trim key and value
   - Match against known keys
   - Update BootOptions structure

### Error Handling

NABL's error handling strategy:

- **Config not found**: Use default values, continue boot
- **Invalid config line**: Ignore line, continue parsing
- **Kernel not found**: Display error, halt
- **Kernel empty**: Display error, halt
- **Read failure**: Display EFI status code, halt

### Stack Considerations

The bootloader uses minimal stack space:
- Config buffer: 4096 bytes on stack in `try_load_config()`
- Line buffer: 512 wide chars (1024 bytes) in `parse_config()`
- Directory buffer: 1024 bytes in `efi_main()`

All critical data (BootOptions, BootInfo) is in static storage.

### Boot Services vs Runtime Services

**Boot Services** (available before ExitBootServices):
- Memory allocation
- Protocol access
- File I/O
- Device access

**Runtime Services** (available after ExitBootServices):
- Variable access
- Time services
- Reset/shutdown
- Virtual address mapping

NABL currently provides the System Table to the kernel, allowing access to both. The kernel decides when/if to call `ExitBootServices()`.

### Debugging

NABL outputs debug information to:
- UEFI ConOut (console output)
- Test kernels output to serial port (COM1, 0x3F8)

Debug output includes:
- Boot protocol version
- Config file search progress
- Parsed config values
- Kernel path and size
- Boot info summary

## Future Enhancements

### Planned Features

1. **Full ELF Loader**
   - Parse ELF headers
   - Load program segments at correct addresses
   - Perform relocations
   - Jump to entry point from ELF header

2. **Memory Map**
   - Get UEFI memory map
   - Format for kernel consumption
   - Mark kernel load region

3. **Graphics Framebuffer**
   - Set graphics mode
   - Provide framebuffer address
   - Include pitch, dimensions, pixel format

4. **ACPI/SMBIOS Tables**
   - Find RSDP in configuration tables
   - Pass to kernel for hardware discovery

5. **Multiboot2 Compatibility** (planned, not obviously right now)
   - Support Multiboot2 protocol
   - Allow booting existing kernels

6. **Multiple Boot Entries**
   - Boot menu
   - Timeout
   - Default entry selection

7. **Module Loading**
   - Load initrd/initramfs
   - Load additional modules
   - Pass module info to kernel

## Example Kernel Implementation

### Minimal Kernel

```c
#include <stdint.h>

typedef uint16_t CHAR16;

typedef struct {
    uint64_t loader_magic;
    uint64_t version;
    CHAR16 *cmdline;
    void *system_table;
    void *memory_map;
    void *framebuffer_info;
    void *acpi_table;
} BootInfo;

void kernel_main(BootInfo *boot_info)
{
    // Verify we were loaded by NABL
    if (boot_info->loader_magic != 0x4E41424C) {
        return; // Not loaded by NABL
    }
    
    // Check protocol version
    if (boot_info->version != 1) {
        return; // Unsupported version
    }
    
    // Parse command line if present
    if (boot_info->cmdline && boot_info->cmdline[0] != 0) {
        // Parse cmdline...
    }
    
    // Use UEFI services if needed
    // EFI_SYSTEM_TABLE *st = boot_info->system_table;
    
    // Your kernel code here...
    
    for (;;) {
        __asm__ volatile("hlt");
    }
}

// Entry point - must be first in binary
__attribute__((section(".text.start")))
void kernel_entry(BootInfo *boot_info)
{
    kernel_main(boot_info);
}
```

### Linker Script

Ensure kernel entry is at the start of the binary:

```ld
SECTIONS
{
    . = 0x100000;
    
    .text : {
        *(.text.start)    /* Entry point first */
        *(.text)
    }
    
    .rodata : { *(.rodata) }
    .data : { *(.data) }
    .bss : { *(.bss) }
}
```

## References

- UEFI Specification 2.10
- System V AMD64 ABI
- Microsoft x64 Calling Convention
- ELF Specification

## Version History

- **v0.1**: Initial implementation
  - Basic kernel loading
  - UEFI boot
  
- **v0.2**: Configuration system
  - Config file parsing
  - Kernel arguments
  - BootInfo structure
  - ABI handling
