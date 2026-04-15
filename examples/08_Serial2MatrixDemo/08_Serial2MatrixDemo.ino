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

namespace {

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
String serialLine;

bool parseOneBasedIndex(const String& token, uint8_t& zeroBasedIndex) {
  const int value = token.toInt();
  if (value < 1 || value > 8) {
    return false;
  }
  zeroBasedIndex = static_cast<uint8_t>(value - 1);
  return true;
}

String activeList(uint8_t mask, char prefix) {
  String text;
  for (uint8_t i = 0; i < 8; ++i) {
    if ((mask & (1U << i)) == 0) {
      continue;
    }
    if (!text.isEmpty()) {
      text += ',';
    }
    text += prefix;
    text += String(i + 1);
  }
  if (text.isEmpty()) {
    text = "-";
  }
  return text;
}

void printPrompt() {
  Serial.println("> ready");
}

void printMaskState(const char* label) {
  const uint16_t mask = matrix.getMask();
  const uint8_t aMask = static_cast<uint8_t>(mask & 0x00FFU);
  const uint8_t bMask = static_cast<uint8_t>((mask >> 8) & 0x00FFU);
  const String aText = activeList(aMask, 'A');
  const String bText = activeList(bMask, 'B');

  Serial.printf("%s mask=0x%04X A[%s] B[%s]\n",
                label,
                mask,
                aText.c_str(),
                bText.c_str());
}

void printHelp() {
  Serial.println("Commands:");
  Serial.println("  help");
  Serial.println("  status");
  Serial.println("  offall                -> open all switches");
  Serial.println("  onall                 -> close all switches");
  Serial.println("  on ab <1-8> <1-8>    -> close one AB point");
  Serial.println("  on a <1-8>           -> close one A switch");
  Serial.println("  on b <1-8>           -> close one B switch");
  Serial.println("  off a                -> open all A switches");
  Serial.println("  off b                -> open all B switches");
  Serial.println("  off ab <1-8> <1-8>   -> open one AB point");
  Serial.println("  off a <1-8>          -> open a specific A output");
  Serial.println("  off b <1-8>          -> open a specific B output");
}

void printStatus() {
  printMaskState("STATUS");
}

void handleOffAll() {
  matrix.openAll();
  printMaskState("OFF ALL");
}

void handleOnAll() {
  matrix.closeAll();
  printMaskState("ON ALL");
}

void handleAbOn(uint8_t aIdx, uint8_t bIdx) {
  matrix.close(HvSwitchMatrix2x8::Input::A, aIdx);
  matrix.close(HvSwitchMatrix2x8::Input::B, bIdx);
  const String label = "ON AB(" + String(aIdx + 1) + "," + String(bIdx + 1) + ")";
  printMaskState(label.c_str());
}

void handleSpecificOn(HvSwitchMatrix2x8::Input input, uint8_t idx) {
  matrix.close(input, idx);
  const String label = "ON " +
                       String(input == HvSwitchMatrix2x8::Input::A ? 'A' : 'B') +
                       String(idx + 1);
  printMaskState(label.c_str());
}

void handleInputOff(HvSwitchMatrix2x8::Input input) {
  matrix.disconnect(input);
  const String label = "OFF " + String(input == HvSwitchMatrix2x8::Input::A ? 'A' : 'B');
  printMaskState(label.c_str());
}

void handleSpecificOff(HvSwitchMatrix2x8::Input input, uint8_t idx) {
  matrix.open(input, idx);
  const String label = "OFF " +
                       String(input == HvSwitchMatrix2x8::Input::A ? 'A' : 'B') +
                       String(idx + 1);
  printMaskState(label.c_str());
}

void handleSpecificAbOff(uint8_t aIdx, uint8_t bIdx) {
  matrix.open(HvSwitchMatrix2x8::Input::A, aIdx);
  matrix.open(HvSwitchMatrix2x8::Input::B, bIdx);
  const String label = "OFF AB(" + String(aIdx + 1) + "," + String(bIdx + 1) + ")";
  printMaskState(label.c_str());
}

void handleCommand(String line) {
  line.trim();
  if (line.isEmpty()) {
    return;
  }

  Serial.printf("CMD %s\n", line.c_str());

  const int firstSpace = line.indexOf(' ');
  const String cmd = (firstSpace < 0 ? line : line.substring(0, firstSpace));
  const String rest = (firstSpace < 0 ? "" : line.substring(firstSpace + 1));

  if (cmd.equalsIgnoreCase("help")) {
    printHelp();
    return;
  }

  if (cmd.equalsIgnoreCase("status")) {
    printStatus();
    return;
  }

  if (cmd.equalsIgnoreCase("offall")) {
    handleOffAll();
    return;
  }

  if (cmd.equalsIgnoreCase("onall")) {
    handleOnAll();
    return;
  }

  if (cmd.equalsIgnoreCase("off")) {
    const int split = rest.indexOf(' ');
    const String target = (split < 0 ? rest : rest.substring(0, split));
    const String indexToken = (split < 0 ? "" : rest.substring(split + 1));

    if (target.equalsIgnoreCase("ab")) {
      const int argSplit = indexToken.indexOf(' ');
      if (argSplit < 0) {
        Serial.println("ERR usage: off ab <1-8> <1-8>");
        return;
      }
      const String aToken = indexToken.substring(0, argSplit);
      const String bToken = indexToken.substring(argSplit + 1);
      uint8_t aIdx = 0;
      uint8_t bIdx = 0;
      if (!parseOneBasedIndex(aToken, aIdx) || !parseOneBasedIndex(bToken, bIdx)) {
        Serial.println("ERR usage: off ab <1-8> <1-8>");
        return;
      }
      handleSpecificAbOff(aIdx, bIdx);
      return;
    }

    if (target.equalsIgnoreCase("a")) {
      if (indexToken.isEmpty()) {
        handleInputOff(HvSwitchMatrix2x8::Input::A);
        return;
      }
      uint8_t idx = 0;
      if (!parseOneBasedIndex(indexToken, idx)) {
        Serial.println("ERR usage: off a [1-8]");
        return;
      }
      handleSpecificOff(HvSwitchMatrix2x8::Input::A, idx);
      return;
    }

    if (target.equalsIgnoreCase("b")) {
      if (indexToken.isEmpty()) {
        handleInputOff(HvSwitchMatrix2x8::Input::B);
        return;
      }
      uint8_t idx = 0;
      if (!parseOneBasedIndex(indexToken, idx)) {
        Serial.println("ERR usage: off b [1-8]");
        return;
      }
      handleSpecificOff(HvSwitchMatrix2x8::Input::B, idx);
      return;
    }

    Serial.println("ERR usage: off ab <1-8> <1-8> | off a|b [1-8]");
    return;
  }

  if (cmd.equalsIgnoreCase("on")) {
    const int split = rest.indexOf(' ');
    if (split < 0) {
      Serial.println("ERR usage: on ab <1-8> <1-8> | on a <1-8> | on b <1-8>");
      return;
    }

    const String target = rest.substring(0, split);
    const String args = rest.substring(split + 1);

    if (target.equalsIgnoreCase("ab")) {
      const int argSplit = args.indexOf(' ');
      if (argSplit < 0) {
        Serial.println("ERR usage: on ab <1-8> <1-8>");
        return;
      }
      const String aToken = args.substring(0, argSplit);
      const String bToken = args.substring(argSplit + 1);
      uint8_t aIdx = 0;
      uint8_t bIdx = 0;
      if (!parseOneBasedIndex(aToken, aIdx) || !parseOneBasedIndex(bToken, bIdx)) {
        Serial.println("ERR usage: on ab <1-8> <1-8>");
        return;
      }
      handleAbOn(aIdx, bIdx);
      return;
    }

    if (target.equalsIgnoreCase("a")) {
      uint8_t idx = 0;
      if (!parseOneBasedIndex(args, idx)) {
        Serial.println("ERR usage: on a <1-8>");
        return;
      }
      handleSpecificOn(HvSwitchMatrix2x8::Input::A, idx);
      return;
    }

    if (target.equalsIgnoreCase("b")) {
      uint8_t idx = 0;
      if (!parseOneBasedIndex(args, idx)) {
        Serial.println("ERR usage: on b <1-8>");
        return;
      }
      handleSpecificOn(HvSwitchMatrix2x8::Input::B, idx);
      return;
    }

    Serial.println("ERR usage: on ab <1-8> <1-8> | on a <1-8> | on b <1-8>");
    return;
  }

  Serial.println("ERR unknown command, type help");
}

void pollSerial() {
  while (Serial.available() > 0) {
    const char ch = static_cast<char>(Serial.read());
    if (ch == '\r') {
      continue;
    }
    if (ch == '\n') {
      handleCommand(serialLine);
      serialLine = "";
      printPrompt();
      continue;
    }
    serialLine += ch;
    if (serialLine.length() > 80) {
      serialLine = "";
      Serial.println("ERR line too long");
      printPrompt();
    }
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);

  if (!mux.begin(true)) {
    Serial.println("MAX14866 Serial2MatrixDemo begin failed");
    while (true) {
      delay(1000);
    }
  }

  Serial.println();
  Serial.println("MAX14866 Serial2MatrixDemo");
  Serial.printf("Pins MOSI=%d MISO=%d SCK=%d LE=%u CLR=%d SET=%d\n",
                PIN_MOSI,
                PIN_MISO,
                PIN_SCK,
                PIN_LE,
                PIN_CLR,
                PIN_SET);
  printHelp();
  handleOffAll();
  printPrompt();
}

void loop() {
  pollSerial();
  delay(2);
}
