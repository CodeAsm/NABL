#ifndef _EFI_H_
#define _EFI_H_

typedef unsigned long long  uint64_t;
typedef unsigned int        uint32_t;
typedef unsigned short      uint16_t;
typedef unsigned char       uint8_t;
typedef long long           int64_t;

typedef uint64_t UINT64;
typedef uint32_t UINT32;
typedef uint16_t UINT16;
typedef uint8_t  UINT8;

typedef uint16_t CHAR16;
typedef uint64_t UINTN;

typedef void* EFI_HANDLE;
typedef uint64_t EFI_STATUS;

/* ========================================================= */
/* Table Header                                              */
/* ========================================================= */

typedef struct {
    uint64_t Signature;
    uint32_t Revision;
    uint32_t HeaderSize;
    uint32_t CRC32;
    uint32_t Reserved;
} EFI_TABLE_HEADER;

/* EFI Status Codes */
#define EFI_SUCCESS                 0
#define EFI_INVALID_PARAMETER       ((EFI_STATUS)0x8000000000000002)
#define EFI_BUFFER_TOO_SMALL        ((EFI_STATUS)0x8000000000000005)
#define EFI_NOT_FOUND               ((EFI_STATUS)0x800000000000000E)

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
/* Memory Descriptors                                        */
/* ========================================================= */

typedef uint64_t EFI_PHYSICAL_ADDRESS;
typedef uint64_t EFI_VIRTUAL_ADDRESS;

#define EFI_ALLOCATE_ANY_PAGES     0
#define EFI_ALLOCATE_MAX_ADDRESS    1
#define EFI_ALLOCATE_ADDRESS        2

typedef enum {
	EfiReservedMemoryType,
	EfiLoaderCode,
	EfiLoaderData,
	EfiBootServicesCode,
	EfiBootServicesData,
	EfiRuntimeServicesCode,
	EfiRuntimeServicesData,
	EfiConventionalMemory,
	EfiUnusableMemory,
	EfiACPIReclaimMemory,
	EfiACPIMemoryNVS,
	EfiMemoryMappedIO,
	EfiMemoryMappedIOPortSpace,
	EfiPalCode,
	EfiPersistentMemory,
	EfiMaxMemoryType
} EFI_MEMORY_TYPE;

typedef struct {
	uint32_t Type;
	uint32_t Pad;
	EFI_PHYSICAL_ADDRESS PhysicalStart;
	EFI_VIRTUAL_ADDRESS VirtualStart;
	uint64_t NumberOfPages;
	uint64_t Attribute;
} EFI_MEMORY_DESCRIPTOR;

#define NEXT_MEMORY_DESCRIPTOR(Ptr, Size) \
	((EFI_MEMORY_DESCRIPTOR *)(((uint8_t *)(Ptr)) + (Size)))


/* ========================================================= */
/* Boot Services                                             */
/* ========================================================= */

typedef void* EFI_TPL;
typedef void* EFI_EVENT;
typedef void* EFI_DEVICE_PATH_PROTOCOL;

typedef EFI_STATUS (*EFI_RAISE_TPL)(EFI_TPL NewTpl);
typedef EFI_STATUS (*EFI_RESTORE_TPL)(EFI_TPL OldTpl);

typedef EFI_STATUS (*EFI_ALLOCATE_PAGES)(
    uint32_t Type,
    EFI_MEMORY_TYPE MemoryType,
    UINTN Pages,
    EFI_PHYSICAL_ADDRESS *Memory
);

typedef EFI_STATUS (*EFI_FREE_PAGES)(
    EFI_PHYSICAL_ADDRESS Memory,
    UINTN Pages
);

typedef EFI_STATUS (*EFI_CREATE_EVENT)(
    uint32_t Type,
    EFI_TPL NotifyTpl,
    void *NotifyFunction,
    void *NotifyContext,
    EFI_EVENT *Event
);

typedef EFI_STATUS (*EFI_SET_TIMER)(
    EFI_EVENT Event,
    uint32_t Type,
    uint64_t TriggerTime
);

