#include <Arduino.h>
#include <MAX14866.h>

// Software SPI (bit-bang) example: use any GPIO pins.
// Connect:
// SW_MOSI -> MAX14866 DIN
// SW_SCK  -> MAX14866 CLK
// SW_MISO -> MAX14866 DOUT (optional, can leave unconnected)
static const uint8_t PIN_LE = 7;
static const int8_t PIN_CLR = 8;
static const int8_t PIN_SET = 9;

static const int8_t SW_MOSI = 4;
static const int8_t SW_SCK = 5;
static const int8_t SW_MISO = MAX14866::kNoPin;  // set to a pin if DOUT is wired

MAX14866::Config makeConfig() {
  MAX14866::Config cfg;
  cfg.pinLE = PIN_LE;
  cfg.pinCLR = PIN_CLR;
  cfg.pinSET = PIN_SET;

  cfg.useSoftwareSPI = true;
  cfg.pinMOSI = SW_MOSI;
  cfg.pinSCK = SW_SCK;
  cfg.pinMISO = SW_MISO;
  cfg.spiBitOrder = MSBFIRST;
  cfg.spiDataMode = SPI_MODE0;
  cfg.softSpiHalfPeriodUs = 1;  // Increase for slower SPI if needed.

  return cfg;
}

MAX14866 mux(makeConfig());

void setup() {
  Serial.begin(115200);
  delay(50);

  if (!mux.begin(true)) {
    Serial.println("MAX14866 begin failed (check software SPI pin config)");
    while (true) {
      delay(1000);
    }
  }

  Serial.println("MAX14866 software SPI demo");
}

void loop() {
  for (uint8_t ch = 0; ch < MAX14866::kChannelCount; ++ch) {
    mux.openAll(false);
    mux.closeSwitch(ch, false);
    mux.latchNow();

    Serial.print("Channel ON: ");
    Serial.println(ch);
    delay(250);
  }
}

