#include "efi.h"

#ifndef NABL_VERSION
#define NABL_VERSION "0.1"
#endif

#define WIDEN2(x) L##x
#define WIDEN(x) WIDEN2(x)

#define KERNEL_LOAD_ADDR 0x100000
#define KERNEL_CHUNK_SIZE 4096
#define KERNEL_MAX_SIZE (16 * 1024 * 1024)


// Minimal memcpy implementation
void *memcpy(void *dest, const void *src, unsigned long n)
{
    unsigned char *d = (unsigned char*)dest;
    const unsigned char *s = (const unsigned char*)src;
    for (unsigned long i = 0; i < n; i++)
        d[i] = s[i];
    return dest;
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

static EFI_STATUS load_kernel_file(
    EFI_SYSTEM_TABLE *SystemTable,
    EFI_FILE_HANDLE Root,
    uint64_t load_addr,
    uint64_t *loaded_size
)
{
    EFI_STATUS status;
    EFI_FILE_HANDLE KernelFile;
    CHAR16 kernel_path[] = L"kernel.bin";
    uint8_t *dst = (uint8_t*)(UINTN)load_addr;
    uint64_t total = 0;

    *loaded_size = 0;

    status = Root->Open(
        Root,
        &KernelFile,
        kernel_path,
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

    SystemTable->ConOut->OutputString(
        SystemTable->ConOut,
        L"=== NABL Bootloader Version " WIDEN(NABL_VERSION) L" ===\r\n\r\n"
    );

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

    SystemTable->ConOut->OutputString(
        SystemTable->ConOut,
        L"Root directory listing:\r\n\r\n"
    );

    /* 4. Read directory entries */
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

    /* 5. Re-open root so file cursor is reset before opening kernel.bin */
    status = FileSystem->OpenVolume(FileSystem, &Root);
    if (status != EFI_SUCCESS) {
        print_status(SystemTable, L"OpenVolume (reload) failed: ", status);
        goto halt;
    }

    /* 6. Load kernel.bin into memory at 0x100000 */
    uint64_t kernel_size = 0;
    status = load_kernel_file(SystemTable, Root, KERNEL_LOAD_ADDR, &kernel_size);
    if (status != EFI_SUCCESS) {
        print_status(SystemTable, L"Loading kernel.bin failed: ", status);
        goto halt;
    }

    if (kernel_size == 0) {
        SystemTable->ConOut->OutputString(SystemTable->ConOut, L"kernel.bin is empty\r\n");
        goto halt;
    }

    print_uint64(SystemTable, L"Kernel load address: ", KERNEL_LOAD_ADDR);
    print_uint64(SystemTable, L"Kernel loaded size: ", kernel_size);

    /* 7. Jump to loaded kernel entry point */
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Jumping to kernel...\r\n");
    void (*kernel_entry)(void) = (void (*)(void))(UINTN)KERNEL_LOAD_ADDR;
    kernel_entry();

    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Kernel returned to bootloader\r\n");

halt:
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"\r\nHalting...\r\n");

    while (1)
        __asm__("hlt");

    return EFI_SUCCESS;
}