#include <Arduino.h>

#ifndef __LREMOTE_H__
#include <LRemote.h>
#define __LREMOTE_H__
#endif

#include "linkit_control/ui_controls.h"
#include "hexapod/config.h"
#include "hexapod/debug.h"
#include "hexapod/hexapod.h"
#include "wifi_update.h"

#define WIDTH 9
#define HEIGHT 24
#define L_W WIDTH
#define L_H 1
#define B_W 2
#define B_H 2
#define T_W 5
#define T_H 2

#define L_X(g)  0
#define L_Y(g)  (L_H+T_H)*g
#define Bl_X(g)  0
#define Bl_Y(g)  (L_H+T_H)*g+L_H
#define T_X(g)  B_W
#define T_Y(g)  (L_H+T_H)*g+L_H
#define Br_X(g)  B_W+T_W
#define Br_Y(g)  (L_H+T_H)*g+L_H

//---------------------------------------------------------------------------
// UI Group: Adjust setting

static Label label1("Select leg", L_X(0), L_Y(0), L_W, L_H);
static Label text1("", T_X(0), T_Y(0), T_W, T_H, RC_PINK);
static Button button1l(10, "<", Bl_X(0), Bl_Y(0), B_W, B_H, RC_BLUE);
static Button button1r(11, ">", Br_X(0), Br_Y(0), B_W, B_H, RC_BLUE);

static Label label2("Select joint", L_X(1), L_Y(1), L_W, L_H);
static Label text2("", T_X(1), T_Y(1), T_W, T_H, RC_PINK);
static Button button2l(20, "<", Bl_X(1), Bl_Y(1), B_W, B_H, RC_BLUE);
static Button button2r(21, ">", Br_X(1), Br_Y(1), B_W, B_H, RC_BLUE);

static Label label3("Servo offset", L_X(2), L_Y(2), L_W, L_H);
static Label text3("0", T_X(2), T_Y(2), T_W, T_H, RC_PINK);
static Button button3l(30, "-", Bl_X(2), Bl_Y(2), B_W, B_H, RC_BLUE);
static Button button3r(31, "+", Br_X(2), Br_Y(2), B_W, B_H, RC_BLUE);

static Label label4("Servo scale", L_X(3), L_Y(3), L_W, L_H);
static Label text4("0", T_X(3), T_Y(3), T_W, T_H, RC_PINK);
static Button button4l(40, "-", Bl_X(3), Bl_Y(3), B_W, B_H, RC_BLUE);
static Button button4r(41, "+", Br_X(3), Br_Y(3), B_W, B_H, RC_BLUE);

static Label label6(FIRMWARE_VERSION, L_X(5), L_Y(5), L_W, L_H);
static Button buttonSave(60, "Save", 0, Bl_Y(5), 3, B_H, RC_GREEN);
static Button buttonReset(70, "Reset all (hold 2s)", 3, Bl_Y(5), 3, B_H, RC_ORANGE);
static Button buttonUpdate(80, "WLAN-Update (hold 2s)", 6, Bl_Y(5), 3, B_H, RC_BLUE);

// hold time of the reset and update button, in auto-repeat events (500 ms each)
static const int kHoldCount = 4;
static int _hold = 0;

static bool held_long_enough(ButtonGroup::mode mode) {
  _hold = (mode == ButtonGroup::mode::DOWN) ? 0 : _hold + 1;
  return _hold == kHoldCount;
}

static ButtonGroup btnGroup;

//---------------------------------------------------------------------------
// UI Group: Test

static Label label5("Servo test", L_X(4), L_Y(4), L_W, L_H);
static Button button5l(-45, "-45°", 0, Bl_Y(4), 2, B_H, RC_YELLOW);
static Button button5c(0, "0°", 2, Bl_Y(4), 1, B_H, RC_YELLOW);
static Button button5r(45, "+45°", 3, Bl_Y(4), 2, B_H, RC_YELLOW);

