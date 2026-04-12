#include "efi.h"
#include "framebuffer.h"
#include "acpi.h"
#include <stddef.h>

#ifndef NABL_VERSION
#define NABL_VERSION "0.1"
#endif

#define WIDEN2(x) L##x
#define WIDEN(x) WIDEN2(x)

#define KERNEL_LOAD_ADDR 0x100000
#define KERNEL_CHUNK_SIZE 4096
#define KERNEL_MAX_SIZE (16 * 1024 * 1024)
#define CONFIG_FILE_MAX_SIZE 4096
#define MAX_KERNEL_ARGS 256

/* @brief Bootloader configuration options parsed from config file
 * This structure holds the configuration options that can be set in the config.cfg file on the EFI partition. It includes the kernel path, kernel arguments, and flags for behavior such as whether to exit UEFI before jumping to the kernel.
 * The config file is a simple key=value format, and the loader will look for it in multiple locations on the EFI partition. If found, it will override the default boot options.
 */
typedef struct {
    CHAR16 kernel_path[256];
    CHAR16 kernel_args[MAX_KERNEL_ARGS];
    int has_config;
    int exit_uefi;
    int debug; 

} BootOptions;

// Kernel-visible memory map entry format
typedef struct {
    uint64_t base_addr;
    uint64_t length;
    uint32_t type;
    uint32_t reserved;
} MemoryMapEntry;

// Boot information to pass to kernel
// Must be layout-compatible with aetherium kernel include/boot_info.h
typedef struct {
    uint64_t loader_magic;      // Magic value: 0x4E41424C ("NABL")
    uint64_t version;           // Boot protocol version
    CHAR16 *cmdline;            // Kernel command line arguments
    MemoryMapEntry *memory_map; // Pointer to kernel memory map entries
    uint64_t memory_map_count;  // Number of entries in memory_map
    FramebufferInfo *framebuffer_info; // Framebuffer details
    void *acpi_rsdp;            // ACPI RSDP (future)
    EFI_SYSTEM_TABLE *uefi_system_table; // UEFI System Table (for kernel check)
} BootInfo;


// Minimal memcpy implementation
void *memcpy(void *dest, const void *src, unsigned long n)
{
    unsigned char *d = (unsigned char*)dest;
    const unsigned char *s = (const unsigned char*)src;
    for (unsigned long i = 0; i < n; i++)
        d[i] = s[i];
    return dest;
}

// String length for wide characters
UINTN strlen16(const CHAR16 *str)
{
    UINTN len = 0;
    while (str[len] != 0)
        len++;
    return len;
}

// String copy for wide characters
void strcpy16(CHAR16 *dest, const CHAR16 *src)
{
    UINTN i = 0;
    while (src[i] != 0) {
        dest[i] = src[i];
        i++;
    }
    dest[i] = 0;
}

/*
 * String comparison for wide characters
 * Returns 0 if equal, <0 if s1 < s2, >0 if s1 > s2
 */
int strcmp16(const CHAR16 *s1, const CHAR16 *s2)
{
    UINTN i = 0;
    while (s1[i] != 0 && s2[i] != 0) {
        if (s1[i] != s2[i])
            return (s1[i] < s2[i]) ? -1 : 1;
        i++;
    }
    if (s1[i] == s2[i])
        return 0;
    return (s1[i] == 0) ? -1 : 1;
}

// Compare first n characters
int strncmp16(const CHAR16 *s1, const CHAR16 *s2, UINTN n)
{
    for (UINTN i = 0; i < n; i++) {
        if (s1[i] != s2[i])
            return (s1[i] < s2[i]) ? -1 : 1;
        if (s1[i] == 0)
            return 0;
    }
    return 0;
}

// Find character in string
CHAR16 *strchr16(CHAR16 *str, CHAR16 c)
{
    while (*str != 0) {
        if (*str == c)
            return str;
        str++;
    }
    return 0;
}

