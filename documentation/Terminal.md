# Terminal idea

That is a great milestone in kernel development. A “test monitor” or early shell is *the* tool for debugging your kernel before you can run processes.

Because you do not yet have a userspace, this terminal runs entirely in **kernel space**. This means you write directly to video memory (usually VGA text mode at `0xB80000`) and handle keyboard interrupts directly.

To support scrolling (and Page Up/Down), the key trick is: **decouple your logical text buffer from your physical screen buffer.**

Here is the architectural plan and how to build it step by step.

---

## The Architecture: Backbuffer vs. Screen

If you write directly to the screen, you are limited to the standard 80x25 characters. Once text scrolls off the display, it is gone.

To enable scrolling, we create a **Backbuffer** (a history matrix) in your kernel’s RAM.

```text
+---------------------------------------------------+
|               Kernel Backbuffer                   |
|  (e.g. 80 columns x 1000 rows in RAM)             |
+---------------------------------------------------+
                          |
                          | [Scroll Offset] determines visible area
                          v
+---------------------------------------------------+
|               VGA Screen (80x25)                  |
|  (Directly copied to 0xB80000)                    |
+---------------------------------------------------+
```

---

## Step 1: The Data Structures

We define the terminal state. We track where the cursor is in the *backbuffer*, and from which row we are currently viewing the screen.

```c
#define VGA_COLS 80
#define VGA_ROWS 25
#define BUFFER_ROWS 1000 // How many history lines do you want to keep?

// A VGA character consists of an ASCII value and a color attribute
uint16_t terminal_buffer[BUFFER_ROWS][VGA_COLS];

int cursor_x = 0;
int cursor_y = 0; // The current row where new text is being typed
int scroll_y = 0; // The row currently shown at the TOP of the screen
```

---

## Step 2: Writing to the Backbuffer

Instead of writing directly to `0xB80000`, you now write to `terminal_buffer`. If the cursor reaches the bottom of the total buffer (`BUFFER_ROWS`), shift all rows in the backbuffer upward (an internal scroll).

Here is the logic for a function that prints a single character:

```c
void terminal_putchar(char c) {
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
    } else if (c == '\r') {
        cursor_x = 0;
    } else {
        // Default VGA color: white on black (0x07)
        terminal_buffer[cursor_y][cursor_x] = (uint16_t)c | (0x07 << 8);
        cursor_x++;
        
        if (cursor_x >= VGA_COLS) {
            cursor_x = 0;
            cursor_y++;
        }
    }

    // If we reach the bottom of the history buffer,
    // we must compact the buffer itself
    if (cursor_y >= BUFFER_ROWS) {
        // Copy rows 1 through BUFFER_ROWS-1 upward by one row
        for (int y = 1; y < BUFFER_ROWS; y++) {
            for (int x = 0; x < VGA_COLS; x++) {
                terminal_buffer[y - 1][x] = terminal_buffer[y][x];
            }
        }

        // Clear the bottom row
        for (int x = 0; x < VGA_COLS; x++) {
            terminal_buffer[BUFFER_ROWS - 1][x] = ' ' | (0x07 << 8);
        }

        cursor_y = BUFFER_ROWS - 1;
    }

    // Automatically follow output downward while typing
    // Ensure the newest lines stay visible
    if (cursor_y >= scroll_y + VGA_ROWS) {
        scroll_y = cursor_y - VGA_ROWS + 1;
    }

    terminal_refresh();
}
```

---

## Step 3: Refreshing the Screen

Whenever something changes (typing or user scrolling), copy the relevant section of `terminal_buffer` into the actual VGA memory.

```c
void terminal_refresh() {
    uint16_t* vga_mem = (uint16_t*)0xB80000;

    for (int y = 0; y < VGA_ROWS; y++) {
        for (int x = 0; x < VGA_COLS; x++) {

            // Determine which history row to display
            int buffer_row = scroll_y + y;

            vga_mem[y * VGA_COLS + x] =
                terminal_buffer[buffer_row][x];
        }
    }
    
    // Optional: update hardware cursor position
    // Only if the cursor is currently visible!
    if (cursor_y >= scroll_y &&
        cursor_y < scroll_y + VGA_ROWS) {

        update_hardware_cursor(
            cursor_x,
            cursor_y - scroll_y
        );
    }
}
```

*(The `update_hardware_cursor` function communicates with VGA ports `0x3D4` and `0x3D5` to move the blinking cursor).*

---

## Step 4: Connecting the Keyboard (Page Up / Down)

In your keyboard interrupt handler (IRQ 1), translate scancodes from the PS/2 controller. You need to detect the scancodes for Page Up and Page Down.

With a standard US QWERTY layout (Scancode Set 1), these are usually “extended” scancodes (prefixed with `0xE0`):

* **Page Up:** `0xE0, 0x49`
* **Page Down:** `0xE0, 0x51`

When detected, adjust `scroll_y`:

```c
void handle_page_up() {
    if (scroll_y > 0) {
        scroll_y -= 5; // Scroll 5 lines upward

        if (scroll_y < 0)
            scroll_y = 0;

        terminal_refresh();
    }
}

void handle_page_down() {

    // We cannot scroll farther than the current cursor,
    // or beyond the populated screen area
    int max_scroll = cursor_y - VGA_ROWS + 1;

    if (max_scroll < 0)
        max_scroll = 0;

    if (scroll_y < max_scroll) {

        scroll_y += 5; // Scroll 5 lines downward

        if (scroll_y > max_scroll)
            scroll_y = max_scroll;

        terminal_refresh();
    }
}
```

---

## Important Pitfalls in Kernel-Level Terminals

1. **Race Conditions:**
   If your terminal prints text from a timer interrupt or debug logging while simultaneously handling keyboard interrupts, your buffer can become corrupted. Temporarily disable interrupts (`cli` / `sti`) or use a simple spinlock whenever modifying terminal state.

2. **Input vs. Output:**
   Remember that what the user *types* (input buffer) must remain separate from what is *displayed* (output buffer). If the user has scrolled upward to older output and types a character, the terminal should immediately jump back to the bottom (`scroll_y = max_scroll`) so the user can see what they are typing.