typedef EFI_STATUS (*EFI_WAIT_FOR_EVENT)(
    UINTN NumberOfEvents,
    EFI_EVENT *Event,
    UINTN *Index
);

typedef EFI_STATUS (*EFI_SIGNAL_EVENT)(EFI_EVENT Event);
typedef EFI_STATUS (*EFI_CLOSE_EVENT)(EFI_EVENT Event);
typedef EFI_STATUS (*EFI_CHECK_EVENT)(EFI_EVENT Event);

typedef EFI_STATUS (*EFI_INSTALL_PROTOCOL_INTERFACE)(
    EFI_HANDLE *Handle,
    EFI_GUID *Protocol,
    uint32_t InterfaceType,
    void *Interface
);

typedef EFI_STATUS (*EFI_REINSTALL_PROTOCOL_INTERFACE)(
    EFI_HANDLE Handle,
    EFI_GUID *Protocol,
    void *OldInterface,
    void *NewInterface
);

typedef EFI_STATUS (*EFI_UNINSTALL_PROTOCOL_INTERFACE)(
    EFI_HANDLE Handle,
    EFI_GUID *Protocol,
    void *Interface
);

typedef EFI_STATUS (*EFI_REGISTER_PROTOCOL_NOTIFY)(
    EFI_GUID *Protocol,
    EFI_EVENT Event,
    void **Registration
);

typedef EFI_STATUS (*EFI_LOCATE_HANDLE)(
    uint32_t SearchType,
    EFI_GUID *Protocol,
    void *SearchKey,
    UINTN *BufferSize,
    EFI_HANDLE *Buffer
);

typedef EFI_STATUS (*EFI_LOCATE_DEVICE_PATH)(
    EFI_GUID *Protocol,
    EFI_DEVICE_PATH_PROTOCOL **DevicePath,
    EFI_HANDLE *Device
);

typedef EFI_STATUS (*EFI_INSTALL_CONFIGURATION_TABLE)(
    EFI_GUID *Guid,
    void *Table
);

typedef EFI_STATUS (*EFI_IMAGE_LOAD)(
    uint8_t BootPolicy,
    EFI_HANDLE ParentImageHandle,
    EFI_DEVICE_PATH_PROTOCOL *DevicePath,
    void *SourceBuffer,
    UINTN SourceSize,
    EFI_HANDLE *ImageHandle
);

typedef EFI_STATUS (*EFI_IMAGE_START)(
    EFI_HANDLE ImageHandle,
    UINTN *ExitDataSize,
    CHAR16 **ExitData
);

typedef EFI_STATUS (*EFI_EXIT)(
    EFI_HANDLE ImageHandle,
    EFI_STATUS ExitStatus,
    UINTN ExitDataSize,
    CHAR16 *ExitData
);

typedef EFI_STATUS (*EFI_IMAGE_UNLOAD)(EFI_HANDLE ImageHandle);

typedef EFI_STATUS (*EFI_GET_NEXT_MONOTONIC_COUNT)(uint64_t *Count);
typedef EFI_STATUS (*EFI_STALL)(UINTN Microseconds);

typedef EFI_STATUS (*EFI_CONNECT_CONTROLLER)(
    EFI_HANDLE ControllerHandle,
    EFI_HANDLE *DriverImageHandle,
    EFI_DEVICE_PATH_PROTOCOL *RemainingDevicePath,
    uint8_t Recursive
);

typedef EFI_STATUS (*EFI_DISCONNECT_CONTROLLER)(
    EFI_HANDLE ControllerHandle,
    EFI_HANDLE DriverImageHandle,
    EFI_HANDLE ChildHandle
);

typedef EFI_STATUS (*EFI_OPEN_PROTOCOL)(
    EFI_HANDLE Handle,
    EFI_GUID *Protocol,
    void **Interface,
    EFI_HANDLE AgentHandle,
    EFI_HANDLE ControllerHandle,
    uint32_t Attributes
);

