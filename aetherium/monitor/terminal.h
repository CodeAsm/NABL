// SPDX-License-Identifier: MIT
#ifndef TERMINAL_H
#define TERMINAL_H

/*
 * terminal.c - Terminal interface for interacting with the hypervisor
 *
 * This file contains functions for entering and managing a terminal interface.
 *	
 * Copyright (c) 2026, CodeAsm Nico Vijlbrief
 * Authors: Nico Vijlbrief <nico.vijlbrief@outlook.com>
 * 
 */
#include "../include/helper/init.h"
#include "include/helper/graphics/graphics.h"
#include "drivers/serial/serial.h"
#include "drivers/ps2/ps2.h"
#include "drivers/pci/pci.h"
#include "drivers/pci/video/qemuvga.h"
#include "monitor/monitor.h"

 /*
 * @brief A simple demo function that reads PS2 keyboard input and displays it on the screen.
 * This is called from the monitor's debugger entry point to allow testing keyboard input.
 */
int terminal(int argc, char **argv);

#endif // TERMINAL_H