#include <Arduino.h>

#include "setting_mode.h"
#include "setting_ui.h"
#include "battery.h"
#include "wifi_update.h"
#include "hexapod/config.h"
#include "hexapod/hexapod.h"

using hexapod::kJointCount;
using hexapod::kLegCount;

namespace {

  // Small steps from the current test angle, thigh and foot -90..+90
  // (600 to 2400 us, see kStretchLimit in servo.cpp),
  // so it can be stopped before the servo runs into its end stop.
#if SERVO_TEST_ONLY
  const int kStep = 1;      // 10 us
  const int kStepRange[kJointCount] = {45, 100, 100};     // 500 to 2500 us
#else
  const int kStep = 5;
  const int kStepRange[kJointCount] = {45, 90, 90};       // body, thigh, foot
#endif

  // Pose in which the normal mode starts after power on (stretched, see
  // kRestReach / kRestZ in config.h; rounded to 1 degree).
  const int kStartPose[kJointCount] = {0, 20, 59};        // body, thigh, foot

  // hold time of the reset and update button, in auto-repeat events (500 ms each)
  const int kHoldCount = 4;

  ButtonGroup settingButtons;
  ButtonGroup testButtons;

  // selected servo, its calibration and the test angles of all servos
  int curLeg = hexapod::LEG_FRONT_RIGHT;
  int curJoint = SERVO_TEST_ONLY ? hexapod::JOINT_THIGH : hexapod::JOINT_BODY;
  int curOffset = 0;
  int curScale = 0;
  int testAngle[kLegCount][kJointCount] = {};

  int holdCount = 0;

  // after power on: wait in the start pose, then move slowly to 0 degree
  bool starting = true;
  uint32_t startTime = 0;
  uint32_t lastMove = 0;

  const uint32_t kBatteryShowInterval = 500;    // ms
  uint32_t batteryShown = 0;
  Battery::Value batteryValue = Battery::ALL;   // shown and adjusted

  hexapod::Calibration &calibration() {
    return hexapod::Hexapod.calibration();
  }

  // offsets as used now, also if not saved yet
  void showOffsets(int leg) {
    int offsets[kJointCount];
    bool scaled = false;
    for (int joint = 0; joint < kJointCount; joint++) {
      int scale;
      calibration().get(leg, joint, offsets[joint], scale);
      scaled = scaled || scale != 0;
    }
    setting_ui_show_offsets(leg, offsets, scaled);
  }

  void showServo() {
    setting_ui_show_servo(curLeg, curJoint, curOffset, curScale);
    showOffsets(curLeg);
  }

  // move the selected joint slowly to its test angle (done by setting_loop)
  // and show angle and pulse at the end of the move
  void testCurrent() {
    const int angle = testAngle[curLeg][curJoint];
    setting_ui_show_angle(angle, calibration().test(curLeg, curJoint, angle));
  }

  void selectServo(int leg, int joint) {
    curLeg = (leg + kLegCount) % kLegCount;
    curJoint = (joint + kJointCount) % kJointCount;
    calibration().get(curLeg, curJoint, curOffset, curScale);
    testCurrent();
  }

  void changeCalibration(int offset, int scale) {
    curOffset = offset;
    curScale = scale;
    calibration().set(curLeg, curJoint, curOffset, curScale);
    testCurrent();
  }

  void resetCalibration() {
    calibration().reset();
    calibration().get(curLeg, curJoint, curOffset, curScale);
    for (int leg = 0; leg < kLegCount; leg++) {
      showOffsets(leg);
      delay(20);    // one notification after the other
    }
  }

  // Off: "Battery off", total voltage only: "7.84 V", with cells:
  // "Total 7.84 V", "Cell 1 3.92 V", "Cell 2 3.92 V" (selected by a button).
  // "?": not a possible value
  void showBattery() {
    static const char *const kNames[Battery::VALUE_COUNT] = {"Total ", "Cell 1 ", "Cell 2 "};
    String text = "Battery off";
    if (battery.enabled()) {
      const bool cells = battery.mode() == Battery::CELLS;
      text = String(cells ? kNames[batteryValue] : "") + Battery::text(battery.millivolt(batteryValue), 2) + " V";
      if (battery.state() == Battery::UNKNOWN || (cells && !battery.cellsValid()))
        text += " ?";
    }
    setting_ui_show_battery(text);
  }

  // off -> total -> cells -> off
  void nextBatteryMode() {
    const auto mode = static_cast<Battery::Mode>((battery.mode() + 1) % Battery::MODE_COUNT);
    battery.setMode(mode);
    batteryValue = Battery::ALL;
    battery.process();    // first value
  }

  // measures only, the hexapod does not lie down in this mode
  void processBattery() {
    battery.process();
    if (millis() - batteryShown >= kBatteryShowInterval) {
      batteryShown = millis();
      showBattery();
    }
  }

  // true once, when the button is held for 2 s
  bool heldLongEnough(ButtonGroup::Event event) {
    holdCount = event == ButtonGroup::DOWN ? 0 : holdCount + 1;
    return holdCount == kHoldCount;
  }

