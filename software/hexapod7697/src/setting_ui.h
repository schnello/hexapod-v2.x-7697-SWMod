#pragma once

#include "linkit_control/ui_controls.h"

//
// Remote layout of the setting mode. There are two versions, selected by
// SERVO_TEST_ONLY: setting_ui.cpp (calibration of all servos) and
// setting_ui_test.cpp (servo test firmware, only a few buttons).
//

// button ids
enum SettingButton {
  kIdLegPrevious = 10,
  kIdLegNext = 11,
  kIdJointPrevious = 20,
  kIdJointNext = 21,
  kIdOffsetDown = 30,
  kIdOffsetUp = 31,
  kIdScaleDown = 40,
  kIdScaleUp = 41,
  kIdSave = 60,
  kIdReset = 70,
  kIdUpdate = 80,
  kIdBatteryDown = 90,
  kIdBatteryUp = 91,
  kIdBatteryMode = 92,
  kIdBatteryValue = 93,

  // test buttons, all other ids of this group are the angle in degree
  kIdStepDown = 100,
  kIdStepUp = 101,
  kIdStartPose = 102,
};

// add all controls to the remote (before LRemote.begin()) and the buttons
// to their groups
void setting_ui_setup(ButtonGroup &settings, ButtonGroup &tests);

// All texts: updateText() is limited to 15 bytes.

// selected servo and its calibration
void setting_ui_show_servo(int leg, int joint, int offset, int scale);

// offsets of one leg, scaled: at least one scale is not 1.0
void setting_ui_show_offsets(int leg, const int offsets[3], bool scaled);

// test angle (degree) and pulse (us)
void setting_ui_show_angle(int angle, int us);

// voltage or "Battery off"
void setting_ui_show_battery(const String &text);

// replaces the firmware version
void setting_ui_show_status(const char *text);
