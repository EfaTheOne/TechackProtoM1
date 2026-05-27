## 2026-05-24 - Hardware Polling Inlining and APB Store Overlapping
**Learning:**
- **Polling Inlining**: Simple hardware status polling functions (e.g., `is_joystick_pressed`) that consist of a single `EXTUI`-optimized register read should be defined as `static inline` in headers. This eliminates the 10-15 cycle function call overhead, which is significant when polling at high frequencies in the application's main loop.
- **Clock/Reset Initialization Optimization**: When configuring peripheral clocks and reset bits via the `DPORT` registers, using a local base pointer and small immediate offsets allows the compiler to use narrow `S32I.N` instructions. This reduces the initialization footprint and instruction cache pressure.
- **APB Store Overlapping**: Synchronizing global driver state variables (like `current_mosi_dlen`) immediately after starting an SPI transaction allows the slow APB bus store to be completed while the CPU is otherwise waiting for the SPI hardware. This effectively "hides" the memory latency of the global synchronization behind the hardware I/O time.

**Action:**
- Define simple, single-register hardware polling helpers as `static inline` in driver headers.
- Use local base pointers and immediate indexing for peripheral initialization to enable instruction narrowing.
- Explicitly reorder global state updates to occur between SPI transaction start and the final hardware busy-wait loop.

## 2026-05-27 - Pointer Aliasing and APB Read Reduction
**Learning:**
- **Restrict Qualifier**: Applying `__restrict__` to buffer pointers in high-throughput functions like `lcd_write_pixels` allows the compiler to assume no pointer aliasing, enabling much more aggressive optimization of memory loads and data preparation.
- **State-Based Polling**: Tracking the active state of hardware transactions with a local flag (e.g., `burst_active`) allows the driver to skip expensive APB status register reads (`spi[0]`) during tail-burst setup, saving significant CPU cycles in short transactions.
- **GPIO Mask Caching**: Caching GPIO bitmasks as local constants within driver functions reduces the overhead of bit-shift operations and minimizes literal pool pressure, particularly when toggling multiple pins.

**Action:**
- Use `__restrict__` for all performance-critical buffer pointers.
- Track hardware "busy" state in local variables where possible to avoid redundant register polling.
- Pre-calculate and cache GPIO bitmasks as local constants in high-frequency driver functions.
