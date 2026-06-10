# Aetherium

A future project containing a hypervisor and virtualisation code.
No promises.

## How to build

Run make

## How to run

Read NABL readme, build, make run enjoy

## TODO


- Fase 0: Fundament (boot + kernel readiness)
 Long mode kernel stabiel krijgen (paging, IDT, GDT)
 Memory manager (page allocator + phys/virt mapping)
 Basis interrupt handling (exceptions + IRQ routing)
 Timer (APIC of PIT, maakt niet uit voor nu)
 Debug output (serial of framebuffer)



## Ideas

- load images (kinda works now)
- framebuffer overlay
- IO control

https://web.archive.org/web/20260201010321/https://wiki.osdev.org/Creating_a_64-bit_kernel 