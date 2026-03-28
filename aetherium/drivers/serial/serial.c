// SPDX-License-Identifier: MIT
/*
 * serial.c - Serial port driver implementation
 *
 * This file contains functions for initializing and using the serial port.
 *	
 * Copyright (c) 2026, CodeAsm Nico Vijlbrief
 * Authors: Nico Vijlbrief <nico.vijlbrief@outlook.com>
 * 
 */
#include "serial.h"
#include "../../helper/util.h"

/** @brief Initialize the serial port.
 * This function initializes the COM1 serial port with a baud rate of 115200, 8 data bits, no parity, and 1 stop bit.
 */
void serial_init(void) {
	//TODO: Make COM port configurable
	// Initialize COM1 (115200 baud, 8N1)
    outb(COM1 + 1, 0x00); // Disable all interrupts
    outb(COM1 + 3, 0x80); // Enable DLAB (set baud rate divisor)
    outb(COM1 + 0, 0x03); // Set divisor to 3 (lo byte) 115200 baud
    outb(COM1 + 1, 0x00); //                  (hi byte)
    outb(COM1 + 3, 0x03); // 8 bits, no parity, one stop bit
    outb(COM1 + 2, 0xC7); // Enable FIFO, clear them, with 14-byte threshold
    outb(COM1 + 4, 0x0B); // IRQs enabled, RTS/DSR set
}

/** @brief Write a single character to the serial port.
 * This function waits for the transmit buffer to be empty before writing the character to the COM1 data port.
 * @param c The character to write to the serial port.
 */
void serial_write(char c) {
	// Wait for the transmit buffer to be empty
	while ((inb(COM1 + 5) & 0x20) == 0);
	outb(COM1, c);
}

/** @brief Write a null-terminated string to the serial port.
 * This function iterates through each character in the string and writes it to the serial port using serial_write.
 * @param str The null-terminated string to write to the serial port.
 */
void serial_print(const char *str) {
	while (*str) {
		serial_write(*str++);
	}
}

/** @brief Write a status message to the serial port with a label and a yes/no indicator.
 * This function prints the provided label, pads it to a fixed column width, and then prints "[ yes ]" in green if is_present is true, or "[ no ]" in red if is_present is false.
 * @param label The label describing the status being reported.
 * @param is_present A boolean value indicating whether the status is present (true) or not (false).
 */
void serial_write_status(const char *label, int is_present)
{
	int len = 0;
	const int column = 44;

	serial_print(label);

	while (label[len]) {
		len++;
	}

	while (len < column) {
		serial_write(' ');
		len++;
	}

	if (is_present) {
		serial_print("\033[32m[ yes ]\033[0m\n");
	} else {
		serial_print("\033[31m[ no  ]\033[0m\n");
	}
}

/** @brief Print a 64-bit value in hexadecimal format to the serial port.
 * This function omits leading zero bytes to keep output short, but prints "0x00"
 * when the value is zero.
 * @param value The 64-bit value to print in hexadecimal format.
 */
void print_hex(uint64_t value) {
	const char *hex_digits = "0123456789ABCDEF";
	int started = 0;

	serial_print("0x");

	if (value == 0) {
		serial_print("00");
		return;
	}

	for (int i = 56; i >= 0; i -= 8) {
		uint8_t byte = (uint8_t)((value >> i) & 0xFF);

		if (!started && byte == 0) {
			continue;
		}

		started = 1;
		serial_write(hex_digits[(byte >> 4) & 0x0F]);
		serial_write(hex_digits[byte & 0x0F]);
	}
}

/** @brief Print a wide string to the serial port.
 * This function converts each wide character in the string to its ASCII equivalent and prints it to the serial port.
 * @param wstr The wide string to print to the serial port.
 */
void print_wide_string(uint16_t *wstr) {
	if (!wstr) {
		serial_print("<null>");
		return;
	}	
	while (*wstr) {
		if (*wstr < 128) {
			serial_write((char)(*wstr));
		} else {
			serial_write('?'); // Non-ASCII character placeholder
		}
		wstr++;
	}
}