// Small steps from the current test angle, thigh and foot -90..+90
// (600 to 2400 us, see kServoMinStretch in servo.cpp),
// so it can be stopped before the servo runs into its end stop.
#if SERVO_TEST_ONLY
static const int kStep = 1;     // 10 us
static const int kStepMin[3] = {-45, -100, -100};    // 500 to 2500 us
static const int kStepMax[3] = {45, 100, 100};
#else
static const int kStep = 5;
static const int kStepMin[3] = {-45, -90, -90};   // body, thigh, foot
static const int kStepMax[3] = {45, 90, 90};
#endif
static const int kIdStepDown = 100;
static const int kIdStepUp = 101;
static Button button5d(kIdStepDown, "-5°", 5, Bl_Y(4), 2, B_H, RC_ORANGE);
static Button button5u(kIdStepUp, "+5°", 7, Bl_Y(4), 2, B_H, RC_ORANGE);

// Moves all legs between the pose in which the normal mode starts after
// power on (stretched, see kRestReach / kRestZ in config.h; rounded to
// 1 degree) and the calibration pose (all joints 0 degree).
static const int kIdStartPose = 102;
static const int kStartPose[3] = {0, 15, 59};     // body, thigh, foot
static Button buttonStartPose(kIdStartPose, "Alle Beine: Normallage / 0°", 0, L_Y(6), WIDTH, B_H, RC_GREEN);

// Overview of all offsets (body / thigh / foot), arranged like the legs seen
// from above, front at the top. For a screenshot as a backup.
static Label labelAll("Offsets: links | body / thigh / foot | rechts", 0, 20, WIDTH, 1);
static Label labelFront("vorne", 3, 21, 3, 1);
static Label labelMiddle("Mitte", 3, 22, 3, 1);
static Label labelRear("hinten", 3, 23, 3, 1);
static Label labelOffsets[6] = {    // same order as _leg_table
  {"", 6, 21, 3, 1, RC_PINK},
  {"", 6, 22, 3, 1, RC_PINK},
  {"", 6, 23, 3, 1, RC_PINK},
  {"", 0, 23, 3, 1, RC_PINK},
  {"", 0, 22, 3, 1, RC_PINK},
  {"", 0, 21, 3, 1, RC_PINK},
};

#if SERVO_TEST_ONLY
// The test firmware has only these buttons, for front right / thigh.
// The steps of 10 us are for finding the pulse where a servo jumps back.
static Label labelTest("front right thigh", 0, 0, WIDTH, 2);
static Label labelResult("0°", 0, 3, WIDTH, 2, RC_PINK);
static Button buttonTestMin(-90, "-90°", 0, 6, 3, 5, RC_YELLOW);
static Button buttonTestZero(0, "0°", 3, 6, 3, 5, RC_GREEN);
static Button buttonTestMax(85, "+85°", 6, 6, 3, 5, RC_YELLOW);
static Button buttonTestDown(kIdStepDown, "-1°", 0, 11, 4, 3, RC_ORANGE);
static Button buttonTestUp(kIdStepUp, "+1°", 5, 11, 4, 3, RC_ORANGE);
static Label labelVersion(FIRMWARE_VERSION, 0, 14, WIDTH, 1);
#endif

static ButtonGroup btnGroupTest;

//---------------------------------------------------------------------------

const static String _leg_table[] = {
  "front right",
  "right",
  "rear right",
  "rear left",
  "left",
  "front left",
};

const static String _joint_table[] = {
  "body",
  "thigh",
  "foot",
};

static int _cur_leg = 0;
#if SERVO_TEST_ONLY
static int _cur_joint = 1;    // thigh
#else
static int _cur_joint = 0;
#endif
static int _cur_offset = 0;
static int _cur_scale = 0;
static int _test_angle[3*6] = {0};

// Offsets of one leg as used now (also if not saved yet), e.g. "0/-53/-42".
// A "*" at the end: at least one scale of this leg is not 1.0.
// Not longer than 15 bytes, see updateText().
static void update_offsets(int leg) {
  String text;
  bool scaled = false;
  for (int joint = 0; joint < 3; joint++) {
    int offset, scale;
    hexapod::Hexapod.calibrationGet(leg, joint, offset, scale);
    if (joint > 0)
      text += "/";
    text += String(offset);
    scaled = scaled || scale != 0;
  }
  if (scaled)
    text += "*";
  if (text != labelOffsets[leg].m_text)
    labelOffsets[leg].updateText(text);
}

void update_text(void) {
  text1.updateText(_leg_table[_cur_leg]);
  text2.updateText(_joint_table[_cur_joint]);
  text3.updateText(String(_cur_offset));
  text4.updateText(String(1+0.01*_cur_scale));
  update_offsets(_cur_leg);
}

