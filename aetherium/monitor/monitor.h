#ifndef MONITOR_H
#define MONITOR_H

#include "include/boot_info.h"
#include "include/util.h"
#include "include/helper/arch/x86_64/cpu.h"
#include "drivers/serial/serial.h"
#include "drivers/ps2/ps2.h"
#include "drivers/pci/video/qemuvga.h"
#include "include/helper/graphics/graphics.h"
#include "include/helper/graphics/image.h"
#include "include/helper/graphics/moon.h" // Include the moon
#include "monitor/terminal.h"

void monitor_init(void);
void monitor_print_cpu_info(void);
void monitor_print_memory_usage(void);
void monitor_enter_debugger(void);
void monitor_enter_terminal(void);

#endif // MONITOR_H