typedef EFI_STATUS (*EFI_CLOSE_PROTOCOL)(
    EFI_HANDLE Handle,
    EFI_GUID *Protocol,
    EFI_HANDLE AgentHandle,
    EFI_HANDLE ControllerHandle
);

typedef EFI_STATUS (*EFI_OPEN_PROTOCOL_INFORMATION)(
    EFI_HANDLE Handle,
    EFI_GUID *Protocol,
    void **EntryBuffer,
    UINTN *EntryCount
);

typedef EFI_STATUS (*EFI_PROTOCOLS_PER_HANDLE)(
    EFI_HANDLE Handle,
    EFI_GUID ***ProtocolBuffer,
    UINTN *ProtocolBufferCount
);

typedef EFI_STATUS (*EFI_LOCATE_HANDLE_BUFFER)(
    uint32_t SearchType,
    EFI_GUID *Protocol,
    void *SearchKey,
    UINTN *NoHandles,
    EFI_HANDLE **Buffer
);

typedef EFI_STATUS (*EFI_LOCATE_PROTOCOL)(
    EFI_GUID *Protocol,
    void *Registration,
    void **Interface
);

typedef EFI_STATUS (*EFI_INSTALL_MULTIPLE_PROTOCOL_INTERFACES)(
    EFI_HANDLE *Handle,
    ...
);

typedef EFI_STATUS (*EFI_UNINSTALL_MULTIPLE_PROTOCOL_INTERFACES)(
    EFI_HANDLE Handle,
    ...
);

typedef EFI_STATUS (*EFI_CALCULATE_CRC32)(
    void *Data,
    UINTN DataSize,
    uint32_t *Crc32
);

typedef EFI_STATUS (*EFI_COPY_MEM)(
    void *Destination,
    void *Source,
    UINTN Length
);

typedef EFI_STATUS (*EFI_SET_MEM)(
    void *Buffer,
    UINTN Size,
    uint8_t Value
);

typedef EFI_STATUS (*EFI_CREATE_EVENT_EX)(
    uint32_t Type,
    EFI_TPL NotifyTpl,
    void *NotifyFunction,
    void *NotifyContext,
    EFI_GUID *EventGroup,
    EFI_EVENT *Event
);

typedef EFI_STATUS (*EFI_SET_WATCHDOG_TIMER)(
    UINTN Timeout,
    uint64_t WatchdogCode,
    UINTN DataSize,
    CHAR16 *WatchdogData
);

typedef EFI_STATUS (*EFI_HANDLE_PROTOCOL)(
    EFI_HANDLE Handle,
    EFI_GUID *Protocol,
    void **Interface
);

typedef EFI_STATUS (*EFI_EXIT_BOOT_SERVICES)(
	EFI_HANDLE ImageHandle,
	UINTN MapKey
);

typedef EFI_STATUS (*EFI_GET_MEMORY_MAP)(
	UINTN *MemoryMapSize,
	void *MemoryMap,
	UINTN *MapKey,
	UINTN *DescriptorSize,
	UINT32 *DescriptorVersion
);

typedef EFI_STATUS (*EFI_ALLOCATE_POOL)(
	uint32_t PoolType,
	UINTN Size,
	void **Buffer
);

typedef EFI_STATUS (*EFI_FREE_POOL)(
	void *Buffer
);

struct _EFI_BOOT_SERVICES {

  ///
  /// The table header for the EFI Boot Services Table.
  ///
  EFI_TABLE_HEADER                              Hdr;
 
  //
  // Task Priority Services
  //
  EFI_RAISE_TPL                                 RaiseTPL;
  EFI_RESTORE_TPL                               RestoreTPL;
 
  //
  // Memory Services
  //
  EFI_ALLOCATE_PAGES                            AllocatePages;
  EFI_FREE_PAGES                                FreePages;
  EFI_GET_MEMORY_MAP                            GetMemoryMap;
  EFI_ALLOCATE_POOL                             AllocatePool;
  EFI_FREE_POOL                                 FreePool;
 
