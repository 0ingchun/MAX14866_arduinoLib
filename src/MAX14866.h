#pragma once

#include <Arduino.h>
#include <SPI.h>

class MAX14866 {
 public:
  static constexpr uint8_t kChannelCount = 16;
  static constexpr uint16_t kAllOffMask = 0x0000;
  static constexpr uint16_t kAllOnMask = 0xFFFF;
  static constexpr int8_t kNoPin = -1;

  struct Config {
    uint8_t pinLE;
    int8_t pinCLR = kNoPin;
    int8_t pinSET = kNoPin;
    SPIClass* spi = &SPI;
    bool useSoftwareSPI = false;
    int8_t pinMOSI = kNoPin;
    int8_t pinMISO = kNoPin;
    int8_t pinSCK = kNoPin;
    uint16_t softSpiHalfPeriodUs = 0;
    uint32_t spiClockHz = 10000000UL;
    uint8_t spiBitOrder = MSBFIRST;
    uint8_t spiDataMode = SPI_MODE0;
    bool beginSPI = true;
  };

  explicit MAX14866(const Config& cfg);

  bool begin(bool allOffOnStart = true);
  void end();

  bool isValidChannel(uint8_t channel) const;
  bool getSwitch(uint8_t channel) const;
  uint16_t getShadowState() const;

  bool setSwitch(uint8_t channel, bool on, bool updateNow = true);
  bool openSwitch(uint8_t channel, bool updateNow = true);
  bool closeSwitch(uint8_t channel, bool updateNow = true);
  bool toggleSwitch(uint8_t channel, bool updateNow = true);

  void setMask(uint16_t mask, bool updateNow = true);
  void openAll(bool updateNow = true);
  void closeAll(bool updateNow = true);
  void setSpiClockHz(uint32_t hz);
  uint32_t getSpiClockHz() const;

  // Shifts one 16-bit word (MSB first). The returned value is the word shifted
  // out on DOUT during this transfer.
  uint16_t shiftWord(uint16_t dataWord);

  void latchNow();
  void setLE(bool high);
  void pulseLE();

  bool globalClear(bool syncShadow = true);
  bool globalSet(bool syncShadow = true);

  // Low-level access to assert/deassert CLR and SET together.
  // CLR dominates when both are high.
  bool pulseControlPins(bool clrHigh, bool setHigh, bool syncShadow = true);

  // Daisy-chain helper:
  // words[0] must be the furthest device from MCU DIN,
  // words[count-1] is the nearest.
  static void writeChainWords(
      SPIClass& spi,
      uint8_t lePin,
      const uint16_t* words,
      size_t count,
      uint32_t spiClockHz = 10000000UL,
      uint8_t spiBitOrder = MSBFIRST,
      uint8_t spiDataMode = SPI_MODE0);

 private:
  Config cfg_;
  bool began_ = false;
  uint16_t shadowState_ = kAllOffMask;

  bool usingSoftwareSPI() const;
  uint8_t transferByteSoftwareSPI(uint8_t dataByte) const;
  void softwareSpiDelay() const;
  SPISettings spiSettings() const;
};