// Trim whitespace from line (spaces, tabs, CR, LF)
void trim_line16(CHAR16 *str)
{
    UINTN i = 0;
    UINTN start = 0;
    UINTN end = strlen16(str);
    
    // Find first non-whitespace
    while (str[start] == L' ' || str[start] == L'\t' || 
           str[start] == L'\r' || str[start] == L'\n')
        start++;
    
    // Find last non-whitespace
    while (end > start && 
           (str[end-1] == L' ' || str[end-1] == L'\t' || 
            str[end-1] == L'\r' || str[end-1] == L'\n'))
        end--;
    
    // Copy trimmed string
    for (i = 0; i < (end - start); i++)
        str[i] = str[start + i];
    str[i] = 0;
}
// Helper to convert uint64 to hex string
void uint64_to_hex(uint64_t value, CHAR16 *buf)
{
    const CHAR16 hex[] = L"0123456789ABCDEF";
    buf[0] = L'0';
    buf[1] = L'x';
    int pos = 2;
    for (int i = 60; i >= 0; i -= 4) {
        buf[pos++] = hex[(value >> i) & 0xF];
    }
    buf[pos] = 0;
}

// Print a uint64 value
void print_uint64(EFI_SYSTEM_TABLE *ST, CHAR16 *prefix, uint64_t value)
{
    CHAR16 buf[32];
    uint64_to_hex(value, buf);
    ST->ConOut->OutputString(ST->ConOut, prefix);
    ST->ConOut->OutputString(ST->ConOut, buf);
    ST->ConOut->OutputString(ST->ConOut, L"\r\n");
}

static void print_status(EFI_SYSTEM_TABLE *st, CHAR16 *label, EFI_STATUS status)
{
    st->ConOut->OutputString(st->ConOut, label);
    print_uint64(st, L"", status);
}

static void print_entry_name(EFI_SYSTEM_TABLE *st, EFI_FILE_INFO *info, UINTN size)
{
    CHAR16 name[256];
    UINTN i;
    UINTN max_chars = 0;
    UINTN header_size = 80; /* Offset of FileName in EFI_FILE_INFO */

    if (size > header_size) {
        max_chars = (size - header_size) / sizeof(CHAR16);
    }

    if (max_chars == 0) {
        st->ConOut->OutputString(st->ConOut, L"<invalid entry>");
        return;
    }

    if (max_chars > 255) {
        max_chars = 255;
    }

    for (i = 0; i < max_chars; i++) {
        name[i] = info->FileName[i];
        if (name[i] == 0) {
            break;
        }
    }

    if (i == max_chars) {
        name[255] = 0;
    } else {
        name[i] = 0;
    }

    st->ConOut->OutputString(st->ConOut, name);
}