  //
  // Event & Timer Services
  //
  EFI_CREATE_EVENT                              CreateEvent;
  EFI_SET_TIMER                                 SetTimer;
  EFI_WAIT_FOR_EVENT                            WaitForEvent;
  EFI_SIGNAL_EVENT                              SignalEvent;
  EFI_CLOSE_EVENT                               CloseEvent;
  EFI_CHECK_EVENT                               CheckEvent;
 
  //
  // Protocol Handler Services
  //
  EFI_INSTALL_PROTOCOL_INTERFACE                InstallProtocolInterface;
  EFI_REINSTALL_PROTOCOL_INTERFACE              ReinstallProtocolInterface;
  EFI_UNINSTALL_PROTOCOL_INTERFACE              UninstallProtocolInterface;
  EFI_HANDLE_PROTOCOL                           HandleProtocol;
  void                                          *Reserved;
  EFI_REGISTER_PROTOCOL_NOTIFY                  RegisterProtocolNotify;
  EFI_LOCATE_HANDLE                             LocateHandle;
  EFI_LOCATE_DEVICE_PATH                        LocateDevicePath;
  EFI_INSTALL_CONFIGURATION_TABLE               InstallConfigurationTable;
 
  //
  // Image Services
  //
  EFI_IMAGE_LOAD                                LoadImage;
  EFI_IMAGE_START                               StartImage;
  EFI_EXIT                                      Exit;
  EFI_IMAGE_UNLOAD                              UnloadImage;
  EFI_EXIT_BOOT_SERVICES                        ExitBootServices;
 
  //
  // Miscellaneous Services
  //
  EFI_GET_NEXT_MONOTONIC_COUNT                  GetNextMonotonicCount;
  EFI_STALL                                     Stall;
  EFI_SET_WATCHDOG_TIMER                        SetWatchdogTimer;
 
  //
  // DriverSupport Services
  //
  EFI_CONNECT_CONTROLLER                        ConnectController;
  EFI_DISCONNECT_CONTROLLER                     DisconnectController;
 
  //
  // Open and Close Protocol Services
  //
  EFI_OPEN_PROTOCOL                             OpenProtocol;
  EFI_CLOSE_PROTOCOL                            CloseProtocol;
  EFI_OPEN_PROTOCOL_INFORMATION                 OpenProtocolInformation;
 
  //
  // Library Services
  //
  EFI_PROTOCOLS_PER_HANDLE                      ProtocolsPerHandle;
  EFI_LOCATE_HANDLE_BUFFER                      LocateHandleBuffer;
  EFI_LOCATE_PROTOCOL                           LocateProtocol;
  EFI_INSTALL_MULTIPLE_PROTOCOL_INTERFACES      InstallMultipleProtocolInterfaces;
  EFI_UNINSTALL_MULTIPLE_PROTOCOL_INTERFACES    UninstallMultipleProtocolInterfaces;
 
  //
  // 32-bit CRC Services
  //
  EFI_CALCULATE_CRC32                           CalculateCrc32;
 
  //
  // Miscellaneous Services
  //
  EFI_COPY_MEM                                  CopyMem;
  EFI_SET_MEM                                   SetMem;
  EFI_CREATE_EVENT_EX                           CreateEventEx;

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
// https://gitlab.com/bztsrc/posix-uefi/-/blob/master/uefi/uefi.h?ref_type=heads
typedef struct {
    uint32_t Revision;
    EFI_HANDLE ParentHandle;
    EFI_SYSTEM_TABLE *SystemTable;
    EFI_HANDLE DeviceHandle;
	void *FilePath;
	void *Reserved;
	uint32_t LoadOptionsSize;
	void *LoadOptions;
    void *ImageBase;	// Needed for GDB to find the image in memory
	uint64_t ImageSize;
	EFI_MEMORY_TYPE ImageCodeType;
	EFI_MEMORY_TYPE ImageDataType;
    EFI_IMAGE_UNLOAD Unload;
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
    {0x0964E5B22,0x6459,0x11D2,{0x8E,0x39,0x00,0xA0,0xC9,0x69,0x72,0x3B}};

#endif