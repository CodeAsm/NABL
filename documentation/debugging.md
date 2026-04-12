# Debugging with Qemu and nabl targets

In this document we help the developer debug nabl targets such as experimental kernels.

## Requirements

tbd, your smart, go ahead and install base-devel

## building with debug symbols

we added ``-g -o0`` to both the loader and aetherium clang build flags
now build the loader and kernel with 

```sh
make debug-aetherium
```

## Quickstart (copy/paste)

```sh
# terminal 1
make debug-aetherium

# terminal 2
gdb build/aetherium.elf
```

```gdb
target remote :1234
watch *(unsigned long long*)0x10000 == 0xDEADBEEF
continue

set $base = *(unsigned long long*)0x10008
set $slide = $base - 0x180000000
add-symbol-file build/BOOTX64.debug -o $slide

break kernel_main
continue
```

## Daily workflow (normal use, extended explaination and checks)

Start GDB with the kernel ELF:

Start gdb with:
``gdb build/aetherium.elf``

inside gdb we can:

```sh
gdb build/aetherium.elf
```

Connect and debug kernel code:

```gdb
target remote :1234
break kernel_main
continue
```

For kernel symbols you usually do not need extra mapping because the kernel is loaded at a fixed address.

## Loader symbols with relocation (normal use)

The UEFI loader may be relocated by OVMF. Read the runtime image base and map symbols with slide.

```gdb
target remote :1234
watch *(unsigned long long*)0x10000 == 0xDEADBEEF
continue

print /x *(unsigned long long*)0x10000
print /x *(unsigned long long*)0x10008

set $base = *(unsigned long long*)0x10008
set $slide = $base - 0x180000000

// add-symbol-file build/BOOTX64.debug -o $base

add-symbol-file build/BOOTX64.debug -o $slide
```

## Optional symbol sanity check (only when needed)

You do not need this every session.
Run this check only when breakpoints, source lines, or disassembly look wrong.

```gdb
p/x &efi_main
p/x $base + 0x1640
info line efi_main
x/5i efi_main
```

Expected result:

- `&efi_main` equals `$base + 0x1640`.
- `info line efi_main` resolves to source line information.
- `x/5i efi_main` shows valid instructions.

## If relocation changes, reload symbols

If you restart and the image base changes, remap symbols:

```gdb
symbol-file
set $base = *(unsigned long long*)0x10008
set $slide = $base - 0x180000000
add-symbol-file build/BOOTX64.debug -o $slide
```

## Extra helpfull:

Setting breakpoints
```gdb
break efi_main
```
then you can ``continue``

``stepi``, ``si`` is instruction based stepping
``nexti``, ``ni`` is do the call
inside a function, ``finish`` will run untill return

### Todo, test
set $my_lo = $base
set $my_hi = $base + 0x200000
while $pc < $my_lo || $pc > $my_hi
nexti
end

## vscode


https://wiki.osdev.org/UEFI#Debugging