// Parse config file and update boot options
static void parse_config(
    EFI_SYSTEM_TABLE *SystemTable,
    uint8_t *config_data,
    UINTN config_size,
    BootOptions *options
)
{
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Parsing configuration file...\r\n");
    
    // Convert to wide char buffer for easier parsing
    CHAR16 line[512];
    UINTN line_pos = 0;
    
    for (UINTN i = 0; i < config_size; i++) {
        CHAR16 c = (CHAR16)config_data[i];
        
        // Handle line endings
        if (c == L'\n' || c == L'\r') {
            if (line_pos > 0) {
                line[line_pos] = 0;
                trim_line16(line);
                
                // Skip empty lines and comments
                if (line[0] != 0 && line[0] != L'#') {
                    // Look for '=' separator
                    CHAR16 *eq = strchr16(line, L'=');
                    if (eq) {
                        *eq = 0;  // Split key and value
                        CHAR16 *key = line;
                        CHAR16 *value = eq + 1;
                        
                        trim_line16(key);
                        trim_line16(value);
                        
                        // Parse known options
                        if (strcmp16(key, L"kernel") == 0) {
                            strcpy16(options->kernel_path, value);
                            SystemTable->ConOut->OutputString(SystemTable->ConOut, L"  kernel = ");
                            SystemTable->ConOut->OutputString(SystemTable->ConOut, value);
                            SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n");
                        }
                        else if (strcmp16(key, L"args") == 0 || strcmp16(key, L"cmdline") == 0) {
                            strcpy16(options->kernel_args, value);
                            SystemTable->ConOut->OutputString(SystemTable->ConOut, L"  args = ");
                            SystemTable->ConOut->OutputString(SystemTable->ConOut, value);
                            SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n");
						}
						else if (strcmp16(key, L"exit-uefi") == 0) {
							if (strcmp16(value, L"true") == 0 || strcmp16(value, L"1") == 0) {
								options->exit_uefi = 1;
								SystemTable->ConOut->OutputString(SystemTable->ConOut, L"  exit-uefi = true\r\n");
							} else {
								options->exit_uefi = 0;
								SystemTable->ConOut->OutputString(SystemTable->ConOut, L"  exit-uefi = false\r\n");
							} 
						} else if (strcmp16(key, L"bootloader-debug") == 0) {
						if (strcmp16(value, L"true") == 0 || strcmp16(value, L"1") == 0) {
							options->debug = 1;
							SystemTable->ConOut->OutputString(SystemTable->ConOut, L"  bootloader-debug = true\r\n");
						} else {
							options->debug = 0;
							SystemTable->ConOut->OutputString(SystemTable->ConOut, L"  bootloader-debug = false\r\n");
						}
					} else {
						SystemTable->ConOut->OutputString(SystemTable->ConOut, L"  Invalid config line (no '='): ");
						SystemTable->ConOut->OutputString(SystemTable->ConOut, line);
						SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n");						}
                    }
                }
                line_pos = 0;
            }
        }
        else if (line_pos < 511) {
            line[line_pos++] = c;
        }
    }
    
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Configuration parsed.\r\n");
}

// Try to load config file
static EFI_STATUS try_load_config(
    EFI_SYSTEM_TABLE *SystemTable,
    EFI_FILE_HANDLE Root,
    CHAR16 *config_path,
    BootOptions *options
)
{
    EFI_STATUS status;
    EFI_FILE_HANDLE ConfigFile;
    uint8_t config_buffer[CONFIG_FILE_MAX_SIZE];
    UINTN read_size = CONFIG_FILE_MAX_SIZE;
    
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Looking for config at: ");
    SystemTable->ConOut->OutputString(SystemTable->ConOut, config_path);
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n");
    
    status = Root->Open(
        Root,
        &ConfigFile,
        config_path,
        EFI_FILE_MODE_READ,
        0
    );
    
    if (status != EFI_SUCCESS) {
        return status;
    }
    
    status = ConfigFile->Read(ConfigFile, &read_size, config_buffer);
    
    if (status == EFI_SUCCESS && read_size > 0) {
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Config file found and loaded.\r\n");
        parse_config(SystemTable, config_buffer, read_size, options);
        options->has_config = 1;
    }
    
    return status;
}

// Initialize boot options with defaults
static void init_boot_options(BootOptions *options)
{
    strcpy16(options->kernel_path, L"kernel.bin");
    options->kernel_args[0] = 0;
    options->has_config = 0;
	options->exit_uefi = 0; // default to not exiting UEFI
}

/* Exit UEFI Boot Services and transition to Runtime Services */
static EFI_STATUS ExitUefiBootServices(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable)
{
    EFI_STATUS Status;
    EFI_MEMORY_DESCRIPTOR *EfiMemoryMap = NULL;
    UINTN EfiMemoryMapSize = 0;
    UINTN EfiMapKey = 0;
    UINTN EfiDescriptorSize = 0;
    UINT32 EfiDescriptorVersion = 0;
    int retry_count = 0;
    const int max_retries = 3;

    // First call to get the size (buffer should be NULL)
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\tGetting initial memory map size...\r\n");
    Status = SystemTable->BootServices->GetMemoryMap(
        &EfiMemoryMapSize,
        NULL,  // Always NULL for first call
        &EfiMapKey,
        &EfiDescriptorSize,
        &EfiDescriptorVersion
    );

    if (Status != EFI_BUFFER_TOO_SMALL) {
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\tUnexpected status from first GetMemoryMap: ");
        print_status(SystemTable, L"", Status);
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\t (expected EFI_BUFFER_TOO_SMALL)\r\n");
        return Status;
    }

    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\tInitial size: ");
    print_uint64(SystemTable, L"", EfiMemoryMapSize);
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L" bytes\r\n");

    // Add extra space for potential growth during allocation
    EfiMemoryMapSize += 4 * EfiDescriptorSize;

    // Retry loop for getting memory map and exiting boot services
    do {
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\tAllocating buffer for ");
        print_uint64(SystemTable, L"", EfiMemoryMapSize);
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L" bytes (attempt ");
        print_uint64(SystemTable, L"", retry_count + 1);
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L")\r\n");

        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\tAbout to call AllocatePool...\r\n");

        // Allocate buffer for the memory map
        Status = SystemTable->BootServices->AllocatePool(
            0,  // PoolType (0 = EfiLoaderData)
            EfiMemoryMapSize,
            (void **)&EfiMemoryMap
        );

        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\tAllocatePool returned: ");
        print_status(SystemTable, L"", Status);
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n");

        if (Status != EFI_SUCCESS) {
            SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\tAllocatePool failed: ");
            print_status(SystemTable, L"", Status);
            SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n");
            return Status;
        }

        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\tAllocated buffer at: ");
        print_uint64(SystemTable, L"", (uint64_t)EfiMemoryMap);
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n");

        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\tAbout to call GetMemoryMap...\r\n");

        // Try to get the memory map
        Status = SystemTable->BootServices->GetMemoryMap(
            &EfiMemoryMapSize,
            EfiMemoryMap,
            &EfiMapKey,
            &EfiDescriptorSize,
            &EfiDescriptorVersion
        );

        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\tGetMemoryMap returned: ");
        print_status(SystemTable, L"", Status);
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n");

        if (Status == EFI_SUCCESS) {
            // SUCCESS! Immediately call ExitBootServices before any other UEFI calls
            SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\tAbout to call ExitBootServices with MapKey: ");
            print_uint64(SystemTable, L"", EfiMapKey);
            SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n");

            Status = SystemTable->BootServices->ExitBootServices(ImageHandle, EfiMapKey);

            SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\tExitBootServices returned: ");
            print_status(SystemTable, L"", Status);
            SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n");

            if (Status == EFI_SUCCESS) {
                // Boot services disabled - return success
                return EFI_SUCCESS;
            } else if (Status == EFI_INVALID_PARAMETER || Status == EFI_NOT_FOUND) {
                // Memory map changed between GetMemoryMap and ExitBootServices, retry
                SystemTable->ConOut->OutputString(SystemTable->ConOut, L"ExitBootServices returned retryable failure: ");
                print_status(SystemTable, L"", Status);
                SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\nRetrying ExitBootServices sequence...\r\n");
                SystemTable->BootServices->FreePool(EfiMemoryMap);
                Status = EFI_BUFFER_TOO_SMALL; // force loop continuation
            } else {
                // Hard failure, report and stop
                SystemTable->ConOut->OutputString(SystemTable->ConOut, L"ExitBootServices failed: ");
                print_status(SystemTable, L"", Status);
                SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n");
                SystemTable->BootServices->FreePool(EfiMemoryMap);
                return Status;
            }
        } else if (Status == EFI_BUFFER_TOO_SMALL) {
            SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Buffer too small, need ");
            print_uint64(SystemTable, L"", EfiMemoryMapSize);
            SystemTable->ConOut->OutputString(SystemTable->ConOut, L" bytes, retrying...\r\n");
            // Free the buffer and try again with the updated size
            SystemTable->BootServices->FreePool(EfiMemoryMap);
            EfiMemoryMap = NULL;
            retry_count++;
        } else {
            SystemTable->ConOut->OutputString(SystemTable->ConOut, L"GetMemoryMap failed: ");
            print_status(SystemTable, L"", Status);
            SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n");
            SystemTable->BootServices->FreePool(EfiMemoryMap);
            return Status;
        }
    } while (Status == EFI_BUFFER_TOO_SMALL && retry_count < max_retries);

    // If we get here, all retries failed
    if (EfiMemoryMap) {
        SystemTable->BootServices->FreePool(EfiMemoryMap);
    }
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Failed to get memory map after ");
    print_uint64(SystemTable, L"", max_retries);
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L" retries\r\n");
    return Status;
}


