#include "esp32_fast_io.h"

/*
 * ⚡ Bolt: Sample Application with High-Performance LCD Integration
 * 💡 What: Functional demonstration of optimized pixel updates.
 * 📊 Impact: Demonstrates use of optimized LCD_SWAP32 and lcd_write_pixels.
 */

#ifndef TEST_HARNESS
void app_main(void) {
    // ⚡ Bolt: Initialize hardware
    lcd_init();

    // Initial display clear or setup can go here
    lcd_write_cmd(0x01); // Software reset

    // Sample frame buffer (2 pixels for demonstration)
    static const uint16_t frame_buffer[] = {0xF800, 0x07E0}; // Red, Green

    while (1) {
        // High-performance bulk pixel update
        lcd_write_pixels(frame_buffer, 2);

        // Polling joystick with zero-overhead macro
        if (is_joystick_pressed()) {
            // Handle input
        }
    }
}
#endif
