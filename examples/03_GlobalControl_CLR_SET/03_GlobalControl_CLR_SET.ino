#include <Arduino.h>
#include <MAX14866.h>

// This example demonstrates asynchronous global controls:
// - CLR high pulse -> all OFF
// - SET high pulse -> all ON
// Datasheet: CLR dominates over SET if both are high.
static const uint8_t PIN_LE = 7;
static const int8_t PIN_CLR = 8;
static const int8_t PIN_SET = 9;

MAX14866::Config makeConfig() {
  MAX14866::Config cfg;
  cfg.pinLE = PIN_LE;
  cfg.pinCLR = PIN_CLR;
  cfg.pinSET = PIN_SET;
  cfg.spi = &SPI;
  cfg.spiClockHz = 4000000UL;
  cfg.spiBitOrder = MSBFIRST;
  cfg.spiDataMode = SPI_MODE0;
  return cfg;
}

MAX14866 mux(makeConfig());

void setup() {
  Serial.begin(115200);
  delay(50);
  mux.begin(true);

  Serial.println("MAX14866 global CLR/SET demo");
}

void loop() {
  if (mux.globalSet(true)) {
    Serial.println("Global SET -> all ON");
  } else {
    Serial.println("Global SET failed (check SET pin wiring)");
  }
  delay(1000);

  if (mux.globalClear(true)) {
    Serial.println("Global CLR -> all OFF");
  } else {
    Serial.println("Global CLR failed (check CLR pin wiring)");
  }
  delay(1000);
}