// Convert EFI memory map to kernel-friendly format
static MemoryMapEntry* convert_efi_memory_map(EFI_SYSTEM_TABLE *SystemTable, EFI_MEMORY_DESCRIPTOR *efi_map, UINTN map_size, UINTN descriptor_size, UINTN *entry_count_out)
{
    UINTN efi_entry_count = map_size / descriptor_size;
    UINTN kernel_entry_count = 0;
    
    // Count how many entries we need (skip zero-length entries)
    for (UINTN i = 0; i < efi_entry_count; i++) {
        EFI_MEMORY_DESCRIPTOR *desc = (EFI_MEMORY_DESCRIPTOR *)((uint8_t *)efi_map + i * descriptor_size);
        if (desc->NumberOfPages > 0) {
            kernel_entry_count++;
        }
    }
    
    // Allocate memory for kernel memory map (runtime services data so it survives ExitBootServices)
    MemoryMapEntry *kernel_map;
    EFI_STATUS status = SystemTable->BootServices->AllocatePool(
        2,  // EFI_RUNTIME_SERVICES_DATA
        kernel_entry_count * sizeof(MemoryMapEntry),
        (void **)&kernel_map
    );
    
    if (status != EFI_SUCCESS) {
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Failed to allocate kernel memory map\r\n");
        return NULL;
    }
    
    // Convert EFI descriptors to kernel format
    UINTN kernel_index = 0;
    for (UINTN i = 0; i < efi_entry_count; i++) {
        EFI_MEMORY_DESCRIPTOR *desc = (EFI_MEMORY_DESCRIPTOR *)((uint8_t *)efi_map + i * descriptor_size);
        
        if (desc->NumberOfPages == 0) {
            continue;  // Skip zero-length entries
        }
        
        // Convert EFI memory type to kernel memory type
        uint32_t kernel_type;
        switch (desc->Type) {
            case EfiConventionalMemory:
                kernel_type = 1;  // Free memory
                break;
            case EfiBootServicesCode:
            case EfiBootServicesData:
            case EfiRuntimeServicesCode:
            case EfiRuntimeServicesData:
                kernel_type = 2;  // Reserved (UEFI areas)
                break;
            case EfiACPIReclaimMemory:
                kernel_type = 3;  // ACPI reclaimable
                break;
            case EfiACPIMemoryNVS:
                kernel_type = 4;  // ACPI NVS
                break;
            case EfiMemoryMappedIO:
            case EfiMemoryMappedIOPortSpace:
            case EfiPalCode:
                kernel_type = 5;  // MMIO
                break;
            default:
                kernel_type = 2;  // Reserved
                break;
        }
        
        kernel_map[kernel_index].base_addr = desc->PhysicalStart;
        kernel_map[kernel_index].length = desc->NumberOfPages * 4096;  // Convert pages to bytes
        kernel_map[kernel_index].type = kernel_type;
        kernel_map[kernel_index].reserved = 0;
        
        kernel_index++;
    }
    
    *entry_count_out = kernel_entry_count;
    return kernel_map;
}

