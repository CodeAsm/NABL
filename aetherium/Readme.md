# Aetherium

A future project containing a hypervisor and virtualisation code.
No promises.

## How to build

Run:
```sh
make debug-aetherium
```
press the unpause in qemu. 

To get more debug information while running, build a full-debug version.
might move this into a verbose mode or something:
```sh
make debug-aetherium CFLAGS+=' -DTEST' 
```

## How to run

Read NABL readme, build, make run enjoy

## Ideas

- load images (kinda works now)
- framebuffer overlay
- IO control

https://web.archive.org/web/20260201010321/https://wiki.osdev.org/Creating_a_64-bit_kernel 