// move the selected joint slowly to its test angle (done by setting_loop)
// and show angle and pulse at the end of the move
static void test_current(void) {
  const int angle = _test_angle[_cur_leg*3+_cur_joint];
  const int us = hexapod::Hexapod.calibrationTest(_cur_leg, _cur_joint, angle);
  // updateText() is limited to 15 bytes
#if SERVO_TEST_ONLY
  labelResult.updateText(String(angle) + "° " + us + "us");
#else
  label5.updateText(String(angle) + "° " + us + "us");
#endif
}

static unsigned long _last_move = 0;

// after power on: wait in the start pose, then move slowly to 0 degree
static bool _starting = true;
static unsigned long _start_time = 0;

void setting_setup(void) {

  digitalWrite(LED_BUILTIN, HIGH);

  //
  // initialize config mode UI
  //
#if SERVO_TEST_ONLY
  LRemote.setName("Hexapod (T)");
#else
  LRemote.setName("Hexapod (S)");
#endif
  LRemote.setOrientation(RC_PORTRAIT);
  LRemote.setGrid(WIDTH, HEIGHT);

#if SERVO_TEST_ONLY
  LRemote_addControls({
    &labelTest, &labelResult,
    &buttonTestMin, &buttonTestZero, &buttonTestMax,
    &buttonTestDown, &buttonTestUp,
    &labelVersion, &buttonUpdate
  });
#else
  LRemote_addControls({
    &label1, &text1, &button1l, &button1r,  // row1
    &label2, &text2, &button2l, &button2r,  // row2
    &label3, &text3, &button3l, &button3r,  // row3
    &label4, &text4, &button4l, &button4r,  // row4
    &label5, &button5l, &button5c, &button5r, &button5d, &button5u, // row5
    &buttonSave, &buttonReset,              // row6
    &label6, &buttonUpdate,                 // row6
    &buttonStartPose,                       // row7
    &labelAll, &labelFront, &labelMiddle, &labelRear,   // row8
    &labelOffsets[0], &labelOffsets[1], &labelOffsets[2],
    &labelOffsets[3], &labelOffsets[4], &labelOffsets[5]
  });
#endif

  //
  // Button group
  //  
#if SERVO_TEST_ONLY
  btnGroup.addControl(buttonUpdate);
#else
  btnGroup.addControls({
    &button1l, &button1r,
    &button2l, &button2r,
    &button3l, &button3r,
    &button4l, &button4r,
    &buttonSave, &buttonReset,
    &buttonUpdate
  });
#endif

  btnGroup.config([](int btn_id, ButtonGroup::mode mode) {
    if (mode != ButtonGroup::mode::DOWN && mode != ButtonGroup::mode::REPEAT)
      return;

    Serial.print("button id: ");
    Serial.print(String(btn_id));
    Serial.println(" is triggered");

    int g = btn_id / 10;
    int lr = btn_id % 10;

    switch(g) {
    case 1:
      _cur_leg = (_cur_leg + 6 + (lr ? 1 : -1)) % 6;
      hexapod::Hexapod.calibrationGet(_cur_leg, _cur_joint, _cur_offset, _cur_scale);
      test_current();
      break;
    case 2:
      _cur_joint = (_cur_joint + 3 + (lr ? 1 : -1)) % 3;
      hexapod::Hexapod.calibrationGet(_cur_leg, _cur_joint, _cur_offset, _cur_scale);
      test_current();
      break;
    case 3:
      _cur_offset += (lr ? 1 : -1);
      hexapod::Hexapod.calibrationSet(_cur_leg, _cur_joint, _cur_offset, _cur_scale);
      test_current();
      break;
    case 4:
      _cur_scale += (lr ? 1 : -1);
      hexapod::Hexapod.calibrationSet(_cur_leg, _cur_joint, _cur_offset, _cur_scale);
      test_current();
      break;
    case 6:
      hexapod::Hexapod.calibrationSave();
      break;
    case 7:
      // deletes the calibration of all servos: only after holding the button
      if (!held_long_enough(mode))
        return;
      hexapod::Hexapod.calibrationReset();
      hexapod::Hexapod.calibrationGet(_cur_leg, _cur_joint, _cur_offset, _cur_scale);
      for (int i = 0; i < 6; i++) {
        update_offsets(i);
        delay(20);    // one notification after the other
      }
      break;
    case 8:
      // restarts the board if Wi-Fi is configured, see wifi_update.h
      if (!held_long_enough(mode))
        return;
      if (!wifi_update_request())
#if SERVO_TEST_ONLY
        labelVersion.updateText("no WLAN config");
#else
        label6.updateText("no WLAN config");
#endif
      return;
    }
    update_text();
  });

  //
  // Button group: Testing
  //  
#if SERVO_TEST_ONLY
  btnGroupTest.addControls({
    &buttonTestMin, &buttonTestZero, &buttonTestMax,
    &buttonTestDown, &buttonTestUp
  });
#else
  btnGroupTest.addControls({
    &button5l, &button5c, &button5r, &button5d, &button5u,
    &buttonStartPose
  });
#endif

  btnGroupTest.config([](int btn_id, ButtonGroup::mode mode) {
    if (mode != ButtonGroup::mode::DOWN)
      return;
    if (btn_id == kIdStartPose) {
      // back to 0 degree only if all joints are in the start pose
      bool inStartPose = true;
      for (int k = 0; k < 6*3; k++) {
        if (_test_angle[k] != kStartPose[k % 3])
          inStartPose = false;
      }
      for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 3; j++) {
          const int angle = inStartPose ? 0 : kStartPose[j];
          _test_angle[i*3+j] = angle;
          hexapod::Hexapod.calibrationTest(i, j, angle);
        }
      }
      test_current();   // label
      return;
    }
    int& angle = _test_angle[_cur_leg*3+_cur_joint];
    if (btn_id == kIdStepDown || btn_id == kIdStepUp) {
      angle += btn_id == kIdStepUp ? kStep : -kStep;
      if (angle > kStepMax[_cur_joint])
        angle = kStepMax[_cur_joint];
      else if (angle < kStepMin[_cur_joint])
        angle = kStepMin[_cur_joint];
    }
    else {
      angle = btn_id;
    }
    test_current();
    delay(20);
  });

  //
  // Ready to go
  // 
  hexapod::Hexapod.calibrationGet(_cur_leg, _cur_joint, _cur_offset, _cur_scale);
  update_text();
  for (int i = 0; i < 6; i++)
    update_offsets(i);

  for(auto i=0;i<6;i++) {
    for(auto j=0;j<3;j++) {
#if !SERVO_TEST_ONLY
      // the first call sets the angle at once, the second one only the target
      // (the test angle, 0 degree) for setting_loop()
      hexapod::Hexapod.calibrationTest(i, j, kStartPose[j]);
#endif
      hexapod::Hexapod.calibrationTest(i, j, _test_angle[i*3+j]);
    }
    delay(hexapod::config::kRestLegDelay);    // peak current
  }
  _start_time = millis();

  LRemote.begin();
  _last_move = millis();
}

