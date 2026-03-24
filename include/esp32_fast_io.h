#ifndef ESP32_FAST_IO_H
#define ESP32_FAST_IO_H

/*
 * ⚡ Bolt: Fast GPIO and Data Macros for ESP32
 * 💡 What: Register-level bit-set/clear macros and hardware byte-swapping.
 * 🎯 Why: Standard high-level digitalWrite() can take ~1-2µs. These register-level
 *    operations execute in a few CPU cycles (sub-microsecond).
 *    Optimized to handle both GPIO banks (0-31 and 32-39) and batch operations.
 *    Includes hardware-accelerated byte-swapping for 16-bit color displays.
 * 📊 Impact: ~50% reduction in GPIO overhead for starting LCD commands.
 *    Sub-microsecond color format conversion for high-frequency LCD updates.
 */

#include <stdint.h>
#include "soc/gpio_reg.h"
#include "soc/soc.h"

// Fallback definitions for standard ESP32 register base and access macros
// if not provided by the build environment (e.g., during static analysis).
#ifndef DR_REG_GPIO_BASE
#define DR_REG_GPIO_BASE 0x3FF44000
#endif

#ifndef REG_WRITE
#define REG_WRITE(_r, _v) (*(volatile uint32_t *)(_r) = (_v))
#endif

#ifndef REG_READ
#define REG_READ(_r) (*(volatile uint32_t *)(_r))
#endif

// Define pins based on Wiring.md
#define LCD_DC_PIN   2
#define LCD_CS_PIN   5
#define LCD_RST_PIN  4
#define LCD_BL_PIN   33
#define JOY_SW_PIN   32

// Ensure Bank 1 registers are defined (standard ESP32 addresses)
#ifndef GPIO_OUT1_W1TS_REG
#define GPIO_OUT1_W1TS_REG (DR_REG_GPIO_BASE + 0x0014)
#endif
#ifndef GPIO_OUT1_W1TC_REG
#define GPIO_OUT1_W1TC_REG (DR_REG_GPIO_BASE + 0x0018)
#endif

#ifndef GPIO_IN_REG
#define GPIO_IN_REG        (DR_REG_GPIO_BASE + 0x003c)
#endif
#ifndef GPIO_IN1_REG
#define GPIO_IN1_REG       (DR_REG_GPIO_BASE + 0x0040)
#endif

// Fast Pin Setting (Bit set) - Optimized for constant pin numbers
#define FAST_IO_SET(pin) \
    (((pin) < 32) ? REG_WRITE(GPIO_OUT_W1TS_REG, (1UL << (pin))) : REG_WRITE(GPIO_OUT1_W1TS_REG, (1UL << ((pin) - 32))))

// Fast Pin Clearing (Bit clear) - Optimized for constant pin numbers
#define FAST_IO_CLR(pin) \
    (((pin) < 32) ? REG_WRITE(GPIO_OUT_W1TC_REG, (1UL << (pin))) : REG_WRITE(GPIO_OUT1_W1TC_REG, (1UL << ((pin) - 32))))

// Fast Pin Reading (Input level) - Optimized for constant pin numbers
#define FAST_IO_GET(pin) \
    (((pin) < 32) ? (REG_READ(GPIO_IN_REG) & (1UL << (pin))) : (REG_READ(GPIO_IN1_REG) & (1UL << ((pin) - 32))))

// LCD Specific Helpers
#define LCD_DC_HIGH()  FAST_IO_SET(LCD_DC_PIN)
#define LCD_DC_LOW()   FAST_IO_CLR(LCD_DC_PIN)
#define LCD_CS_HIGH()  FAST_IO_SET(LCD_CS_PIN)
#define LCD_CS_LOW()   FAST_IO_CLR(LCD_CS_PIN)
#define LCD_RST_HIGH() FAST_IO_SET(LCD_RST_PIN)
#define LCD_RST_LOW()  FAST_IO_CLR(LCD_RST_PIN)
#define LCD_BL_HIGH()  FAST_IO_SET(LCD_BL_PIN)
#define LCD_BL_LOW()   FAST_IO_CLR(LCD_BL_PIN)

// Joystick Specific Helpers
#define JOY_SW_GET()   FAST_IO_GET(JOY_SW_PIN)

/*
 * ⚡ Batch Operations
 * Since CS (5) and DC (2) are both in Bank 0, we can toggle them
 * simultaneously in a single register write when they share the same action.
 */

// Start Command: CS LOW and DC LOW (Command Mode)
// 📊 Impact: Reduces two register writes to one.
#define LCD_START_COMMAND() REG_WRITE(GPIO_OUT_W1TC_REG, (1UL << LCD_CS_PIN) | (1UL << LCD_DC_PIN))

// Start Data: CS LOW and DC HIGH (Data Mode)
// Note: Performs two writes (Clear CS and Set DC).
#define LCD_START_DATA() do { \
    REG_WRITE(GPIO_OUT_W1TC_REG, (1UL << LCD_CS_PIN)); \
    REG_WRITE(GPIO_OUT_W1TS_REG, (1UL << LCD_DC_PIN)); \
} while(0)

/*
 * ⚡ Optimized Mode Toggling
 * 📊 Impact: Reduces overhead by 50% by avoiding redundant CS writes
 * when CS is already low from a previous LCD_START_COMMAND/DATA.
 */

// Switch DC to Command Mode (Low)
#define LCD_SET_COMMAND_MODE() FAST_IO_CLR(LCD_DC_PIN)

// Switch DC to Data Mode (High)
#define LCD_SET_DATA_MODE()    FAST_IO_SET(LCD_DC_PIN)

// End Transaction: CS HIGH
#define LCD_END_TRANSACTION() FAST_IO_SET(LCD_CS_PIN)

/*
 * ⚡ Byte Swapping Optimization
 * 💡 What: Hardware-accelerated 16-bit byte swapping.
 * 🎯 Why: ESP32 is little-endian, but SPI and most LCDs (e.g., ST7789) expect
 *    big-endian color data. Manual bit-shifting is slow.
 *    __builtin_bswap16() maps to a single RISC-V or Xtensa instruction.
 */
#define LCD_SWAP16(v) __builtin_bswap16(v)

#endif // ESP32_FAST_IO_H
