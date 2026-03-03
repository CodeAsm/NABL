#ifndef _EFI_H_
#define _EFI_H_

typedef unsigned long long  uint64_t;
typedef unsigned int        uint32_t;
typedef unsigned short      uint16_t;
typedef unsigned char       uint8_t;
typedef long long           int64_t;

typedef uint16_t CHAR16;
typedef uint64_t UINTN;

typedef void* EFI_HANDLE;
typedef uint64_t EFI_STATUS;

#define EFI_SUCCESS 0
#define EFI_FILE_MODE_READ 0x0000000000000001ULL

/* ========================================================= */
/* GUID                                                      */
/* ========================================================= */

typedef struct {
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t  Data4[8];
} EFI_GUID;

/* ========================================================= */
/* Forward declarations                                      */
/* ========================================================= */

struct _EFI_SYSTEM_TABLE;
struct _EFI_BOOT_SERVICES;
struct _SIMPLE_TEXT_OUTPUT_INTERFACE;
struct EFI_FILE_PROTOCOL;

typedef struct _EFI_SYSTEM_TABLE EFI_SYSTEM_TABLE;
typedef struct _EFI_BOOT_SERVICES EFI_BOOT_SERVICES;
typedef struct _SIMPLE_TEXT_OUTPUT_INTERFACE SIMPLE_TEXT_OUTPUT_INTERFACE;
typedef struct EFI_FILE_PROTOCOL EFI_FILE_PROTOCOL;
typedef EFI_FILE_PROTOCOL* EFI_FILE_HANDLE;

/* ========================================================= */
/* Simple Text Output                                        */
/* ========================================================= */

typedef EFI_STATUS (*EFI_TEXT_STRING)(
    SIMPLE_TEXT_OUTPUT_INTERFACE *This,
    CHAR16 *String
);

struct _SIMPLE_TEXT_OUTPUT_INTERFACE {
    void *Reset;
    EFI_TEXT_STRING OutputString;
};

/* ========================================================= */
/* Boot Services                                             */
/* ========================================================= */

typedef EFI_STATUS (*EFI_HANDLE_PROTOCOL)(
    EFI_HANDLE Handle,
    EFI_GUID *Protocol,
    void **Interface
);

struct _EFI_BOOT_SERVICES {
    char _pad1[0x98];               // skip unused services
    EFI_HANDLE_PROTOCOL HandleProtocol;
};

/* ========================================================= */
/* System Table                                              */
/* ========================================================= */

struct _EFI_SYSTEM_TABLE {
    char _pad1[0x40];
    SIMPLE_TEXT_OUTPUT_INTERFACE *ConOut;
    char _pad2[0x18];
    EFI_BOOT_SERVICES *BootServices;
};

/* ========================================================= */
/* Loaded Image Protocol                                     */
/* ========================================================= */

typedef struct {
    uint32_t Revision;
    EFI_HANDLE ParentHandle;
    EFI_SYSTEM_TABLE *SystemTable;
    EFI_HANDLE DeviceHandle;
} EFI_LOADED_IMAGE_PROTOCOL;

/* ========================================================= */
/* Simple File System                                        */
/* ========================================================= */

typedef EFI_STATUS (*EFI_OPEN_VOLUME)(
    void *This,
    EFI_FILE_HANDLE *Root
);

typedef struct {
    uint64_t Revision;
    EFI_OPEN_VOLUME OpenVolume;
} EFI_SIMPLE_FILE_SYSTEM_PROTOCOL;

/* ========================================================= */
/* File Protocol                                             */
/* ========================================================= */

typedef EFI_STATUS (*EFI_FILE_READ)(
    EFI_FILE_HANDLE This,
    UINTN *BufferSize,
    void *Buffer
);

typedef EFI_STATUS (*EFI_FILE_OPEN)(
    EFI_FILE_HANDLE This,
    EFI_FILE_HANDLE *NewHandle,
    CHAR16 *FileName,
    uint64_t OpenMode,
    uint64_t Attributes
);

struct EFI_FILE_PROTOCOL {
    uint64_t Revision;
    EFI_FILE_OPEN Open;
    void *Close;
    void *Delete;
    EFI_FILE_READ Read;
};

/* ========================================================= */
/* EFI_FILE_INFO structure                                   */
/* ========================================================= */

typedef struct {
    uint16_t Year;
    uint8_t Month;
    uint8_t Day;
    uint8_t Hour;
    uint8_t Minute;
    uint8_t Second;
    uint8_t Pad1;
    uint32_t Nanosecond;
    uint16_t TimeZone;
    uint8_t Daylight;
    uint8_t Pad2;
} EFI_TIME;

typedef struct {
    uint64_t Size;
    uint64_t FileSize;
    uint64_t PhysicalSize;
    EFI_TIME CreateTime;
    EFI_TIME LastAccessTime;
    EFI_TIME ModificationTime;
    uint64_t Attribute;
    CHAR16   FileName[1];
} EFI_FILE_INFO;

/* ========================================================= */
/* GUID instances                                            */
/* ========================================================= */

static EFI_GUID gEfiLoadedImageProtocolGuid =
    {0x5B1B31A1,0x9562,0x11D2,{0x8E,0x3F,0x00,0xA0,0xC9,0x69,0x72,0x3B}};

static EFI_GUID gEfiSimpleFileSystemProtocolGuid =
    {0x964E5B22,0x6459,0x11D2,{0x8E,0x39,0x00,0xA0,0xC9,0x69,0x72,0x3B}};

#endif