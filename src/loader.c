#include "efi.h"

#ifndef NABL_VERSION
#define NABL_VERSION "0.1"
#endif

#define WIDEN2(x) L##x
#define WIDEN(x) WIDEN2(x)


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

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable)
{
    SystemTable->ConOut->OutputString(
        SystemTable->ConOut,
        L"=== NABL Bootloader Version " WIDEN(NABL_VERSION) L" ===\r\n\r\n"
    );

    /* 1. Get Loaded Image Protocol */
    EFI_LOADED_IMAGE_PROTOCOL *LoadedImage;

    SystemTable->BootServices->HandleProtocol(
        ImageHandle,
        &gEfiLoadedImageProtocolGuid,
        (void**)&LoadedImage
    );

    /* 2. Get File System Protocol from boot device */
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *FileSystem;

    SystemTable->BootServices->HandleProtocol(
        LoadedImage->DeviceHandle,
        &gEfiSimpleFileSystemProtocolGuid,
        (void**)&FileSystem
    );

    /* 3. Open root volume */
    EFI_FILE_HANDLE Root;
    FileSystem->OpenVolume(FileSystem, &Root);

    SystemTable->ConOut->OutputString(
        SystemTable->ConOut,
        L"Root directory listing:\r\n\r\n"
    );

    /* 4. Read directory entries */
    uint8_t buffer[1024];

    while (1)
    {
        UINTN size = sizeof(buffer);
        EFI_STATUS status = Root->Read(Root, &size, buffer);

        if (status != EFI_SUCCESS || size == 0)
            break;

        EFI_FILE_INFO *info = (EFI_FILE_INFO*)buffer;

        SystemTable->ConOut->OutputString(
            SystemTable->ConOut,
            info->FileName
        );


		print_uint64(SystemTable, L"\t", info->FileSize);
		SystemTable->ConOut->OutputString(
			SystemTable->ConOut,
			L"\r\n"
        );
    }

    while (1)
        __asm__("hlt");

    return EFI_SUCCESS;
}