// Get memory map for kernel (now properly implemented)
static MemoryMapEntry* get_memory_map_for_kernel(EFI_SYSTEM_TABLE *SystemTable, UINTN *entry_count_out)
{
    EFI_STATUS Status;
    EFI_MEMORY_DESCRIPTOR *EfiMemoryMap = NULL;
    UINTN EfiMemoryMapSize = 0;
    UINTN EfiMapKey = 0;
    UINTN EfiDescriptorSize = 0;
    UINT32 EfiDescriptorVersion = 0;
    int retry_count = 0;
    const int max_retries = 3;

    // First call to get the size
    Status = SystemTable->BootServices->GetMemoryMap(
        &EfiMemoryMapSize,
        EfiMemoryMap,
        &EfiMapKey,
        &EfiDescriptorSize,
        &EfiDescriptorVersion
    );

    if (Status != EFI_BUFFER_TOO_SMALL) {
        return NULL;
    }

    // Add extra space for potential growth during allocation
    EfiMemoryMapSize += 2 * EfiDescriptorSize;

    // Retry loop for getting memory map
    do {
        // Allocate buffer for the memory map
        Status = SystemTable->BootServices->AllocatePool(
            0,  // PoolType (0 = EfiLoaderData)
            EfiMemoryMapSize,
            (void **)&EfiMemoryMap
        );
        if (Status != EFI_SUCCESS) {
            return NULL;
        }

        // Try to get the memory map
        Status = SystemTable->BootServices->GetMemoryMap(
            &EfiMemoryMapSize,
            EfiMemoryMap,
            &EfiMapKey,
            &EfiDescriptorSize,
            &EfiDescriptorVersion
        );

        if (Status == EFI_BUFFER_TOO_SMALL) {
            // Free the buffer and try again with the updated size
            SystemTable->BootServices->FreePool(EfiMemoryMap);
            EfiMemoryMap = NULL;
            retry_count++;
        } else if (Status != EFI_SUCCESS) {
            SystemTable->BootServices->FreePool(EfiMemoryMap);
            return NULL;
        }
    } while (Status == EFI_BUFFER_TOO_SMALL && retry_count < max_retries);

    if (Status != EFI_SUCCESS) {
        return NULL;
    }

    // Convert to kernel format
    MemoryMapEntry *kernel_map = convert_efi_memory_map(SystemTable, EfiMemoryMap, EfiMemoryMapSize, EfiDescriptorSize, entry_count_out);
    
    // Free the EFI memory map
    SystemTable->BootServices->FreePool(EfiMemoryMap);
    
    return kernel_map;
}

