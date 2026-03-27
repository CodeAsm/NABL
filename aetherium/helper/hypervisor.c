// SPDX-License-Identifier: MIT
/*
 * hypervisor.c - Hypervisor-specific functions and structures
 *
 * This file contains functions for retrieving hypervisor information and detecting features.
 *	
 * Copyright (c) 2026, CodeAsm Nico Vijlbrief
 * Authors: Nico Vijlbrief <nico.vijlbrief@outlook.com>
 * 
 */
#include "hypervisor.h"
#include "cpu.h"
#include "../drivers/serial/serial.h"
