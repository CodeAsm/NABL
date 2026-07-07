/* SPDX-License-Identifier: MIT */
/*
 * Source file for the Interrupt Descriptor Table and functions.
 */
// https://wiki.osdev.org/Interrupt_Service_Routines
// https://toksisitee.github.io/docs/mv-api/mv-types different type definitions.

#include "idt.h"

struct interrupt_frame
{
    uint16_t ip;
    uint16_t cs;
    uint16_t flags;
    uint16_t sp;
    uint16_t ss;
};

/* gcc
struct interrupt_frame;

__attribute__((interrupt)) void interrupt_handler(struct interrupt_frame* frame)
{
    // do something 
}

*/
