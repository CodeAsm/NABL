#include "efi.h"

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

// Boot options structure - holds global configuration
typedef struct {
    CHAR16 kernel_path[256];
    CHAR16 kernel_args[MAX_KERNEL_ARGS];
    int has_config;
} BootOptions;

// Boot information to pass to kernel
typedef struct {
    uint64_t loader_magic;      // Magic value: 0x4E41424C ("NABL")
    uint64_t version;           // Boot protocol version
    CHAR16 *cmdline;            // Kernel command line arguments
    EFI_SYSTEM_TABLE *system_table; // UEFI System Table
    void *memory_map;           // Memory map (future)
    void *framebuffer_info;     // Framebuffer info (future)
    void *acpi_table;           // ACPI RSDP (future)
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

// Compare wide strings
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
    boot_info.cmdline = options.kernel_args;
    boot_info.system_table = SystemTable;
    boot_info.memory_map = 0;      // TODO: Get memory map
    boot_info.framebuffer_info = 0; // TODO: Setup graphics
    boot_info.acpi_table = 0;      // TODO: Find ACPI tables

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