// Stub: Get memory map for kernel (now implemented!)
static MemoryMapEntry* get_memory_map_stub(EFI_SYSTEM_TABLE *SystemTable, UINTN *entry_count_out)
{
    return get_memory_map_for_kernel(SystemTable, entry_count_out);
}

// Stub: Setup graphics/framebuffer
// Returns NULL - not implemented
static FramebufferInfo* setup_graphics_stub(EFI_SYSTEM_TABLE *SystemTable)
{
    // TODO: Implement graphics setup
    // This would typically:
    // 1. Locate GOP (Graphics Output Protocol)
    // 2. Query available modes
    // 3. Set preferred mode
    // 4. Return framebuffer info
    (void)SystemTable; // Suppress unused parameter warning
    return NULL;
}

// Stub: Find ACPI tables
// Returns NULL - not implemented
static ACPI_RSDP* find_acpi_tables_stub(EFI_SYSTEM_TABLE *SystemTable)
{
    // TODO: Implement ACPI table discovery
    // This would typically:
    // 1. Search configuration table for ACPI GUIDs
    // 2. Locate RSDP (Root System Description Pointer)
    // 3. Validate checksum
    // 4. Return RSDP pointer
    (void)SystemTable; // Suppress unused parameter warning
    return NULL;
}

// Check for config.cfg in multiple locations
static void load_config(
    EFI_SYSTEM_TABLE *SystemTable,
    EFI_FILE_HANDLE Root,
    EFI_LOADED_IMAGE_PROTOCOL *LoadedImage,
    BootOptions *options
)
{
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\nSearching for config.cfg...\r\n");
    
    // Try root of EFI partition first: \config.cfg
    if (try_load_config(SystemTable, Root, L"config.cfg", options) == EFI_SUCCESS) {
        return;
    }
    
    // Try common locations
    // \EFI\BOOT\config.cfg
    if (try_load_config(SystemTable, Root, L"EFI\\BOOT\\config.cfg", options) == EFI_SUCCESS) {
        return;
    }
    
    // \EFI\config.cfg
    if (try_load_config(SystemTable, Root, L"EFI\\config.cfg", options) == EFI_SUCCESS) {
        return;
    }
    
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"No config.cfg found, using defaults.\r\n\r\n");
}

