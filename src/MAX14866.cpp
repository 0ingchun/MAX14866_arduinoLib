#include "MAX14866.h"

MAX14866::MAX14866(const Config& cfg) : cfg_(cfg) {}

bool MAX14866::begin(bool allOffOnStart) {
  if (usingSoftwareSPI()) {
    if (cfg_.pinMOSI < 0 || cfg_.pinSCK < 0) {
      began_ = false;
      return false;
    }

    pinMode(static_cast<uint8_t>(cfg_.pinMOSI), OUTPUT);
    pinMode(static_cast<uint8_t>(cfg_.pinSCK), OUTPUT);
    if (cfg_.pinMISO >= 0) {
      pinMode(static_cast<uint8_t>(cfg_.pinMISO), INPUT);
    }

    const bool cpol = (cfg_.spiDataMode == SPI_MODE2) || (cfg_.spiDataMode == SPI_MODE3);
    digitalWrite(static_cast<uint8_t>(cfg_.pinSCK), cpol ? HIGH : LOW);
    digitalWrite(static_cast<uint8_t>(cfg_.pinMOSI), LOW);
  } else if (cfg_.beginSPI && cfg_.spi != nullptr) {
#if defined(ARDUINO_ARCH_ESP32)
    if (cfg_.pinSCK >= 0 || cfg_.pinMISO >= 0 || cfg_.pinMOSI >= 0) {
      cfg_.spi->begin(cfg_.pinSCK, cfg_.pinMISO, cfg_.pinMOSI, kNoPin);
    } else {
      cfg_.spi->begin();
    }
#else
    cfg_.spi->begin();
#endif
  } else if (cfg_.spi == nullptr) {
    began_ = false;
    return false;
  }

  // Configure control pins after SPI begin to avoid SS pin side effects
  // (for example on AVR Nano D10 used as CLR/SET).
  pinMode(cfg_.pinLE, OUTPUT);
  digitalWrite(cfg_.pinLE, HIGH);

  if (cfg_.pinCLR >= 0) {
    pinMode(static_cast<uint8_t>(cfg_.pinCLR), OUTPUT);
    digitalWrite(static_cast<uint8_t>(cfg_.pinCLR), LOW);
  }

  if (cfg_.pinSET >= 0) {
    pinMode(static_cast<uint8_t>(cfg_.pinSET), OUTPUT);
    digitalWrite(static_cast<uint8_t>(cfg_.pinSET), LOW);
  }

  began_ = true;

  if (allOffOnStart) {
    if (!globalClear(true)) {
      setMask(kAllOffMask, true);
    }
  } else {
    setMask(shadowState_, true);
  }

  return true;
}

void MAX14866::end() {
  if (!usingSoftwareSPI() && cfg_.beginSPI && cfg_.spi != nullptr) {
    cfg_.spi->end();
  }
  began_ = false;
}

bool MAX14866::isValidChannel(uint8_t channel) const {
  return channel < kChannelCount;
}

bool MAX14866::getSwitch(uint8_t channel) const {
  if (!isValidChannel(channel)) {
    return false;
  }
  return (shadowState_ >> channel) & 0x1U;
}

uint16_t MAX14866::getShadowState() const {
  return shadowState_;
}

bool MAX14866::setSwitch(uint8_t channel, bool on, bool updateNow) {
  if (!isValidChannel(channel)) {
    return false;
  }

  const uint16_t bit = static_cast<uint16_t>(1U << channel);
  if (on) {
    shadowState_ |= bit;
  } else {
    shadowState_ &= static_cast<uint16_t>(~bit);
  }

  shiftWord(shadowState_);
  if (updateNow) {
    latchNow();
  }

  return true;
}

bool MAX14866::openSwitch(uint8_t channel, bool updateNow) {
  return setSwitch(channel, false, updateNow);
}

bool MAX14866::closeSwitch(uint8_t channel, bool updateNow) {
  return setSwitch(channel, true, updateNow);
}

bool MAX14866::toggleSwitch(uint8_t channel, bool updateNow) {
  if (!isValidChannel(channel)) {
    return false;
  }
  return setSwitch(channel, !getSwitch(channel), updateNow);
}

void MAX14866::setMask(uint16_t mask, bool updateNow) {
  shadowState_ = mask;
  shiftWord(shadowState_);
  if (updateNow) {
    latchNow();
  }
}

void MAX14866::openAll(bool updateNow) {
  setMask(kAllOffMask, updateNow);
}

void MAX14866::closeAll(bool updateNow) {
  setMask(kAllOnMask, updateNow);
}

void MAX14866::setSpiClockHz(uint32_t hz) {
  if (hz == 0) {
    return;
  }
  cfg_.spiClockHz = hz;
}

uint32_t MAX14866::getSpiClockHz() const {
  return cfg_.spiClockHz;
}

uint16_t MAX14866::shiftWord(uint16_t dataWord) {
  if (!began_) {
    return 0;
  }

  if (usingSoftwareSPI()) {
    const uint8_t rxMSB = transferByteSoftwareSPI(static_cast<uint8_t>((dataWord >> 8) & 0xFFU));
    const uint8_t rxLSB = transferByteSoftwareSPI(static_cast<uint8_t>(dataWord & 0xFFU));
    return static_cast<uint16_t>((static_cast<uint16_t>(rxMSB) << 8) | rxLSB);
  }

  if (cfg_.spi == nullptr) {
    return 0;
  }

  cfg_.spi->beginTransaction(spiSettings());
  const uint8_t rxMSB = cfg_.spi->transfer(static_cast<uint8_t>((dataWord >> 8) & 0xFFU));
  const uint8_t rxLSB = cfg_.spi->transfer(static_cast<uint8_t>(dataWord & 0xFFU));
  cfg_.spi->endTransaction();

  return static_cast<uint16_t>((static_cast<uint16_t>(rxMSB) << 8) | rxLSB);
}

