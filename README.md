# MAX14866 Arduino Driver

Arduino/PlatformIO driver for **MAX14866** (16-channel high-voltage SPST analog switch).

## What This Library Covers

- 16-channel independent control (`SW0..SW15`) via 16-bit SPI word
- Latch control with `LE` (`latchNow`, `setLE`, `pulseLE`)
- Asynchronous global control with `CLR`/`SET`
- DOUT readback (`shiftWord` return value)
- Daisy-chain write helper (`writeChainWords`)
- Hardware SPI and Software SPI (bit-bang) support

## Datasheet Alignment (Key Rules)

- DIN is shifted in **MSB-first** on **CLK rising edge**
- DOUT reflects DIN delayed by 16 clock cycles
- `LE` high freezes output state, `LE` low pulse updates latch
- `CLR` and `SET` are asynchronous global controls, `CLR` dominates
- Do not change switch state during HV transmit bursts

## Pin Naming Reminder

For each channel `x`, switch path is **COMx <-> NOx** when ON.

- `closeSwitch(x)` = ON (connect COMx to NOx)
- `openSwitch(x)` = OFF (disconnect COMx and NOx)

## Quick Start (Hardware SPI)

```cpp
#include <MAX14866.h>

MAX14866::Config cfg;
cfg.pinLE = 4;
cfg.pinCLR = 10;   // use kNoPin if not wired
cfg.pinSET = 9;    // use kNoPin if not wired
cfg.spi = &SPI;
cfg.pinMOSI = 11;  // optional on ESP32 custom hardware SPI pins
cfg.pinMISO = 13;  // optional on ESP32 custom hardware SPI pins
cfg.pinSCK = 12;   // optional on ESP32 custom hardware SPI pins
cfg.spiClockHz = 8000000UL;
cfg.spiBitOrder = MSBFIRST;
cfg.spiDataMode = SPI_MODE0;
cfg.beginSPI = true;

MAX14866 mux(cfg);

void setup() {
  mux.begin(true);      // power-up safe state: all OFF
  mux.closeSwitch(0);   // CH0 ON
  mux.openSwitch(0);    // CH0 OFF
}
```

## Quick Start (Software SPI)

```cpp
#include <MAX14866.h>

MAX14866::Config cfg;
cfg.pinLE = 4;
cfg.pinCLR = 10;
cfg.pinSET = 9;

cfg.useSoftwareSPI = true;
cfg.pinMOSI = 6;
cfg.pinMISO = 7;                 // or kNoPin if DOUT not connected
cfg.pinSCK = 8;
cfg.spiBitOrder = MSBFIRST;
cfg.spiDataMode = SPI_MODE0;
cfg.softSpiHalfPeriodUs = 1;     // larger = slower

MAX14866 mux(cfg);
```

## API Summary

- `begin(allOffOnStart)` / `end()`
- `setSwitch(channel, on, updateNow)`
- `openSwitch(channel, updateNow)` / `closeSwitch(channel, updateNow)` / `toggleSwitch(channel, updateNow)`
- `setMask(mask, updateNow)` / `openAll(updateNow)` / `closeAll(updateNow)`
- `setSpiClockHz(hz)` / `getSpiClockHz()`
- `shiftWord(dataWord)` -> `uint16_t` (DOUT readback)
- `latchNow()` / `setLE(high)` / `pulseLE()`
- `globalClear(syncShadow)` / `globalSet(syncShadow)` / `pulseControlPins(...)`
- `writeChainWords(...)` (static helper)

When `syncShadow=true`, `globalClear()` and `globalSet()` also realign the
device shift register with the internal shadow state so that later `pulseLE()`
or `shiftWord(0x0000)` readback stays consistent with the software state.

## Examples

See [examples/README.md](examples/README.md):

- `01_BasicChannelControl`
- `02_BatchLatchUpdate`
- `03_GlobalControl_CLR_SET`
- `04_DaisyChain_2Devices`
- `05_SoftwareSPI_CustomPins`
- `06_DIN_DOUT_Timing_Diagnostics`

## Troubleshooting

- If behavior is unstable, first run `06_DIN_DOUT_Timing_Diagnostics`.
- On ESP32, you can pass `pinMOSI` / `pinMISO` / `pinSCK` even in hardware SPI
  mode and keep `beginSPI=true`; the library will call `SPI.begin(...)` with
  those custom pins for you.
- If board wiring includes `CLR`/`SET`, do not leave them floating.
- If you disable `CLR`/`SET` in code (`kNoPin`), tie chip pins low in hardware.
- Remove LED/probe loading from digital lines (`DIN/CLK/LE/DOUT`) during debug.
- Verify common GND and local bypass capacitors on `VDD` and `VCC`.

## Datasheet Copy In This Library

The original PDF is included under:

- `docs/MAX14866_datasheet.pdf`
