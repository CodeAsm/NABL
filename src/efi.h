#ifndef _EFI_H_
#define _EFI_H_

typedef unsigned long long  uint64_t;
typedef unsigned int        uint32_t;
typedef unsigned short      uint16_t;
typedef unsigned char       uint8_t;
typedef int                 int32_t;
typedef long long           int64_t;
typedef short               int16_t;
typedef signed char         int8_t;

typedef uint16_t CHAR16;
typedef uint64_t UINTN;
typedef int64_t INTN;

typedef void *              EFI_HANDLE;
typedef uint64_t            EFI_STATUS;

#define EFI_SUCCESS 0

// Simple Text Output Protocol
typedef struct _SIMPLE_TEXT_OUTPUT_INTERFACE SIMPLE_TEXT_OUTPUT_INTERFACE;

typedef EFI_STATUS (*EFI_TEXT_STRING)(
    SIMPLE_TEXT_OUTPUT_INTERFACE *This,
    CHAR16 *String
);

typedef EFI_STATUS (*EFI_TEXT_RESET)(
    SIMPLE_TEXT_OUTPUT_INTERFACE *This,
    uint8_t ExtendedVerification
);

typedef struct _SIMPLE_TEXT_OUTPUT_INTERFACE {
    EFI_TEXT_RESET Reset;
    EFI_TEXT_STRING OutputString;
    void *TestString;
    void *QueryMode;
    void *SetMode;
    void *SetAttribute;
    void *ClearScreen;
    void *SetCursorPosition;
    void *EnableCursor;
    void *Mode;
} SIMPLE_TEXT_OUTPUT_INTERFACE;

typedef struct {
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t  Data4[8];
} EFI_GUID;

typedef struct {
    uint64_t Signature;
    uint32_t Revision;
    uint32_t HeaderSize;
    uint32_t CRC32;
    uint32_t Reserved;
} EFI_TABLE_HEADER;

typedef struct {
    EFI_TABLE_HEADER Hdr;
    CHAR16 *FirmwareVendor;
    uint32_t FirmwareRevision;
    EFI_HANDLE ConsoleInHandle;
    void *ConIn;
    EFI_HANDLE ConsoleOutHandle;
    SIMPLE_TEXT_OUTPUT_INTERFACE *ConOut;
    EFI_HANDLE StandardErrorHandle;
    SIMPLE_TEXT_OUTPUT_INTERFACE *StdErr;
    void *RuntimeServices;
    void *BootServices;
} EFI_SYSTEM_TABLE;

#endif /* _EFI_H_ */
