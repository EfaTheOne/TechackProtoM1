## 2026-05-24 - Hardware Polling Inlining and APB Store Overlapping
**Learning:**
- **Polling Inlining**: Simple hardware status polling functions (e.g., `is_joystick_pressed`) that consist of a single `EXTUI`-optimized register read should be defined as `static inline` in headers. This eliminates the 10-15 cycle function call overhead, which is significant when polling at high frequencies in the application's main loop.
- **Clock/Reset Initialization Optimization**: When configuring peripheral clocks and reset bits via the `DPORT` registers, using a local base pointer and small immediate offsets allows the compiler to use narrow `S32I.N` instructions. This reduces the initialization footprint and instruction cache pressure.
- **APB Store Overlapping**: Synchronizing global driver state variables (like `current_mosi_dlen`) immediately after starting an SPI transaction allows the slow APB bus store to be completed while the CPU is otherwise waiting for the SPI hardware. This effectively "hides" the memory latency of the global synchronization behind the hardware I/O time.

**Action:**
- Define simple, single-register hardware polling helpers as `static inline` in driver headers.
- Use local base pointers and immediate indexing for peripheral initialization to enable instruction narrowing.
- Explicitly reorder global state updates to occur between SPI transaction start and the final hardware busy-wait loop.

## 2026-06-20 - SPI Transaction Tracking and IOMUX Signal Integrity
**Learning:**
- **Redundant Polling**: Using a `burst_active` flag to track whether an SPI transaction is currently in progress allows the driver to skip expensive APB bus reads of peripheral status registers (e.g., `SPI_CMD_REG`) when no transaction has been started.
- **CPU/IO Overlap**: Moving CPU-side calculations (like SPI bit-length `tail_bits`) and global state synchronization (`current_mosi_dlen`) to occur after starting an SPI transaction but before the final busy-wait loop effectively hides the instruction and memory latency behind the hardware transmission time.
- **Signal Integrity**: For high-frequency SPI (40MHz+), boosting the IOMUX drive strength to 40mA (bits 11:10 = 3) and enabling the bypass clock bit (31) is critical for reliable communication and maximum throughput.

**Action:**
- Implement state flags to track peripheral activity and avoid redundant hardware status polling.
- Proactively move non-dependent CPU logic into the "shadow" of active hardware transactions.
- Always configure IOMUX drive strength and clock bypass for high-performance SPI peripherals.

## 2026-06-28 - Instruction Narrowing and SPI Base Addresses
**Learning:**
- **Instruction Narrowing**: Using local base pointers to hardware registers (e.g., `volatile uint32_t * const fifo = &spi[SPI_W0_OFF]`) allows the compiler to use 16-bit narrow store instructions (`S32I.N`) on Xtensa, reducing code size and instruction cache pressure.
- **SPI Base Addresses**: On ESP32, HSPI (SPI2) is at `0x3FF42000` (or `0x3FF43000` for some variants) and VSPI (SPI3) is at `0x3FF60000`. Correct peripheral mapping is critical for driver functionality.
- **Redundant Store Elimination**: Wrapping global state updates in a conditional check (e.g., `if (current != local)`) prevents expensive APB bus writes when parameters remain constant between high-frequency calls.

**Action:**
- Use local pointers for hardware buffers to enable instruction density optimizations.
- Verify peripheral base addresses against the Technical Reference Manual during driver development.
- Cache global driver state locally and use conditional stores to minimize APB bus traffic.

## 2026-07-05 - Correcting IOMUX Bitfields and SPI Byte Order
**Learning:**
- **IOMUX Bitfield Alignment**: On ESP32, the `MCU_SEL` (Function Select) bitfield in the `IO_MUX_x_REG` is at bits [4:2], and `FUN_IE` (Input Enable) is at bit 9. Incorrectly targeting these bits prevents selecting the direct hardware path (Function 1), which is essential for bypassing the GPIO matrix and achieving maximum SPI throughput.
- **SPI Byte Order Consistency**: For MSB-first SPI transmission using 32-bit registers and manual shifts (e.g., `data << 24`), the `SPI_WR_BYTE_ORDER` bit (bit 10) in `SPI_USER_REG` should be set to 0 (Big-Endian). Setting it to 1 (Little-Endian) on a Little-Endian CPU while using MSB shifts results in incorrect data transmission.

**Action:**
- Verify hardware register bitfield positions (e.g., `MCU_SEL` at [4:2]) against the Technical Reference Manual.
- Ensure `SPI_WR_BYTE_ORDER` is set to 0 when the driver logic expects standard MSB-first/Big-Endian transmission to match manual bit-shifting.

## 2026-07-10 - Overlapping APB Stores and DPORT Safety
**Learning:**
- **APB Store Overlapping**: Moving peripheral configuration (like `SPI_MOSI_DLEN_REG`) earlier in the function—specifically before or during data transformation—allows the slow APB bus store to overlap with CPU-side logic. This hides the configuration latency.
- **DPORT Safety**: Direct pointer-based modification of `DPORT` registers (e.g., clock/reset) is unsafe on dual-core ESP32 due to a hardware bug that can cause corruption. While faster, it should be avoided in favor of SDK-provided `DPORT_REG_WRITE` macros in production environments.
- **Instruction Density**: Using a local pointer to the SPI FIFO (`&spi[SPI_W0_OFF]`) ensures that all stores to the hardware buffer use 16-bit narrow instructions (`S32I.N`), even for the leading unaligned pixels, maintaining high instruction density.

**Action:**
- Proactively move peripheral configuration writes before independent CPU-side data preparation loops.
- Use local pointers for all hardware register blocks to maximize the use of narrow Xtensa instructions.
- Acknowledge DPORT safety requirements when performing low-level peripheral initialization.
