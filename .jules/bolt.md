## 2026-03-27 - Single-Cycle Bit Extraction and Macro Safety
**Learning:**
- On the ESP32's Xtensa architecture, extracting a bit using a mask (e.g., `reg & (1 << pin)`) requires multiple instructions if the result needs normalization to a boolean 0 or 1. Using a bit-shift followed by an AND with 1 (e.g., `(reg >> pin) & 1`) is optimized by the compiler into a single `EXTUI` (Extract Unsigned Immediate) instruction, providing "free" normalization.
- Macros that evaluate arguments multiple times (e.g., `pin < 32 ? ... pin ... : ... pin ...`) are unsafe when passed expressions with side effects (like `p++`). Statement expressions (`__extension__ ({ ... })`) allow creating safe macros by capturing the argument in a local variable exactly once.

**Action:**
- Use `(reg >> pin) & 1` for single-bit GPIO input polling to leverage hardware bit extraction and automatic normalization.
- Wrap complex macros in statement expressions to ensure argument safety and prevent side-effect bugs in performance-critical code.

## 2026-03-28 - 32-bit Batching and SPI Pipelining
**Learning:**
- Processing two 16-bit pixels in a single 32-bit word (batching) reduces memory overhead and allows the CPU to use 32-bit registers for bitwise operations like byte swapping (`LCD_SWAP32`). This is significantly faster than sequential 16-bit processing.
- SPI throughput is often limited by the CPU waiting for the hardware to finish. "Pipelining" the transfer—waiting for the previous transfer to complete *after* preparing the next data—allows the CPU to perform computation (like swapping and fetching) while the hardware is busy transmitting, overlapping I/O with processing.
- Reordering operations to perform computation (e.g., `LCD_SWAP16`) *before* asserting Chip Select (CS) minimizes the time the SPI bus is held active, reducing bus-contention and improving efficiency in multi-slave environments.

**Action:**
- Use `LCD_SWAP32` and `uint32_t` pointers to process pixels in pairs for large frame-buffer updates.
- Implement SPI loops that overlap the next data preparation with the current hardware transfer.
- Always perform data transformation/swapping before calling `LCD_START_DATA()` to keep SPI transactions as short as possible.

## 2026-03-29 - Hardware State Management and Alignment Safety
**Learning:**
- 32-bit batching on ESP32 SPI hardware is not automatic; the `SPI_MOSI_DLEN_REG` must be updated to reflect the transaction bit length (e.g., 31 for 32-bit, 15 for 16-bit). Failure to do so results in incorrect data transmission.
- Casting `uint16_t*` to `uint32_t*` is unsafe on Xtensa/ESP32 if the pointer is not 4-byte aligned, leading to `StoreProhibited`/`LoadProhibited` exceptions. Checking `(uintptr_t)pixels & 0x03` and handling the leading unaligned pixel ensures safety.
- The `LCD_SWAP32` macro for RGB565 must swap bytes *within* each 16-bit half to maintain pixel order while correcting endianness. `((v << 8) & 0xFF00FF00UL) | ((v >> 8) & 0x00FF00FFUL)` is an efficient way to achieve this.

**Action:**
- Always set SPI bit length registers before starting a transfer if the width changes.
- Implement alignment checks when performing wide-register (32-bit) memory loads from narrow-type (16-bit) buffers.
- Use masking and shifting for multi-pixel byte swapping to ensure correctness and performance.

## 2026-03-30 - SPI Burst Writes and Transaction Batching
**Learning:**
- Standard SPI drivers often send data in small chunks (e.g., 8 or 16 bits), which incurs high transaction overhead due to repeated register setup and polling for completion.
- The ESP32 SPI controller has a 64-byte hardware buffer (16 x 32-bit registers). Utilizing this buffer to perform "burst writes" (up to 512 bits at once) significantly reduces the number of transactions and polling cycles.
- For a 240x320 RGB565 display, 32-pixel burst writes (512 bits) reduce the status-check polling frequency by 16x compared to 2-pixel (32-bit) batching, and by 32x compared to single-pixel (16-bit) writes.

**Action:**
- Leverage the full SPI hardware buffer (`SPI_W0_REG` to `SPI_W15_REG`) for bulk data transfers like frame buffer updates.
- Always update `SPI_MOSI_DLEN_REG` to match the burst size (e.g., 511 for 512 bits).
- Maintain a fallback loop for smaller chunks and trailing pixels to handle arbitrary data sizes efficiently.