static EFI_STATUS load_kernel_file(
    EFI_SYSTEM_TABLE *SystemTable,
    EFI_FILE_HANDLE Root,
    BootOptions *options,
    uint64_t load_addr,
    uint64_t *loaded_size
)
{
    EFI_STATUS status;
    EFI_FILE_HANDLE KernelFile;
    uint8_t *dst = (uint8_t*)(UINTN)load_addr;
    uint64_t total = 0;

    *loaded_size = 0;

    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Loading kernel: ");
    SystemTable->ConOut->OutputString(SystemTable->ConOut, options->kernel_path);
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n");

    status = Root->Open(
        Root,
        &KernelFile,
        options->kernel_path,
        EFI_FILE_MODE_READ,
        0
    );

    if (status != EFI_SUCCESS) {
        return status;
    }

    while (1) {
        UINTN chunk = KERNEL_CHUNK_SIZE;

        if (total + chunk > KERNEL_MAX_SIZE) {
            chunk = (UINTN)(KERNEL_MAX_SIZE - total);
        }

        if (chunk == 0) {
            break;
        }

        status = KernelFile->Read(KernelFile, &chunk, dst + total);
        if (status != EFI_SUCCESS) {
            return status;
        }

        if (chunk == 0) {
            break;
        }

        total += chunk;
    }

    *loaded_size = total;
    return EFI_SUCCESS;
}

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable)
{
    EFI_STATUS status;
    static BootOptions options;
    static BootInfo boot_info;

    SystemTable->ConOut->OutputString(
        SystemTable->ConOut,
        L"=== NABL Bootloader Version " WIDEN(NABL_VERSION) L" ===\r\n\r\n"
    );

    // Disable UEFI watchdog timer to prevent reboot after ~5 minutes
    SystemTable->BootServices->SetWatchdogTimer(0, 0, 0, NULL);

    // Initialize boot options with defaults
    init_boot_options(&options);

    /* 1. Get Loaded Image Protocol */
    EFI_LOADED_IMAGE_PROTOCOL *LoadedImage;

    status = SystemTable->BootServices->HandleProtocol(
        ImageHandle,
        &gEfiLoadedImageProtocolGuid,
        (void**)&LoadedImage
    );

    if (status != EFI_SUCCESS) {
        print_status(SystemTable, L"HandleProtocol(LoadedImage) failed: ", status);
        goto halt;
    }

    /* 2. Get File System Protocol from boot device */
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *FileSystem;

    status = SystemTable->BootServices->HandleProtocol(
        LoadedImage->DeviceHandle,
        &gEfiSimpleFileSystemProtocolGuid,
        (void**)&FileSystem
    );

    if (status != EFI_SUCCESS) {
        print_status(SystemTable, L"HandleProtocol(FileSystem) failed: ", status);
        goto halt;
    }

    /* 3. Open root volume */
    EFI_FILE_HANDLE Root;
    status = FileSystem->OpenVolume(FileSystem, &Root);

    if (status != EFI_SUCCESS) {
        print_status(SystemTable, L"OpenVolume failed: ", status);
        goto halt;
    }

    /* 4. Load configuration file if it exists */
    load_config(SystemTable, Root, LoadedImage, &options);

	/* 4.2 CHeck for debug*/
	if (options.debug) {
		SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n[NABL DEBUG MODE]\r\n");

		// Print ~ImageBase~ Kernel load addr (critical for GDB)
		print_uint64(SystemTable, L"Kernel load addr: ", KERNEL_LOAD_ADDR);
		// Nah the next one doesnt work with my current efi header.
		//print_uint64(SystemTable, L"ImageBase: ", (uint64_t)LoadedImage->ImageBase);

		// Print efi_main address (helps sanity-check offsets)
		print_uint64(SystemTable, L"efi_main addr: ", (uint64_t)&efi_main);

		//osdevwiki: https://wiki.osdev.org/Debugging_UEFI_applications_with_GDB#Sample_application_using_POSIX_UEFI_library

		// Write image base and marker for GDB
		volatile uint64_t *marker_ptr = (uint64_t *)0x10000;
		volatile uint64_t *image_base_ptr = (uint64_t *)0x10008;
		*image_base_ptr = (uint64_t)LoadedImage->ImageBase;  // Store ImageBase
		*marker_ptr = 0xDEADBEEF;   // Set marker
	}

    SystemTable->ConOut->OutputString(
        SystemTable->ConOut,
        L"Root directory listing:\r\n\r\n"
    );

    /* 5. Read directory entries */
    uint8_t buffer[1024];

    while (1)
    {
        UINTN size = sizeof(buffer);
        EFI_FILE_INFO *info;

        status = Root->Read(Root, &size, buffer);

        if (status != EFI_SUCCESS) {
            print_status(SystemTable, L"Read failed: ", status);
            break;
        }

        if (size == 0)
            break;

        info = (EFI_FILE_INFO*)buffer;
        print_entry_name(SystemTable, info, size);
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\t");
        print_uint64(SystemTable, L"", info->FileSize);
    }

    SystemTable->ConOut->OutputString(SystemTable->ConOut,
        L"======\r\n"
	);

    /* 6. Re-open root so file cursor is reset before opening kernel */
    status = FileSystem->OpenVolume(FileSystem, &Root);
    if (status != EFI_SUCCESS) {
        print_status(SystemTable, L"OpenVolume (reload) failed: ", status);
        goto halt;
    }

    /* 7. Load kernel into memory at 0x100000 */
    uint64_t kernel_size = 0;
    status = load_kernel_file(SystemTable, Root, &options, KERNEL_LOAD_ADDR, &kernel_size);
    if (status != EFI_SUCCESS) {
        print_status(SystemTable, L"Loading kernel failed: ", status);
        goto halt;
    }

    if (kernel_size == 0) {
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Kernel is empty\r\n");
        goto halt;
    }

    print_uint64(SystemTable, L"Kernel load address: ", KERNEL_LOAD_ADDR);
    print_uint64(SystemTable, L"Kernel loaded size: ", kernel_size);

    /* 8. Prepare boot info structure */
    boot_info.loader_magic = 0x4E41424C;  // "NABL"
    boot_info.version = 1;
    
    // Get memory map for kernel
    boot_info.memory_map = get_memory_map_stub(SystemTable, &boot_info.memory_map_count);
    
    // Set command line (will be copied before ExitBootServices if needed)
    boot_info.cmdline = options.kernel_args;
    
    // Framebuffer info (from GOP or video driver)
    boot_info.framebuffer_info = setup_graphics_stub(SystemTable);
    
    // ACPI RSDP
    boot_info.acpi_rsdp = find_acpi_tables_stub(SystemTable);
    
    // UEFI System Table pointer (kernel check after exit)
    boot_info.uefi_system_table = SystemTable;

    /* 9. Display boot information */
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\nBoot Information:\r\n");
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"  Kernel: ");
    SystemTable->ConOut->OutputString(SystemTable->ConOut, options.kernel_path);
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n");
    
    if (options.kernel_args[0] != 0) {
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"  Args: ");
        SystemTable->ConOut->OutputString(SystemTable->ConOut, options.kernel_args);
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\n");
    }

    /* 10. Jump to loaded kernel entry point with boot info */
    
    /* 10.1 Check if exit-uefi is set */
    if (options.exit_uefi) {
		SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\nExiting UEFI Boot Services as requested by config...\r\n");
        // Allocate memory for command line that survives ExitBootServices
        if (options.kernel_args[0] != 0) {
            UINTN cmdline_size = (strlen16(options.kernel_args) + 1) * sizeof(CHAR16);
            
            // Allocate runtime memory that survives ExitBootServices
            CHAR16 *kernel_cmdline;
            status = SystemTable->BootServices->AllocatePool(
                2,  // EFI_RUNTIME_SERVICES_DATA
                cmdline_size,
                (void **)&kernel_cmdline
            );
            if (status == EFI_SUCCESS) {
				SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Allocated memory for kernel command line\r\n");
                memcpy(kernel_cmdline, options.kernel_args, cmdline_size);
                boot_info.cmdline = kernel_cmdline;
            }
            // If allocation fails, keep the original pointer (UEFI will still be active)
        }
        
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Getting memory map and exiting UEFI mode...\r\n");
        
        // Exit UEFI Boot Services
        status = ExitUefiBootServices(ImageHandle, SystemTable);
        if (status != EFI_SUCCESS) {
            print_status(SystemTable, L"ExitBootServices failed: ", status);
            goto halt;
        } else {
			SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Successfully exited UEFI Boot Services\r\n");
		}
        
        // After exiting boot services, clear UEFI system table pointer (no runtime calls)
        boot_info.uefi_system_table = NULL;
    }

	SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\nJumping to kernel...\r\n");
    
    // Jump to kernel with System V ABI calling convention (arg in RDI)
    // We use inline assembly because bootloader uses Windows ABI but kernel expects System V
    __asm__ volatile (
        "movq %0, %%rdi\n\t"   // Load boot_info pointer into RDI (System V first arg)
        "jmp *%1\n\t"          // Jump to kernel entry point
        :
        : "r"(&boot_info), "r"((uint64_t)KERNEL_LOAD_ADDR)
        : "rdi"
    );

    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Kernel returned to bootloader\r\n");

halt:
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\nHalting...\r\n");

    while (1)
        __asm__("hlt");

    return EFI_SUCCESS;
}