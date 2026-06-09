## 2026-05-24 - Hardware Polling Inlining and APB Store Overlapping
**Learning:**
- **Polling Inlining**: Simple hardware status polling functions (e.g., `is_joystick_pressed`) that consist of a single `EXTUI`-optimized register read should be defined as `static inline` in headers. This eliminates the 10-15 cycle function call overhead, which is significant when polling at high frequencies in the application's main loop.
- **Clock/Reset Initialization Optimization**: When configuring peripheral clocks and reset bits via the `DPORT` registers, using a local base pointer and small immediate offsets allows the compiler to use narrow `S32I.N` instructions. This reduces the initialization footprint and instruction cache pressure.
- **APB Store Overlapping**: Synchronizing global driver state variables (like `current_mosi_dlen`) immediately after starting an SPI transaction allows the slow APB bus store to be completed while the CPU is otherwise waiting for the SPI hardware. This effectively "hides" the memory latency of the global synchronization behind the hardware I/O time.

**Action:**
- Define simple, single-register hardware polling helpers as `static inline` in driver headers.
- Use local base pointers and immediate indexing for peripheral initialization to enable instruction narrowing.
- Explicitly reorder global state updates to occur between SPI transaction start and the final hardware busy-wait loop.

## 2026-06-05 - Correct VSPI and IOMUX Configuration for ESP32
**Learning:**
- **VSPI Base Address**: The VSPI (SPI3) peripheral base address is `0x3FF65000`. Using `0x3FF43000` (HSPI) will result in communication failure.
- **DPORT Peripheral Bits**: Correctly identifying bit positions in `DPORT_PERI_CLK_EN_REG` and `DPORT_PERI_RST_EN_REG` is critical. For VSPI (SPI3), the correct bit is Bit 2 (`1UL << 2`).
- **IOMUX Register Indices**: IO MUX registers are NOT indexed by GPIO number. For standard VSPI pins: GPIO18 (CLK) is at index 28 (`0x70`), GPIO23 (MOSI) is at index 35 (`0x8C`), and GPIO5 (CS) is at index 22 (`0x58`). Incorrect indices lead to signal routing failures.
- **IOMUX vs GPIO Matrix**: Routing high-speed SPI signals through the IOMUX (Function 1) reduces internal signal propagation delay by bypassing the GPIO Matrix, enabling higher stable clock frequencies.

**Action:**
- Always double-check IO MUX register offsets in the ESP32 Technical Reference Manual rather than assuming a 1:1 mapping with GPIO numbers.
- Verify peripheral base addresses and DPORT bit assignments for the specific hardware channel being used (VSPI vs HSPI).
- Prioritize IOMUX routing for performance-critical peripherals like SPI and LCD controllers.
