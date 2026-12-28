#include <initializer_list>

#include "battery.h"

#include "hexapod/config.h"
#include "hexapod/hal/storage.h"

using namespace hexapod::config;

Battery battery;

namespace {
  const int kPinAll = A0;                 // P14
  const int kPinCell1 = A1;               // P15
  const float kReference = 2500.0f;       // mV, full scale of the ADC
  const uint32_t kRange = 4096;           // 12 bit

  const uint32_t kReadInterval = 10;      // ms
  // smoothing, time constant about 1 s: short voltage drops when many servos
  // start are not important
  const float kFilter = 0.01f;

  const int kRatioMin = 3000;
  const int kRatioMax = 6000;
  const int kCellRatioMin = 1500;
  const int kCellRatioMax = 3000;
  const int kRatioStep = 5;               // about 0.01 V

  // format in the flash, the first version had no cellRatio
  const char* const kKey = "BATT";
  struct BatteryData {
    int16_t mode;
    int16_t ratio;
    int16_t cellRatio;
  };
  const uint32_t kOldSize = 2 * sizeof(int16_t);

  // mV at the pin, < 0: error
  float readPin(int pin) {
    const uint32_t raw = analogRead(pin);
    return raw < kRange ? raw * kReference / kRange : -1;
  }
}

void Battery::Input::add(float mv) {
  if (mv >= 0)
    pin = pin < 0 ? mv : pin + (mv - pin) * kFilter;
}

void Battery::begin() {
  BatteryData data = BatteryData();
  uint32_t size = sizeof(data);
  const bool valid = hexapod::hal::storageRead(kKey, &data, size) == 0
    && (size == sizeof(data) || size == kOldSize)
    && data.mode >= OFF && data.mode < MODE_COUNT
    && data.ratio >= kRatioMin && data.ratio <= kRatioMax;
  const bool cellValid = valid && size == sizeof(data)
    && data.cellRatio >= kCellRatioMin && data.cellRatio <= kCellRatioMax;

  all_.ratio = valid ? data.ratio : kBatteryRatio;
  cell1_.ratio = cellValid ? data.cellRatio : kBatteryCellRatio;
  setMode(valid ? static_cast<Mode>(data.mode) : OFF);
}

bool Battery::save() {
  BatteryData data;
  data.mode = mode_;
  data.ratio = all_.ratio;
  data.cellRatio = cell1_.ratio;
  return hexapod::hal::storageWrite(kKey, &data, sizeof(data));
}

void Battery::setMode(Mode mode) {
  mode_ = mode;
  all_.pin = -1;
  cell1_.pin = -1;
  state_ = UNKNOWN;
  below_ = false;
}

void Battery::adjust(Value value, int steps) {
  if (mode_ != OFF && value == ALL)
    all_.ratio = constrain(all_.ratio + steps * kRatioStep, kRatioMin, kRatioMax);
  else if (mode_ == CELLS && value == CELL1)
    cell1_.ratio = constrain(cell1_.ratio + steps * kRatioStep, kCellRatioMin, kCellRatioMax);
}

int Battery::millivolt(Value value) const {
  if (value == ALL)
    return all_.millivolt();
  return value == CELL1 ? cell1_.millivolt() : all_.millivolt() - cell1_.millivolt();
}

bool Battery::cellsValid() const {
  if (mode_ != CELLS)
    return false;
  for (Value cell : {CELL1, CELL2}) {
    const int mv = 2 * millivolt(cell);
    if (mv < kBatteryValidMin || mv > kBatteryValidMax)
      return false;
  }
  return true;
}

int Battery::weakerCell() const {
  const int cell1 = millivolt(CELL1);
  const int cell2 = millivolt(CELL2);
  return cell1 < cell2 ? cell1 : cell2;
}

bool Battery::process() {
  const uint32_t now = millis();
  if (mode_ == OFF || (all_.pin >= 0 && now - lastRead_ < kReadInterval))
    return false;
  lastRead_ = now;

  all_.add(readPin(kPinAll));
  if (mode_ == CELLS)
    cell1_.add(readPin(kPinCell1));

  int mv = millivolt(ALL);
  if (cellsValid())
    mv = 2 * weakerCell();
  updateState(mv);

  if (state_ == UNKNOWN || mv >= kBatteryEmpty) {
    below_ = false;
    return false;
  }
  if (!below_) {
    below_ = true;
    belowSince_ = now;
  }
  if (now - belowSince_ < (uint32_t)kBatteryEmptyTime)
    return false;
  below_ = false;         // starts again
  state_ = EMPTY;
  return true;
}

// The voltage rises again as soon as the servos are off. So LOW_VOLTAGE and
// EMPTY stay until it is clearly higher.
void Battery::updateState(int mv) {
  if (mv < kBatteryValidMin || mv > kBatteryValidMax)
    state_ = UNKNOWN;
  else if (mv >= kBatteryOk)
    state_ = OK;
  else if (state_ == UNKNOWN || (state_ == OK && mv < kBatteryLow))
    state_ = mv < kBatteryLow ? LOW_VOLTAGE : OK;
}

String Battery::text(int millivolt, int decimals) {
  if (millivolt < 0)
    return "-" + text(-millivolt, decimals);
  const int unit = decimals == 1 ? 100 : 10;
  const int value = (millivolt + unit / 2) / unit;
  const int one = 1000 / unit;
  const int rest = value % one;
  String result = String(value / one) + ".";
  if (decimals != 1 && rest < 10)
    result += "0";
  return result + rest;
}