void setting_loop(void) {

  wifi_update_serial();

  // check if we are connect by some 
  // BLE central device, e.g. an mobile app
  // (LED: on = connected, blinking = waiting)
  const bool led = LRemote.connected() || (millis() / 500) % 2;
  digitalWrite(LED_BUILTIN, led ? HIGH : LOW);

  // The interval between button down/up
  // can be very short - e.g. a quick tap
  // on the screen.
  // We could lose some event if we
  // delay something like 100ms.
  // The servo moves need short steps, too.
  delay(15);

  const unsigned long now = millis();
  if (!_starting)
    hexapod::Hexapod.calibrationProcess(now - _last_move, hexapod::config::kCalibrationSpeed);
  else if (now - _start_time >= (unsigned long)hexapod::config::kCalibrationStartWait)
    _starting = hexapod::Hexapod.calibrationProcess(now - _last_move, hexapod::config::kCalibrationStartSpeed);
  _last_move = now;

  // Process the incoming BLE write request
  // and translate them to control events
  LRemote.process();

  if (!LRemote.connected()) {
    // connection lost while a button was held: stop the auto-repeat,
    // otherwise offset/scale would keep changing without the user
    btnGroup.reset();
    btnGroupTest.reset();
    return;
  }

  btnGroup.process();
  btnGroupTest.process();
}
