/* SPDX-License-Identifier: MIT */
/*
 * Header file for the main kernel entry point.
 */
#ifndef MAIN_H
#define MAIN_H
#include <stdint.h>
#include "include/boot_info.h"
#include "include/util.h"
#include "include/helper/arch/x86_64/cpu.h"
#include "include/helper/paging.h"
#include "drivers/pci/video/qemuvga.h"
#include "include/helper/graphics/graphics.h"
#include "drivers/ps2/ps2.h"
#include "drivers/serial/serial.h"
#include "monitor/monitor.h"

// Kernel entry point
void kernel_init(BootInfo *boot_info);
void kernel_main(BootInfo *boot_info);
#endif // MAIN_H