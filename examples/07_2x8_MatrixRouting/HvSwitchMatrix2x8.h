#pragma once

#include <Arduino.h>
#include <MAX14866.h>

// Example-local helper for one MAX14866 used as a 2-input, 8-output routing
// block:
// - SW0  .. SW7  -> A0 .. A7
// - SW8  .. SW15 -> B0 .. B7
//
// That gives an 8x8 route space: route(aOut, bOut).

class HvSwitchMatrix2x8 {
 public:
  enum class Input : uint8_t {
    A = 0,
    B = 1,
  };
  using Row = Input;

  struct Coord {
    Input input;
    uint8_t output;
  };

  static constexpr uint8_t kRowCount = 2;
  static constexpr uint8_t kColCount = 8;

  explicit HvSwitchMatrix2x8(MAX14866& mux) : mux_(mux) {}

  static bool isValid(uint8_t row, uint8_t col) {
    return row < kRowCount && col < kColCount;
  }

  static bool isValid(Input input, uint8_t output) {
    return isValid(static_cast<uint8_t>(input), output);
  }

  static uint8_t toSwitchIndex(uint8_t input, uint8_t output) {
    return static_cast<uint8_t>(input * kColCount + output);
  }

  static uint8_t toSwitchIndex(Input input, uint8_t output) {
    return toSwitchIndex(static_cast<uint8_t>(input), output);
  }

  static Coord a(uint8_t output) {
    return {Input::A, output};
  }

  static Coord b(uint8_t output) {
    return {Input::B, output};
  }

  bool set(uint8_t input, uint8_t output, bool on, bool updateNow = true) {
    if (!isValid(input, output)) {
      return false;
    }
    return mux_.setSwitch(toSwitchIndex(input, output), on, updateNow);
  }

  bool set(Input input, uint8_t output, bool on, bool updateNow = true) {
    return set(static_cast<uint8_t>(input), output, on, updateNow);
  }

  bool set(const Coord& coord, bool on, bool updateNow = true) {
    return set(coord.input, coord.output, on, updateNow);
  }

  bool open(uint8_t input, uint8_t output, bool updateNow = true) {
    return set(input, output, false, updateNow);
  }

  bool open(Input input, uint8_t output, bool updateNow = true) {
    return set(input, output, false, updateNow);
  }

  bool open(const Coord& coord, bool updateNow = true) {
    return set(coord, false, updateNow);
  }

  bool close(uint8_t input, uint8_t output, bool updateNow = true) {
    return set(input, output, true, updateNow);
  }

  bool close(Input input, uint8_t output, bool updateNow = true) {
    return set(input, output, true, updateNow);
  }

  bool close(const Coord& coord, bool updateNow = true) {
    return set(coord, true, updateNow);
  }

  bool get(uint8_t input, uint8_t output) const {
    if (!isValid(input, output)) {
      return false;
    }
    return mux_.getSwitch(toSwitchIndex(input, output));
  }

  bool get(Input input, uint8_t output) const {
    return get(static_cast<uint8_t>(input), output);
  }

  bool get(const Coord& coord) const {
    return get(coord.input, coord.output);
  }

  bool connect(Input input, uint8_t output, bool updateNow = true) {
    if (!isValid(input, output)) {
      return false;
    }
    const uint16_t mask =
        static_cast<uint16_t>((mux_.getShadowState() & ~inputMask(input)) | bitFor(input, output));
    mux_.setMask(mask, updateNow);
    return true;
  }

  bool disconnect(Input input, bool updateNow = true) {
    const uint16_t mask = static_cast<uint16_t>(mux_.getShadowState() & ~inputMask(input));
    mux_.setMask(mask, updateNow);
    return true;
  }

  void openAll(bool updateNow = true) {
    mux_.openAll(updateNow);
  }

  void closeAll(bool updateNow = true) {
    mux_.closeAll(updateNow);
  }

  bool selectSingle(uint8_t input, uint8_t output, bool updateNow = true) {
    if (!isValid(input, output)) {
      return false;
    }
    mux_.setMask(static_cast<uint16_t>(1U << toSwitchIndex(input, output)), updateNow);
    return true;
  }

  bool selectSingle(Input input, uint8_t output, bool updateNow = true) {
    return selectSingle(static_cast<uint8_t>(input), output, updateNow);
  }

  bool selectSingle(const Coord& coord, bool updateNow = true) {
    return selectSingle(coord.input, coord.output, updateNow);
  }

  bool route(uint8_t aOutput, uint8_t bOutput, bool updateNow = true) {
    return selectAB(aOutput, bOutput, updateNow);
  }

  bool selectAB(uint8_t aOutput, uint8_t bOutput, bool updateNow = true) {
    if (!isValid(Input::A, aOutput) || !isValid(Input::B, bOutput)) {
      return false;
    }
    const uint16_t mask = bitFor(Input::A, aOutput) | bitFor(Input::B, bOutput);
    mux_.setMask(mask, updateNow);
    return true;
  }

  bool pair(uint8_t output, bool updateNow = true) {
    return selectPair(output, updateNow);
  }

  bool selectPair(uint8_t output, bool updateNow = true) {
    return selectAB(output, output, updateNow);
  }

  uint16_t getMask() const {
    return mux_.getShadowState();
  }

  MAX14866& rawMux() {
    return mux_;
  }

 private:
  MAX14866& mux_;

  static uint16_t bitFor(Input input, uint8_t output) {
    return static_cast<uint16_t>(1U << toSwitchIndex(input, output));
  }

  static uint16_t inputMask(Input input) {
    return input == Input::A ? 0x00FFU : 0xFF00U;
  }
};
