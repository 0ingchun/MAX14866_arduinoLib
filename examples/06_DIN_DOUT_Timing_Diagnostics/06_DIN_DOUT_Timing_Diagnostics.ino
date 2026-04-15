#include <Arduino.h>
#include <MAX14866.h>

// =========================================================
// MAX14866 DIN/DOUT + timing diagnostics
// =========================================================
//
// What this example checks:
// 1) DIN->shift register and DOUT 16-bit delayed echo
// 2) LE latch update flow (shift then latch)
// 3) Optional CLR/SET global control (if wired)
// 4) Multi-frequency stability sweep
//
// Notes:
// - This is a practical firmware-level timing check, not ns-level scope timing.
// - On Arduino Nano, micros() resolution is coarse. We still print call durations.
// - Keep CLR/SET either wired and driven, or tied low externally. Do not leave floating.

// ---------------------------
// Select SPI mode for test
// ---------------------------
static const bool USE_SOFTWARE_SPI = false;

// ---------------------------
// Pin config (Nano defaults)
// ---------------------------
// Hardware SPI:
// MOSI=D11, MISO=D12, SCK=D13
static const uint8_t PIN_LE = 4;
static const int8_t PIN_CLR = 10;  // set to kNoPin if not wired
static const int8_t PIN_SET = 9;   // set to kNoPin if not wired

// Software SPI pins (used only when USE_SOFTWARE_SPI=true)
static const int8_t SW_MOSI = 6;
static const int8_t SW_MISO = 7;  // set to kNoPin if DOUT not wired
static const int8_t SW_SCK = 8;

// Frequency sweep list (hardware SPI only)
static const uint32_t kFreqListHz[] = {
    100000UL, 500000UL, 1000000UL, 2000000UL, 4000000UL, 8000000UL};
static const uint16_t kPairsPerFreq = 80;

MAX14866::Config makeConfig() {
  MAX14866::Config cfg;
  cfg.pinLE = PIN_LE;
  cfg.pinCLR = PIN_CLR;
  cfg.pinSET = PIN_SET;
  cfg.spiBitOrder = MSBFIRST;
  cfg.spiDataMode = SPI_MODE0;

  if (USE_SOFTWARE_SPI) {
    cfg.useSoftwareSPI = true;
    cfg.pinMOSI = SW_MOSI;
    cfg.pinMISO = SW_MISO;
    cfg.pinSCK = SW_SCK;
    cfg.softSpiHalfPeriodUs = 1;
  } else {
    cfg.spi = &SPI;
    cfg.spiClockHz = 8000000UL;
    cfg.beginSPI = true;
  }

  return cfg;
}

MAX14866 mux(makeConfig());

uint32_t gPass = 0;
uint32_t gFail = 0;

void printHex16(uint16_t v) {
  if (v < 0x1000) Serial.print('0');
  if (v < 0x0100) Serial.print('0');
  if (v < 0x0010) Serial.print('0');
  Serial.print(v, HEX);
}

void logResult(const char* tag, bool ok, uint16_t tx, uint16_t rx) {
  if (ok) {
    ++gPass;
  } else {
    ++gFail;
  }

  Serial.print(tag);
  Serial.print(" TX=0x");
  printHex16(tx);
  Serial.print(" RX=0x");
  printHex16(rx);
  Serial.print(" -> ");
  Serial.print(ok ? "PASS" : "FAIL");
  Serial.print("  pass=");
  Serial.print(gPass);
  Serial.print(" fail=");
  Serial.println(gFail);
}

bool doutEchoCheck(uint16_t tx) {
  mux.setMask(tx, true);
  const uint16_t rx = mux.shiftWord(0x0000);
  const bool ok = (rx == tx);
  logResult("[DOUT]", ok, tx, rx);
  return ok;
}

void printChecklist() {
  Serial.println("[DS] DIN sampled on CLK rising edge, MSB first.");
  Serial.println("[DS] LE high: freeze switch state. LE pulse low: latch update.");
  Serial.println("[DS] DOUT reflects DIN delayed by 16 clocks.");
  Serial.println("[DS] CLR and SET are async global controls, CLR dominates.");
  Serial.println("[DS] Do not reprogram during HV transmit bursts.");
}

