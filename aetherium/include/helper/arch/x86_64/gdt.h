/* SPDX-License-Identifier: MIT */
/*
 * This header file defines the initialization functions for the kernel and its components.
  It includes prototypes for initializing the Global Descriptor Table (GDT), 
  Interrupt Descriptor Table (IDT), Programmable Interrupt Controller (PIC), 
  Advanced Programmable Interrupt Controller (APIC), and other essential components. 
  Additionally, it includes a prototype for a main initialization function that will
   call these individual initialization functions in the correct order. 
   This header should be included in the main kernel entry point, 
   and the corresponding source files should define the actual implementation of these initialization functions.
 *
 * Copyright (c) 2026, CodeAsm Nico Vijlbrief
 * Authors: Nico Vijlbrief <nico.vijlbrief@codeasm.com>
 */
  
// TODO: - Add function prototypes for initializing the GDT, IDT, PIC, APIC, and other essential components.
//       - Add a main initialization function that calls these individual initialization functions in the correct order.
//       - Ensure that this header is included in the main kernel entry point and that the initialization functions are properly defined in their respective source files.
//       - Consider adding a function to initialize the CPU and detect its features, which can be called during the main initialization process.

// IDT + lidt + sti 
// + cli + hlt + iretq + syscall/sysret + cpuid + xsetbv + rdmsr/wrmsr + in/out + rdtsc + x86_64 CPU features detection (VMX, SG
// PIC/APIC initialization and interrupt handling

#ifndef INIT_H
#define INIT_H

#endif // INIT_H