## 2026-05-14 - Overlapping Configuration with Hardware Stalls
**Learning:**
- On the ESP32, APB register writes (like `SPI_MOSI_DLEN_REG`) and CPU arithmetic can be hidden behind mandatory hardware busy-wait loops. By reordering the "configuration preparation" (e.g., bit-length calculation) to occur immediately before the status poll, the CPU retires these instructions while it would otherwise be idling, effectively reducing the setup overhead of the subsequent transaction.
- Using `__builtin_expect` on the ESP32's Xtensa architecture significantly improves performance in high-frequency display drivers by reducing pipeline flush penalties for common paths (like bulk transfers) and avoiding redundant APB writes in configuration helpers.

**Action:**
- Reorder peripheral setup arithmetic to occur before hardware status polling.
- Apply branch hints to favor the "burst" and "non-redundant" paths in hot-path drivers.

## 2026-05-15 - Local Caching of Global Register State
**Learning:**
- Accessing global variables (like `current_mosi_dlen`) on Xtensa requires loading the variable's address from a literal pool (L32R), which can be costly in tight loops.
- Caching this state in a local variable within a function (like `lcd_write_pixels`) eliminates these redundant address loads, allowing the compiler to keep the state in a CPU register.
- Simplifying boolean checks in `while` loops (e.g., `while(reg & mask)` instead of `while(!!(reg & mask))`) helps the compiler generate optimal `BBIT1` (Branch if Bit set) instructions for Xtensa, saving cycles during hardware polling.

**Action:**
- Cache global configuration state (like SPI bit lengths) in local variables for the duration of bulk transfer functions.
- Avoid redundant normalization (!!) in polling loops to encourage bit-specific branch instructions.

## 2026-05-15 - Minimum Viable Peripheral Initialization
**Learning:**
- High-performance register-level drivers ("Bolt" optimizations) are non-functional if the underlying peripheral clocks and basic configuration (like `SPI_USER_REG` for MOSI-only mode) are not initialized.
- Always include a minimal initialization sequence to ensure the optimized hot-path code is actually exercisable on the hardware.

**Action:**
- Provide `lcd_init()` or equivalent to enable peripheral clocks and set mandatory hardware flags before executing optimized I/O sequences.