void leTimingStep() {
  Serial.println("[STEP] LE timing sanity");
  mux.openAll(false);  // load shift register, no output update yet

  const uint32_t t0 = micros();
  mux.latchNow();
  const uint32_t dt = micros() - t0;

  Serial.print("latchNow() call time(us) = ");
  Serial.println(dt);
  Serial.print("shadow after latch = 0x");
  printHex16(mux.getShadowState());
  Serial.println();
}

void globalTimingStep() {
  Serial.println("[STEP] CLR/SET timing sanity");
  if (PIN_CLR == MAX14866::kNoPin || PIN_SET == MAX14866::kNoPin) {
    Serial.println("CLR/SET not fully wired -> skip global timing test");
    return;
  }

  uint32_t t0 = micros();
  const bool okSet = mux.globalSet(true);
  uint32_t dtSet = micros() - t0;

  t0 = micros();
  const bool okClr = mux.globalClear(true);
  uint32_t dtClr = micros() - t0;

  Serial.print("globalSet()  ok=");
  Serial.print(okSet ? "1" : "0");
  Serial.print(" time(us)=");
  Serial.println(dtSet);
  Serial.print("globalClear() ok=");
  Serial.print(okClr ? "1" : "0");
  Serial.print(" time(us)=");
  Serial.println(dtClr);
}

void frequencySweepStep() {
  Serial.println("[STEP] Frequency sweep");
  if (USE_SOFTWARE_SPI) {
    Serial.println("Software SPI selected -> skip hardware frequency sweep");
    return;
  }

  for (size_t i = 0; i < sizeof(kFreqListHz) / sizeof(kFreqListHz[0]); ++i) {
    const uint32_t hz = kFreqListHz[i];
    mux.setSpiClockHz(hz);

    uint32_t localPass = 0;
    uint32_t localFail = 0;

    for (uint16_t n = 0; n < kPairsPerFreq; ++n) {
      // CH0 ON => expected echo 0x0001
      mux.closeSwitch(0, true);
      if (mux.shiftWord(0x0000) == 0x0001) {
        ++localPass;
      } else {
        ++localFail;
      }

      // CH0 OFF => expected echo 0x0000
      mux.openSwitch(0, true);
      if (mux.shiftWord(0x0000) == 0x0000) {
        ++localPass;
      } else {
        ++localFail;
      }
    }

    gPass += localPass;
    gFail += localFail;

    Serial.print("FREQ=");
    Serial.print(hz);
    Serial.print("Hz PASS=");
    Serial.print(localPass);
    Serial.print(" FAIL=");
    Serial.println(localFail);
  }
}

void setup() {
  Serial.begin(115200);
  delay(600);

  Serial.println();
  Serial.println("==== MAX14866 DIN/DOUT + TIMING DIAGNOSTICS ====");
  printChecklist();

  const bool ok = mux.begin(true);
  Serial.print("begin() = ");
  Serial.println(ok ? "OK" : "FAILED");
  if (!ok) {
    Serial.println("Stop: begin failed, check pin config.");
    while (true) delay(1000);
  }

  Serial.print("SPI mode = ");
  Serial.println(USE_SOFTWARE_SPI ? "SOFTWARE" : "HARDWARE");
  if (!USE_SOFTWARE_SPI) {
    Serial.print("Initial SPI clock(Hz) = ");
    Serial.println(mux.getSpiClockHz());
  }

  Serial.println("[STEP] DOUT echo basic patterns");
  const uint16_t patterns[] = {0x0000, 0x0001, 0x00F0, 0x0F0F, 0xA55A, 0x5AA5, 0xFFFF};
  for (size_t i = 0; i < sizeof(patterns) / sizeof(patterns[0]); ++i) {
    doutEchoCheck(patterns[i]);
  }

  leTimingStep();
  globalTimingStep();
  frequencySweepStep();

  Serial.println("==== DIAGNOSTICS SUMMARY ====");
  Serial.print("TOTAL PASS=");
  Serial.print(gPass);
  Serial.print(" TOTAL FAIL=");
  Serial.println(gFail);
  Serial.println("Entering heartbeat mode...");
}

void loop() {
  static uint32_t lastMs = 0;
  const uint32_t now = millis();
  if (now - lastMs >= 2000) {
    lastMs = now;
    Serial.print("[HB] pass=");
    Serial.print(gPass);
    Serial.print(" fail=");
    Serial.println(gFail);
  }
}