void MAX14866::latchNow() {
  if (!began_) {
    return;
  }

  digitalWrite(cfg_.pinLE, LOW);
  delayMicroseconds(1);
  digitalWrite(cfg_.pinLE, HIGH);
}

void MAX14866::setLE(bool high) {
  if (!began_) {
    return;
  }
  digitalWrite(cfg_.pinLE, high ? HIGH : LOW);
}

void MAX14866::pulseLE() {
  latchNow();
}

bool MAX14866::globalClear(bool syncShadow) {
  return pulseControlPins(true, false, syncShadow);
}

bool MAX14866::globalSet(bool syncShadow) {
  return pulseControlPins(false, true, syncShadow);
}

bool MAX14866::pulseControlPins(bool clrHigh, bool setHigh, bool syncShadow) {
  if (!began_) {
    return false;
  }

  if (clrHigh && cfg_.pinCLR < 0) {
    return false;
  }
  if (setHigh && cfg_.pinSET < 0) {
    return false;
  }

  if (clrHigh) {
    digitalWrite(static_cast<uint8_t>(cfg_.pinCLR), HIGH);
  }
  if (setHigh) {
    digitalWrite(static_cast<uint8_t>(cfg_.pinSET), HIGH);
  }

  delayMicroseconds(1);

  if (clrHigh) {
    digitalWrite(static_cast<uint8_t>(cfg_.pinCLR), LOW);
  }
  if (setHigh) {
    digitalWrite(static_cast<uint8_t>(cfg_.pinSET), LOW);
  }

  if (syncShadow) {
    if (clrHigh) {
      shadowState_ = kAllOffMask;
    } else if (setHigh) {
      shadowState_ = kAllOnMask;
    }

    // CLR/SET update only the latch, not the serial shift register.
    // Keep the internal register aligned with the software shadow so that
    // a later LE pulse or DOUT readback reflects the same state.
    shiftWord(shadowState_);
  }

  return true;
}

void MAX14866::writeChainWords(
    SPIClass& spi,
    uint8_t lePin,
    const uint16_t* words,
    size_t count,
    uint32_t spiClockHz,
    uint8_t spiBitOrder,
    uint8_t spiDataMode) {
  if (words == nullptr || count == 0) {
    return;
  }

  digitalWrite(lePin, HIGH);

  spi.beginTransaction(SPISettings(spiClockHz, spiBitOrder, spiDataMode));
  for (size_t i = 0; i < count; ++i) {
    const uint16_t word = words[i];
    spi.transfer(static_cast<uint8_t>((word >> 8) & 0xFFU));
    spi.transfer(static_cast<uint8_t>(word & 0xFFU));
  }
  spi.endTransaction();

  digitalWrite(lePin, LOW);
  delayMicroseconds(1);
  digitalWrite(lePin, HIGH);
}

SPISettings MAX14866::spiSettings() const {
  return SPISettings(cfg_.spiClockHz, cfg_.spiBitOrder, cfg_.spiDataMode);
}

uint8_t MAX14866::transferByteSoftwareSPI(uint8_t dataByte) const {
  if (cfg_.pinMOSI < 0 || cfg_.pinSCK < 0) {
    return 0;
  }

  const bool cpol = (cfg_.spiDataMode == SPI_MODE2) || (cfg_.spiDataMode == SPI_MODE3);
  const bool cpha = (cfg_.spiDataMode == SPI_MODE1) || (cfg_.spiDataMode == SPI_MODE3);
  const uint8_t pinMosi = static_cast<uint8_t>(cfg_.pinMOSI);
  const uint8_t pinSck = static_cast<uint8_t>(cfg_.pinSCK);
  uint8_t rxByte = 0;

  digitalWrite(pinSck, cpol ? HIGH : LOW);

  for (uint8_t i = 0; i < 8; ++i) {
    const uint8_t bitIndex = (cfg_.spiBitOrder == LSBFIRST) ? i : static_cast<uint8_t>(7U - i);
    const bool txBit = ((dataByte >> bitIndex) & 0x01U) != 0;
    bool rxBit = false;

    if (!cpha) {
      digitalWrite(pinMosi, txBit ? HIGH : LOW);
      softwareSpiDelay();
      digitalWrite(pinSck, cpol ? LOW : HIGH);  // Leading edge.
      if (cfg_.pinMISO >= 0) {
        rxBit = (digitalRead(static_cast<uint8_t>(cfg_.pinMISO)) == HIGH);
      }
      digitalWrite(pinSck, cpol ? HIGH : LOW);  // Trailing edge.
      softwareSpiDelay();
    } else {
      digitalWrite(pinSck, cpol ? LOW : HIGH);  // Leading edge.
      digitalWrite(pinMosi, txBit ? HIGH : LOW);
      softwareSpiDelay();
      digitalWrite(pinSck, cpol ? HIGH : LOW);  // Trailing edge.
      softwareSpiDelay();
      if (cfg_.pinMISO >= 0) {
        rxBit = (digitalRead(static_cast<uint8_t>(cfg_.pinMISO)) == HIGH);
      }
    }

    if (rxBit) {
      rxByte |= static_cast<uint8_t>(1U << bitIndex);
    }
  }

  return rxByte;
}

bool MAX14866::usingSoftwareSPI() const {
  return cfg_.useSoftwareSPI;
}

void MAX14866::softwareSpiDelay() const {
  if (cfg_.softSpiHalfPeriodUs > 0) {
    delayMicroseconds(cfg_.softSpiHalfPeriodUs);
  }
}
