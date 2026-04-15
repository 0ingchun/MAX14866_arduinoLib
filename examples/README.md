# MAX14866 Examples

1. `01_BasicChannelControl`
Simple single-channel ON/OFF loop using SPI writes and immediate latch update.

2. `02_BatchLatchUpdate`
Demonstrates `setMask(..., false)` plus `latchNow()` to apply updates in one LE pulse.

3. `03_GlobalControl_CLR_SET`
Demonstrates asynchronous global control via `CLR` (all OFF) and `SET` (all ON).

4. `04_DaisyChain_2Devices`
Demonstrates two-device daisy-chain programming with `writeChainWords(...)`.

5. `05_SoftwareSPI_CustomPins`
Demonstrates software SPI (bit-bang) with user-selected GPIO pins.

6. `06_DIN_DOUT_Timing_Diagnostics`
Runs step-by-step diagnostics for DIN/DOUT echo, LE/CLR/SET timing flow, and multi-frequency SPI stability.

7. `07_2x8_MatrixRouting`
Adds an example-local helper for a `2 inputs -> 8 outputs` routing block.
Input A uses `SW0..SW7`, input B uses `SW8..SW15`, so the user-facing route
space is `8 x 8`: `route(aOut, bOut)`.

8. `08_Serial2MatrixDemo`
Interactive serial command demo for the same `2 inputs -> 8 outputs` block.
Supports additive `on a`, `on b`, `on ab`, point-open `off a`, `off b`,
`off ab`, plus `onall`, `offall`, and `status`.

## Notes

- Hardware-SPI examples assume Nano pins: `MOSI=D11`, `MISO=D12`, `SCK=D13`.
- The software-SPI example uses custom GPIO pins defined inside the sketch.
- Update `PIN_LE`, `PIN_CLR`, `PIN_SET` to match your board wiring.
- `06` diagnostics example expects `DOUT` to be connected to MCU MISO for echo checks.
- If `CLR/SET` are physically wired, drive them in firmware or tie them low externally.
- Per datasheet, avoid changing switch state during HV transmit bursts.
