#pragma once

#include <Arduino.h>

//
// Battery monitor for a LiPo with 2 cells. It needs additional hardware (a
// voltage divider at A0, see electronics/README.md), so it is off until it is
// switched on in the setting mode. Off: the pins are not read, nothing is shown
// and nothing happens.
//
// TOTAL: only the total voltage, at A0. CELLS: also the voltage between the
// cells, at A1 (balance plug). Then the weaker cell counts. If A1 has no
// possible value (wire broken), the total voltage counts.
//
class Battery {
public:
  enum Mode {
    OFF,
    TOTAL,
    CELLS,
    MODE_COUNT
  };

  // measured voltages
  enum Value {
    ALL,
    CELL1,      // at the minus side, measured
    CELL2,      // ALL - CELL1
    VALUE_COUNT
  };

  enum State {
    UNKNOWN,    // value not possible for this battery: not connected, wrong adjustment
    OK,
    LOW_VOLTAGE,
    EMPTY,
  };

  // load the settings from the flash, after storageBegin()
  void begin();

  // Call regularly. Returns true if the battery is empty and the hexapod has to
  // lie down, again after kBatteryEmptyTime if it is still empty.
  bool process();

  bool enabled() const { return mode_ != OFF; }
  Mode mode() const { return mode_; }
  State state() const { return state_; }
  // mode CELLS and both cells have a possible voltage
  bool cellsValid() const;
  int millivolt(Value value) const;
  int weakerCell() const;     // mV

  // setting mode: changes are used at once, save() writes them to the flash
  void setMode(Mode mode);
  // ALL or CELL1, one step is about 0.01 V
  void adjust(Value value, int steps);
  bool save();

  // e.g. "7.42"
  static String text(int millivolt, int decimals);

private:
  void updateState(int mv);

  // an input with its voltage divider
  struct Input {
    int ratio = 0;            // 1/1000, battery voltage / pin voltage
    float pin = -1;           // mV at the pin, smoothed. < 0: no value yet

    void add(float mv);
    int millivolt() const { return pin < 0 ? 0 : (int)(pin * ratio / 1000 + 0.5f); }
  };

  Mode mode_ = OFF;
  Input all_;                 // A0
  Input cell1_;               // A1
  State state_ = UNKNOWN;
  bool below_ = false;        // below kBatteryEmpty since belowSince_
  uint32_t belowSince_ = 0;
  uint32_t lastRead_ = 0;
};

extern Battery battery;
