## 2026-04-10 - Hardware Noise Filtering for ADC Efficiency
**Learning:**
- Hardware-level signal conditioning (e.g., 0.1µF decoupling capacitors) on analog lines reduces high-frequency noise at the source. This allows the CPU to use a simpler, faster polling loop without the need for expensive software-based averaging or jitter-reduction filters (like Kalman or Moving Average), which can save significant CPU cycles in high-frequency control loops.
- Powering analog sensors at the same voltage as the ADC reference (3.3V on ESP32) utilizes the full dynamic range of the ADC, preventing signal clipping and the need for software range-checking or normalization.

**Action:**
- Prioritize hardware-level noise filtering for analog sensors to minimize software overhead.
- Ensure sensor supply voltage matches ADC reference to maximize resolution and efficiency.
