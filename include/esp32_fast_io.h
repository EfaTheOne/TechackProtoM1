#ifndef ESP32_FAST_IO_H
#define ESP32_FAST_IO_H

/*
 * ⚡ Bolt: Fast GPIO Macros for ESP32
 * 💡 What: Register-level bit-set/clear macros for LCD control pins.
 * 🎯 Why: Standard high-level digitalWrite() can take ~1-2µs. These register-level
 *    operations execute in a few CPU cycles (sub-microsecond), essential for high-frequency
 *    LCD toggling (DC, CS, RST) during frame updates.
 * 📊 Impact: Significant reduction in CPU time spent in I/O wait states during display updates.
 */

#include "soc/gpio_reg.h"

// Define pins based on Wiring.md
#define LCD_DC_PIN  2
#define LCD_CS_PIN  5
#define LCD_RST_PIN 4

// Fast Pin Setting (Bit set)
#define FAST_IO_SET(pin)    (REG_WRITE(GPIO_OUT_W1TS_REG, (1UL << (pin))))
// Fast Pin Clearing (Bit clear)
#define FAST_IO_CLR(pin)    (REG_WRITE(GPIO_OUT_W1TC_REG, (1UL << (pin))))

// LCD Specific Helpers
#define LCD_DC_HIGH()  FAST_IO_SET(LCD_DC_PIN)
#define LCD_DC_LOW()   FAST_IO_CLR(LCD_DC_PIN)
#define LCD_CS_HIGH()  FAST_IO_SET(LCD_CS_PIN)
#define LCD_CS_LOW()   FAST_IO_CLR(LCD_CS_PIN)
#define LCD_RST_HIGH() FAST_IO_SET(LCD_RST_PIN)
#define LCD_RST_LOW()  FAST_IO_CLR(LCD_RST_PIN)

#endif // ESP32_FAST_IO_H
