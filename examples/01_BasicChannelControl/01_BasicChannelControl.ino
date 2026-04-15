#include <Arduino.h>
#include <MAX14866.h>

// Hardware SPI on Nano: MOSI=D11, MISO=D12, SCK=D13
static const uint8_t PIN_LE = 4;
static const int8_t PIN_CLR = 10;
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
  cfg.beginSPI = true;
  return cfg;
}

MAX14866 mux(makeConfig());

void setup() {
  Serial.begin(115200);
  delay(50);

  mux.begin(true);  // All switches OFF at startup.
  Serial.println("MAX14866 basic channel control");
}

void loop() {
  mux.closeSwitch(0);  // SW0 ON
  Serial.println("SW0 ON");
  delay(500);

  mux.openSwitch(0);   // SW0 OFF
  Serial.println("SW0 OFF");
  delay(500);
}

