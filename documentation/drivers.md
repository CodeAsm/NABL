# Drivers

For now, vga drivers

## Supported
-device virtio-gpu
-device VGA
-vga std

## unsupported
-vga cirrus
-vga qxl

## Keyboard test

by default, qemu has a ps2 keyboard attached when you grab input.
with the following, we are supposed to drop the ps2 and force usb:
```sh
-machine q35,i8042=off \
-device qemu-xhci,id=xhci \
-device usb-kbd,bus=xhci.0 \
```
