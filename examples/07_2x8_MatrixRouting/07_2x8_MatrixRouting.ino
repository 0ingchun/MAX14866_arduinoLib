#include <Arduino.h>
#include <MAX14866.h>
#include <SPI.h>

#include "HvSwitchMatrix2x8.h"

// Example wiring for ESP32 custom hardware SPI:
static const int8_t PIN_MOSI = 11;
static const int8_t PIN_MISO = 13;
static const int8_t PIN_SCK = 12;
static const uint8_t PIN_LE = 14;
static const int8_t PIN_CLR = 15;
static const int8_t PIN_SET = 16;

MAX14866::Config makeConfig() {
  MAX14866::Config cfg;
  cfg.pinLE = PIN_LE;
  cfg.pinCLR = PIN_CLR;
  cfg.pinSET = PIN_SET;
  cfg.spi = &SPI;
  cfg.pinMOSI = PIN_MOSI;
  cfg.pinMISO = PIN_MISO;
  cfg.pinSCK = PIN_SCK;
  cfg.spiClockHz = 1000000UL;
  cfg.spiBitOrder = MSBFIRST;
  cfg.spiDataMode = SPI_MODE0;
  cfg.beginSPI = true;
  return cfg;
}

MAX14866 mux(makeConfig());
HvSwitchMatrix2x8 matrix(mux);

void printState(const char* label) {
  const uint16_t echo = matrix.rawMux().shiftWord(0x0000);
  Serial.print(label);
  Serial.print(" mask=0x");
  Serial.print(matrix.getMask(), HEX);
  Serial.print(" echo=0x");
  Serial.println(echo, HEX);
}

void setup() {
  Serial.begin(115200);
  delay(200);

  if (!mux.begin(true)) {
    Serial.println("MAX14866 begin failed");
    while (true) {
      delay(1000);
    }
  }

  Serial.println("MAX14866 2x8 matrix routing example");

  matrix.route(3, 5);
  printState("R(3,5)");
  delay(1000);

  matrix.connect(HvSwitchMatrix2x8::Input::A, 1);
  printState("A->1");
  delay(1000);

  matrix.connect(HvSwitchMatrix2x8::Input::B, 6);
  printState("B->6");
  delay(1000);

  matrix.pair(2);
  printState("PAIR2");
  delay(1000);

  matrix.openAll();
  printState("ALL_OFF");
}

void loop() {
  for (uint8_t aOut = 0; aOut < HvSwitchMatrix2x8::kColCount; ++aOut) {
    const uint8_t bOut = static_cast<uint8_t>(HvSwitchMatrix2x8::kColCount - 1U - aOut);
    matrix.route(aOut, bOut);
    Serial.print("ROUTE(");
    Serial.print(aOut);
    Serial.print(",");
    Serial.print(bOut);
    Serial.print(") mask=0x");
    Serial.println(matrix.getMask(), HEX);
    delay(500);
  }

  matrix.openAll();
  Serial.println("ALL_OFF");
  delay(1000);
}
