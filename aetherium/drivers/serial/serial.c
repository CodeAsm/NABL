#include "serial.h"
#include "../../helper/util.h"

void serial_init(void) {
	// Initialize COM1 (115200 baud, 8N1)
    outb(COM1 + 1, 0x00); // Disable all interrupts
    outb(COM1 + 3, 0x80); // Enable DLAB (set baud rate divisor)
    outb(COM1 + 0, 0x03); // Set divisor to 3 (lo byte) 115200 baud
    outb(COM1 + 1, 0x00); //                  (hi byte)
    outb(COM1 + 3, 0x03); // 8 bits, no parity, one stop bit
    outb(COM1 + 2, 0xC7); // Enable FIFO, clear them, with 14-byte threshold
    outb(COM1 + 4, 0x0B); // IRQs enabled, RTS/DSR set
}

void serial_write(char c) {
	// Wait for the transmit buffer to be empty
	while ((inb(COM1 + 5) & 0x20) == 0);
	outb(COM1, c);
}

void serial_print(const char* str) {
	while (*str) {
		serial_write(*str++);
	}
}

void print_hex(uint64_t value) {
	const char* hex_digits = "0123456789ABCDEF";
	serial_print("0x");
	for (int i = 60; i >= 0; i -= 4) {
		serial_write(hex_digits[(value >> i) & 0xF]);
	}
}

// Convert wide char to ASCII (simple conversion)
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