## 2026-03-31 - CPU/SPI Pipelining and Variable-Length Bursts
**Learning:**
- Even with 512-bit burst writes, the CPU spends significant time idling while waiting for the SPI hardware to finish (`while (REG_READ(SPI_CMD_REG) & SPI_USR_BIT)`).
- **CPU/SPI Pipelining**: By using a local buffer to perform computation (like `LCD_SWAP32`) while the hardware is transmitting the *previous* batch, we can overlap CPU work with I/O, effectively hiding the cost of data preparation.
- **Variable-Length Tail Bursts**: Using a fixed-size loop for trailing pixels (e.g., 2-pixel chunks) is inefficient because each chunk requires a new transaction setup and status check. Implementing a single variable-length SPI burst for the remaining data (up to the hardware buffer size) reduces the number of transactions from $O(N)$ to $O(1)$ for the tail, providing a measurable performance boost for non-aligned frame updates.

**Action:**
- Implement local buffering to enable pipelined data preparation in bulk transfer loops.
- Use variable-length SPI bursts for tail data instead of fixed-size chunking loops.
- Unroll register-write loops in high-frequency paths to further reduce CPU overhead.

## 2026-04-01 - ESP32 SPI Peripheral Base Addresses
**Learning:**
- ESP32 has three SPI peripherals: SPI1 (flash), SPI2 (HSPI), and SPI3 (VSPI).
- Base addresses: SPI2 (HSPI) = 0x3FF42000, SPI3 (VSPI) = 0x3FF43000.
- Using the correct base address is critical for IOMUX-based performance (e.g., IO 23/18/5 belong to VSPI).

**Action:**
- Always cross-reference wiring with ESP32 IOMUX tables to ensure the correct hardware peripheral (and base address) is targeted for maximum speed (80MHz vs 26.6MHz).

## 2026-04-01 - Constant-Optimized GPIO Access
**Learning:**
- Generic GPIO macros like `FAST_IO_GET` often include a branch or ternary check to select between Bank 0 (pins 0-31) and Bank 1 (pins 32-39). While negligible for one-off calls, this runtime check adds unnecessary overhead in high-frequency polling loops or bulk transfers when the pin number is a compile-time constant.
- **Optimization**: By defining specialized macros for constant pins (e.g., `JOY_SW_GET` for IO 32), we can bypass the generic bank-selection logic and directly access the target register (`GPIO_IN1_REG`), saving several CPU cycles per call.

**Action:**
- Use specialized, bank-direct macros for high-frequency operations on constant pin numbers.

## 2026-04-02 - Tail-Burst Pipelining and Switch-Based Unrolling
**Learning:**
- **Tail-Burst Pipelining**: Preparing variable-length tail data *before* waiting for the final main-loop transaction to complete allows the CPU to overlap data transformation (e.g., `LCD_SWAP32`) with the last bulk I/O transfer, maximizing throughput for non-aligned updates.
- **Switch-Based Unrolling**: Using a descending switch statement with fallthrough to fill hardware registers for variable-length bursts (1-15 words) provides an $O(1)$ jump to the required registers, eliminating loop and branch overhead in high-frequency driver paths.

**Action:**
- Implement pipelining for tail data preparation to hide transformation latency.
- Use switch-based register filling for variable-length I/O bursts to eliminate loop overhead.

## 2026-04-03 - Preparation Loop Unrolling and Redundant Register Elimination
**Learning:**
- **Preparation Loop Unrolling**: In pipelined I/O drivers, the CPU time spent preparing the *next* batch (e.g., `LCD_SWAP32`) is still a bottleneck if the preparation loop has high overhead. Unrolling these loops reduces the "preparation-to-transmission" ratio, further narrowing the gap between CPU and hardware.
- **Redundant Register Elimination**: Peripheral registers like `SPI_MISO_DLEN_REG` are expensive to write to. If a device is write-only (like most LCDs), updating the MISO length is unnecessary. Eliminating these redundant writes saves multiple CPU cycles per transaction setup.

**Action:**
- Unroll data transformation/swapping loops in both main and tail burst paths.
- Avoid writing to non-essential peripheral registers (e.g., MISO length for write-only SPI devices).

## 2026-04-17 - ESP32 SPI MSB Alignment and Rotation Optimization
**Learning:**
- **MSB Alignment**: The ESP32 SPI hardware transmits from the MSB (bit 31) of the SPI_Wn_REG registers. Transactions shorter than 32 bits (e.g., 8-bit commands) MUST be shifted to the left (e.g., cmd << 24) to avoid transmitting leading zeros.
- **Rotation-Based Swapping**: For RGB565 pixel pairs on a Little-Endian CPU, a single 16-bit rotation ((v >> 16) | (v << 16)) correctly restores both pixel order and Big-Endian byte order in one instruction, outperforming manual bitmasking and __builtin_bswap32 variants.

