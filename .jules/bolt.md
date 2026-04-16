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

## 2026-04-04 - Direct Register Filling and Unaligned Pipelining
**Learning:**
- **Initial Batch Direct-Fill**: When the SPI bus is idle (e.g., at the start of a burst), writing transformed data directly to hardware registers (`SPI_W_REG`) instead of using a temporary stack buffer avoids 32 redundant memory operations per burst (16 writes to stack, 16 reads from stack).
- **Unaligned Pipelining**: Moving the busy-wait loop for a leading unaligned pixel *after* the first bulk batch's data transformation allows the CPU to overlap the transformation (e.g., `LCD_SWAP32` on 32 pixels) with the transmission of that first pixel, hiding the cost of the first batch's preparation.
- **Redundant Register Write Elimination**: Tracking and only updating peripheral state registers (like `SPI_MOSI_DLEN_REG`) when the value actually changes avoids expensive bus transactions to the SPI controller.
- **Pixel Order Safety**: When processing pixels in 32-bit batches on a Little-Endian CPU for MSB-first SPI transmission, swapping the two 16-bit halves ensures that Pixel 1 is transmitted before Pixel 2, while `__builtin_bswap16` (or Big-Endian storage) handles the byte-order within each pixel.

**Action:**
- Write directly to hardware registers when the SPI bus is confirmed idle.
- Always look for opportunities to move `while(busy)` polls as late as possible to maximize CPU/IO overlap.
- Avoid updating control registers with redundant values.
- Carefully verify pixel and byte order when using 32-bit batching.

## 2026-04-05 - Unified Tail-Burst Transactions
**Learning:**
- **Redundant Tail Transactions**: Separating trailing data into multiple SPI transactions (e.g., one for pairs of pixels and another for the final odd pixel) incurs unnecessary overhead from repeated hardware setup, command register writes, and status polling.
- **Unified Tail-Burst**: By calculating a single combined bit-length for all remaining data (up to 511 bits) and preparing the odd pixel alongside the word batches, we can update the entire tail in a single SPI transaction. This reduces the number of transactions from $O(N)$ to exactly 1 for any tail size (1-31 pixels).
- **Pipelined Tail Preparation**: Transforming the final odd pixel *before* the SPI busy-wait for the last main-loop burst allows the CPU to hide the transformation latency while the hardware is still busy.

**Action:**
- Combine all trailing I/O into a single variable-length SPI transaction whenever possible.
- Prepare all tail data (including single elements) before the final hardware busy-wait to maximize CPU/IO overlap.
- Optimize pointer arithmetic in high-frequency loops to use wide pointers (e.g., `uint32_t*`) consistently, avoiding redundant casting.

## 2026-04-12 - Redundant SPI Register Write Elimination
**Learning:**
- Accessing peripheral registers on ESP32 (like `SPI_MOSI_DLEN_REG`) involves the APB bus, which is significantly slower than CPU register access.
- In drivers that perform many small or variable-length transactions, the overhead of updating the data length register for every transfer becomes a bottleneck.
- **Optimization**: Using a `static` variable to cache the last written bit-length allows us to skip the register write if the length hasn't changed, reducing bus traffic and CPU wait states.

**Action:**
- Implement a caching helper function (`set_mosi_dlen`) to manage state-dependent peripheral registers in high-frequency SPI loops.
