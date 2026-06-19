## 2026-05-24 - Hardware Polling Inlining and APB Store Overlapping
**Learning:**
- **Polling Inlining**: Simple hardware status polling functions (e.g., `is_joystick_pressed`) that consist of a single `EXTUI`-optimized register read should be defined as `static inline` in headers. This eliminates the 10-15 cycle function call overhead, which is significant when polling at high frequencies in the application's main loop.
- **Clock/Reset Initialization Optimization**: When configuring peripheral clocks and reset bits via the `DPORT` registers, using a local base pointer and small immediate offsets allows the compiler to use narrow `S32I.N` instructions. This reduces the initialization footprint and instruction cache pressure.
- **APB Store Overlapping**: Synchronizing global driver state variables (like `current_mosi_dlen`) immediately after starting an SPI transaction allows the slow APB bus store to be completed while the CPU is otherwise waiting for the SPI hardware. This effectively "hides" the memory latency of the global synchronization behind the hardware I/O time.

**Action:**
- Define simple, single-register hardware polling helpers as `static inline` in driver headers.
- Use local base pointers and immediate indexing for peripheral initialization to enable instruction narrowing.
- Explicitly reorder global state updates to occur between SPI transaction start and the final hardware busy-wait loop.

## 2026-06-18 - Maintainability in Register-Level Drivers
**Learning:**
- **Symbolic Offsets**: While array-based indexing (e.g., `spi[7]`) is technically correct for memory-mapped I/O and allows for narrow instructions, using magic numbers directly in source code severely impacts maintainability. Defining symbolic offsets (e.g., `SPI_MOSI_DLEN_OFF`) in headers provides the same performance benefits while making the intent clear and allowing for easier hardware-specific adjustments.
- **SDK Integration**: Hardware optimizations should ideally complement rather than bypass standard SDK initialization patterns unless absolute control is required for performance. Providing fallback definitions in headers allows for syntax verification without the full toolchain.

**Action:**
- Always define and use symbolic offsets for hardware register indexing instead of magic numbers.
- Co-locate performance macros and symbolic offsets in driver-specific headers to maintain a balance between speed and readability.