  void onSettingButton(int id, ButtonGroup::Event event) {
    if (event == ButtonGroup::UP)
      return;

    Serial.print("button id: ");
    Serial.print(id);
    Serial.println(" is triggered");

    switch (id) {
    case kIdLegPrevious:    selectServo(curLeg - 1, curJoint); break;
    case kIdLegNext:        selectServo(curLeg + 1, curJoint); break;
    case kIdJointPrevious:  selectServo(curLeg, curJoint - 1); break;
    case kIdJointNext:      selectServo(curLeg, curJoint + 1); break;
    case kIdOffsetDown:     changeCalibration(curOffset - 1, curScale); break;
    case kIdOffsetUp:       changeCalibration(curOffset + 1, curScale); break;
    case kIdScaleDown:      changeCalibration(curOffset, curScale - 1); break;
    case kIdScaleUp:        changeCalibration(curOffset, curScale + 1); break;
    case kIdSave:
      if (event == ButtonGroup::DOWN) {
        calibration().save();
        battery.save();
      }
      break;
    case kIdBatteryMode:
      if (event == ButtonGroup::DOWN) {
        nextBatteryMode();
        showBattery();
      }
      return;
    case kIdBatteryValue:
      if (event == ButtonGroup::DOWN && battery.mode() == Battery::CELLS) {
        batteryValue = static_cast<Battery::Value>((batteryValue + 1) % Battery::VALUE_COUNT);
        showBattery();
      }
      return;
    case kIdBatteryDown:
    case kIdBatteryUp:
      battery.adjust(batteryValue, id == kIdBatteryUp ? 1 : -1);
      showBattery();
      return;
    case kIdReset:
      // deletes the calibration of all servos: only after holding the button
      if (!heldLongEnough(event))
        return;
      resetCalibration();
      break;
    case kIdUpdate:
      // restarts the board if Wi-Fi is configured, see wifi_update.h
      if (heldLongEnough(event) && !wifi_update_request())
        setting_ui_show_status("no WiFi config");
      return;
    }
    showServo();
  }

  bool allInStartPose() {
    for (const auto &leg : testAngle) {
      for (int joint = 0; joint < kJointCount; joint++) {
        if (leg[joint] != kStartPose[joint])
          return false;
      }
    }
    return true;
  }

  // Moves all legs to the start pose, or from there to the calibration pose
  // (all joints 0 degree).
  void toggleStartPose() {
    const bool toZero = allInStartPose();
    for (int leg = 0; leg < kLegCount; leg++) {
      for (int joint = 0; joint < kJointCount; joint++) {
        testAngle[leg][joint] = toZero ? 0 : kStartPose[joint];
        calibration().test(leg, joint, testAngle[leg][joint]);
      }
    }
    testCurrent();    // label
  }

  void onTestButton(int id, ButtonGroup::Event event) {
    if (event != ButtonGroup::DOWN)
      return;
    if (id == kIdStartPose) {
      toggleStartPose();
      return;
    }

    int &angle = testAngle[curLeg][curJoint];
    const int range = kStepRange[curJoint];
    if (id == kIdStepUp)
      angle = angle + kStep > range ? range : angle + kStep;
    else if (id == kIdStepDown)
      angle = angle - kStep < -range ? -range : angle - kStep;
    else
      angle = id;
    testCurrent();
    delay(20);
  }

  // The first test() sets the angle at once, the second one only the target
  // (the test angle, 0 degree) for processServos().
  void startServos() {
    for (int leg = 0; leg < kLegCount; leg++) {
      for (int joint = 0; joint < kJointCount; joint++) {
#if !SERVO_TEST_ONLY
        calibration().test(leg, joint, kStartPose[joint]);
#endif
        calibration().test(leg, joint, testAngle[leg][joint]);
      }
      delay(hexapod::config::kRestLegDelay);    // peak current
    }
    startTime = millis();
  }

  void processServos() {
    const uint32_t now = millis();
    const int elapsed = now - lastMove;
    lastMove = now;

    if (!starting)
      calibration().process(elapsed, hexapod::config::kCalibrationSpeed);
    else if (now - startTime >= (uint32_t)hexapod::config::kCalibrationStartWait)
      starting = calibration().process(elapsed, hexapod::config::kCalibrationStartSpeed);
  }

}

void setting_setup() {
  digitalWrite(LED_BUILTIN, HIGH);

  setting_ui_setup(settingButtons, testButtons);
  settingButtons.setCallback(onSettingButton);
  testButtons.setCallback(onTestButton);

  calibration().get(curLeg, curJoint, curOffset, curScale);
  showServo();
  for (int leg = 0; leg < kLegCount; leg++)
    showOffsets(leg);
  showBattery();

  startServos();

  LRemote.begin();
  lastMove = millis();
}

void setting_loop() {
  wifi_update_serial();

  // LED: on = connected, blinking = waiting
  const bool led = LRemote.connected() || (millis() / 500) % 2;
  digitalWrite(LED_BUILTIN, led ? HIGH : LOW);

  // The interval between button down/up can be very short - e.g. a quick tap
  // on the screen. We could lose some event if we delay something like 100ms.
  // The servo moves need short steps, too.
  delay(15);

  processServos();
  processBattery();

  // Process the incoming BLE write request
  // and translate them to control events
  LRemote.process();

  if (!LRemote.connected()) {
    // connection lost while a button was held: stop the auto-repeat,
    // otherwise offset/scale would keep changing without the user
    settingButtons.reset();
    testButtons.reset();
    return;
  }

  settingButtons.process();
  testButtons.process();
}
