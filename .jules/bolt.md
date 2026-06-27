## 2025-05-22 - IOMUX Function Selection and SPI Bit Positions
**Learning:**
- **IOMUX MCU_SEL**: For high-performance GPIO control on the ESP32, pins must be routed via the IOMUX with `MCU_SEL=0`. Selecting Function 3 or other peripheral functions can disconnect the pin from the GPIO controller, breaking manual bit-banging or atomic register writes.
- **SPI Register Bit Alignment**: The `USR_MOSI` bit in `SPI_USER_REG` for the original ESP32 is at position 27. Misidentifying this as bit 28 (which is `USR_MISO`) disables the transmission phase, causing hardware transactions to fail silently.
- **Clock Stability**: While `SPI_CLK_EQU_SYSCLK` (80MHz) offers maximum throughput, it is highly sensitive to PCB parasitics. A 40MHz default using hardware dividers (`0x00001001`) provides a superior balance of speed and reliability for standard LCD modules.

**Action:**
- Always cross-reference the ESP32 Technical Reference Manual for exact bit positions in peripheral registers.
- Ensure `MCU_SEL=0` is used for pins requiring manual GPIO control via `W1TS`/`W1TC` registers.
- Prefer hardware clock dividers over raw bypass for 40MHz high-frequency SPI to improve signal stability.