**Action:**
- Always shift SPI data to bit 31 before starting short ( < 32-bit) transactions.
- Use rotation for multi-pixel endianness conversion on ESP32/Xtensa.

## 2026-05-19 - Pointer-Relative Register Access and Instruction Narrowing
**Learning:**
- **Literal Pool Avoidance**: Accessing hardware registers using absolute address macros (e.g., `REG_WRITE(SPI_W0_REG, v)`) causes the Xtensa compiler to generate `L32R` (Load 32-bit Remote) instructions to fetch the address from a literal pool. Using a local `volatile uint32_t * const spi` base pointer allows the compiler to use pointer-relative addressing with immediate offsets, eliminating the literal load.
- **Instruction Narrowing**: The Xtensa architecture supports narrow 16-bit store instructions (`S32I.N`) if the offset is between 0 and 60 bytes. By defining a local `fifo` pointer at the start of the SPI hardware buffer (offset 0x80), we bring all 16 buffer registers into the "narrow" range (0-60 bytes), reducing instruction cache pressure and code size in hot loops.
- **Shadowing Global State**: Caching global configuration variables (like `current_mosi_dlen`) in local variables within the hot loop prevents redundant loads from data memory, allowing the state to reside in CPU registers.

**Action:**
- Use local base pointers for high-frequency peripheral access to eliminate `L32R` instructions.
- Sub-divide base pointers (e.g., `fifo = &spi[32]`) to enable the use of narrow 16-bit instructions for high-volume data movement.
- Shadow global state variables locally before entering performance-critical loops.

## 2026-05-22 - Multi-Peripheral Base Pointer Co-location
**Learning:**
- **Register Indexing Efficiency**: ESP32 peripheral registers are typically spaced by 4 bytes. Using local base pointers and array indexing (e.g., `gpio[2]` for `GPIO_OUT_W1TS_REG`) allows the compiler to generate `S32I` (Store 32-bit Immediate) instructions with small, immediate offsets. This is significantly faster than using absolute address macros which require `L32R` literal pool loads for every unique register address.
- **Cross-Peripheral Optimization**: High-performance drivers often interact with multiple peripherals (e.g., SPI for data, GPIO for CS/DC). Co-locating local base pointers for all involved peripherals in the same function scope allows the compiler to keep these base addresses in CPU registers (like `a2`, `a3`), minimizing stack spills and maximizing the throughput of interleaved I/O operations.
- **Instruction Narrowing for GPIO**: Xtensa's 16-bit narrow store instructions (`S32I.N`) are applicable to any register write where the offset from the base pointer is $\le 60$ bytes. By using `DR_REG_GPIO_BASE` as a local pointer, we bring `W1TS` (offset 8) and `W1TC` (offset 12) into the narrow range, reducing code size and instruction cache pressure for every CS/DC toggle.

**Action:**
- Co-locate local base pointers for all peripherals (SPI, GPIO, etc.) within the same function scope to minimize literal loads and keep addresses in registers.
- Prefer pointer-relative indexing over absolute address macros for all register accesses on the hot path.
- Leverage the 60-byte offset limit for `S32I.N` to optimize GPIO toggling by selecting appropriate base pointers.

## 2026-05-23 - Bitmask Caching and State Sync Overlapping
**Learning:**
- **Bitmask Caching**: Hardware status bits (e.g., `SPI_USR_BIT`) are often large constants. Caching these in a local `const uint32_t` variable within a function ensures the compiler allocates them to a CPU register, avoiding repeated `L32R` literal loads during tight busy-wait polling loops.
- **Store-Wait Overlapping**: In pipelined drivers, synchronizing global state variables (e.g., `current_mosi_dlen`) immediately *before* the final hardware busy-wait loop allows the memory store operation to be retired while the CPU is stalled on I/O. This effectively "hides" the memory latency behind the hardware's execution time.
- **Branch Hinting for State**: Using `__builtin_expect(condition, 0)` on hardware configuration checks (like bit-length updates) hints to the compiler that the hardware state rarely changes, allowing it to optimize the instruction pipeline for the "no-update" hot path.

**Action:**
- Cache large hardware bitmasks in local registers for hot-path polling.
- Reorder global state synchronization to overlap with final hardware busy-waits.
- Apply branch hinting to hardware configuration guards to favor state persistence.
