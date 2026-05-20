# NABL Configuration System

## Overview

NABL bootloader now supports a configuration file system (`config.cfg`) and passes structured boot information to the kernel.

## Configuration File (config.cfg)

### File Locations

The bootloader searches for `config.cfg` in the following locations (in order):

1. `\config.cfg` - Root of EFI partition
2. `\EFI\BOOT\config.cfg` - Same directory as bootloader
3. `\EFI\config.cfg` - EFI directory

If no configuration file is found, default values are used.

### Syntax

```
# Comments start with #
# Format: key = value

kernel = kernel.bin
args = console=tty0 init=/sbin/init debug
```

### Supported Options

- **kernel**: Path to the kernel file (default: `kernel.bin`)
  - Relative to EFI partition root
  - Example: `kernel = boot\mykernel.elf`

- **args** or **cmdline**: Kernel command line arguments
  - Passed to kernel via BootInfo structure
  - Example: `args = debug verbose root=/dev/sda1`

- **bootloader-debug**: true or false
  - will allow gdb to debug the bootloader
  - Example: `bootloader-debug = true`

## Boot Information Structure

The bootloader passes a `BootInfo` structure to the kernel entry point.

### Structure Definition

```c
typedef uint16_t CHAR16;
typedef uint64_t UINTN;

typedef struct {
    uint64_t loader_magic;      // Magic value: 0x4E41424C ("NABL")
    uint64_t version;           // Boot protocol version (currently 1)
    CHAR16 *cmdline;            // Kernel command line arguments
    void *system_table;         // UEFI System Table (EFI_SYSTEM_TABLE*)
    void *memory_map;           // Memory map (reserved for future)
    void *framebuffer_info;     // Framebuffer info (reserved for future)
    void *acpi_table;           // ACPI RSDP (reserved for future)
} BootInfo;
```

### Kernel Entry Point

Your kernel must accept the BootInfo structure:

```c
void kernel_entry(BootInfo *boot_info)
{
    // Verify bootloader magic
    if (boot_info->loader_magic == 0x4E41424C) {
        // Valid NABL boot
        // Access system_table, cmdline, etc.
    }
    
    // Your kernel initialization...
}
```

### Field Descriptions

- **loader_magic**: Always `0x4E41424C` ("NABL" in ASCII)
  - Use this to verify you were loaded by NABL
  
- **version**: Boot protocol version
  - Currently 1
  - Check this for compatibility
  
- **cmdline**: Wide character string (CHAR16*)
  - Contains kernel command line arguments from config.cfg
  - NULL-terminated
  - May be empty string if no args specified
  
- **system_table**: Pointer to UEFI System Table
  - Allows kernel to use UEFI Boot Services (before ExitBootServices)
  - Useful for getting memory map, graphics, etc.
  
- **memory_map**: Reserved for future use
  - Will contain UEFI memory map
  - Currently NULL
  
- **framebuffer_info**: Reserved for future use
  - Will contain graphics mode and framebuffer address
  - Currently NULL
  
- **acpi_table**: Reserved for future use
  - Will contain ACPI RSDP pointer
  - Currently NULL

## Example Kernel Implementation

See `tests/001_buildtrain/kernel.c` for a complete example.

```c
void kernel_main(BootInfo *boot_info)
{
    if (boot_info->loader_magic == 0x4E41424C) {
        // Parse command line
        if (boot_info->cmdline && boot_info->cmdline[0] != 0) {
            // Process arguments
        }
        
        // Access UEFI services (if needed)
        EFI_SYSTEM_TABLE *st = boot_info->system_table;
        // Use st->BootServices, st->ConOut, etc.
    }
}
```

## Future Enhancements

Planned additions to the BootInfo structure:

1. **Memory Map**: Full UEFI memory map
   - Usable memory regions
   - Reserved regions
   - MMIO regions

2. **Framebuffer Info**:
   - Linear framebuffer address
   - Width, height, pitch
   - Pixel format

3. **ACPI Tables**:
   - RSDP pointer for ACPI access
   - System configuration tables

4. **Additional Config Options**:
   - Boot timeout
   - Multiple boot entries
   - Graphics mode selection
   - Module loading

## Implementation Notes

### Option System

The bootloader maintains a `BootOptions` structure internally:

```c
typedef struct {
    CHAR16 kernel_path[256];
    CHAR16 kernel_args[MAX_KERNEL_ARGS];
    int has_config;
} BootOptions;
```

This allows any internal function to:
- Read current configuration
- Modify boot parameters dynamically
- Chain to other boot logic

### String Utilities

The bootloader includes CHAR16 (wide character) string utilities:
- `strlen16()` - Get string length
- `strcpy16()` - Copy strings
- `strcmp16()` - Compare strings
- `strchr16()` - Find character
- `trim_line16()` - Remove whitespace

### Parser Behavior

- Lines are trimmed of whitespace
- Empty lines are ignored
- Lines starting with `#` are comments
- `key = value` format (spaces around `=` are optional)
- Unknown keys are silently ignored
- Later values override earlier values

## Testing

1. Create `config.cfg` in your EFI partition root:
   ```
   kernel = test_kernel.bin
   args = debug mode=test
   ```

2. Build and run NABL bootloader

3. Check serial output for configuration loading messages

4. Kernel should receive boot info with specified arguments

## Troubleshooting

**Config not loading?**
- Check file is named exactly `config.cfg`
- Verify file is in one of the search paths
- Check bootloader output for "Config file found" message

**Arguments not passed?**
- Verify `args` or `cmdline` line in config.cfg
- Check kernel is reading `boot_info->cmdline` correctly
- Use serial output to debug

**Wrong kernel loading?**
- Check `kernel` path in config.cfg
- Path is relative to EFI partition root
- Use forward slashes `/` or backslashes `\\`
