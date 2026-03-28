# Todo

## How I would structure your project
Phase 0 - Bootloader does:
Minimal CPU/setup to load kernel and enter long mode
UEFI data collection and handoff (GOP framebuffer info, memory map, ACPI RSDP)
ExitBootServices + watchdog disable
Jump to kernel entry in a clean, documented state

Phase 1 – Stabilize native foundation

* Paging
* Heap
* PCI
* Driver model in C
* Device registry

Phase 2 – CLR bootstrap

* Minimal managed runtime
* GC stub
* IL loader

Phase 3 – Managed kernel

* C# scheduler
* C# driver framework
* Contract system

## Documentation

- bootchain later layers need thinking
- minikernel needs to be build
- singularity support or not.