#include "efi.h"

#define KERNEL_LOAD_ADDR 0x100000

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable)
{
    (void)ImageHandle;
    
    // Clear screen and print message
    SystemTable->ConOut->Reset(SystemTable->ConOut, 0);
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"NABL Bootloader Starting...\r\n");
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Kernel load address: 0x100000\r\n");
    SystemTable->ConOut->OutputString(SystemTable->ConOut, L"Halting...\r\n");
    
    // Infinite loop
    while(1) {
        __asm__("hlt");
    }
    
    return EFI_SUCCESS;
}