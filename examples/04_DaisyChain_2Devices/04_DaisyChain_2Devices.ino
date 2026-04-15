#include <Arduino.h>
#include <MAX14866.h>
#include <SPI.h>

// Two MAX14866 devices in daisy chain.
// Wiring:
// MCU MOSI -> DIN (nearest chip)
// DOUT (nearest chip) -> DIN (furthest chip)
// Shared pins on both chips: CLK, LE, CLR, SET
static const uint8_t PIN_LE = 7;
static const int8_t PIN_CLR = 8;
static const int8_t PIN_SET = 9;

void pulsePin(int8_t pin) {
  if (pin < 0) {
    return;
  }
  digitalWrite(static_cast<uint8_t>(pin), HIGH);
  delayMicroseconds(1);
  digitalWrite(static_cast<uint8_t>(pin), LOW);
}

void setup() {
  Serial.begin(115200);
  delay(50);

  pinMode(PIN_LE, OUTPUT);
  digitalWrite(PIN_LE, HIGH);

  pinMode(static_cast<uint8_t>(PIN_CLR), OUTPUT);
  pinMode(static_cast<uint8_t>(PIN_SET), OUTPUT);
  digitalWrite(static_cast<uint8_t>(PIN_CLR), LOW);
  digitalWrite(static_cast<uint8_t>(PIN_SET), LOW);

  SPI.begin();

  // Clear all channels on both devices.
  pulsePin(PIN_CLR);

  Serial.println("MAX14866 daisy-chain demo (2 devices)");
}

void loop() {
  static uint8_t ch = 0;

  uint16_t nearWord = 0;
  uint16_t farWord = 0;

  // Move one active channel on each device (offset by 8).
  nearWord = static_cast<uint16_t>(1U << ch);
  farWord = static_cast<uint16_t>(1U << ((ch + 8) % 16));

  // Important order:
  // words[0] = furthest from MCU DIN
  // words[1] = nearest to MCU DIN
  const uint16_t words[2] = {farWord, nearWord};
  MAX14866::writeChainWords(SPI, PIN_LE, words, 2, 8000000UL, MSBFIRST, SPI_MODE0);

  Serial.print("Near mask: 0x");
  Serial.print(nearWord, HEX);
  Serial.print(" Far mask: 0x");
  Serial.println(farWord, HEX);

  ch = static_cast<uint8_t>((ch + 1) % 16);
  delay(400);
}

