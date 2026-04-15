#include <Arduino.h>
#include <MAX14866.h>

static const uint8_t PIN_LE = 7;
static const int8_t PIN_CLR = 8;
static const int8_t PIN_SET = 9;

MAX14866::Config makeConfig() {
  MAX14866::Config cfg;
  cfg.pinLE = PIN_LE;
  cfg.pinCLR = PIN_CLR;
  cfg.pinSET = PIN_SET;
  cfg.spi = &SPI;
  cfg.spiClockHz = 8000000UL;
  cfg.spiBitOrder = MSBFIRST;
  cfg.spiDataMode = SPI_MODE0;
  return cfg;
}

MAX14866 mux(makeConfig());

static const uint16_t kPatterns[] = {
    0x0001,  // SW0 on
    0x0003,  // SW0..1 on
    0x0007,  // SW0..2 on
    0x000F,  // SW0..3 on
    0x00FF,  // SW0..7 on
    0x0F0F,  // group pattern
    0x5555,  // alternating
    0xAAAA,  // alternating
    0x0000   // all off
};

void setup() {
  Serial.begin(115200);
  delay(50);
  mux.begin(true);

  Serial.println("MAX14866 batch + latchNow demo");
  Serial.println("Shift new masks with updateNow=false, then pulse LE once.");
}

void loop() {
  for (size_t i = 0; i < sizeof(kPatterns) / sizeof(kPatterns[0]); ++i) {
    const uint16_t mask = kPatterns[i];

    // Load shift register only, do not update outputs yet.
    mux.setMask(mask, false);

    // One LE pulse applies the full 16-bit state at once.
    mux.latchNow();

    Serial.print("Applied mask: 0x");
    Serial.println(mask, HEX);
    delay(500);
  }
}

