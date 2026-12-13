#include <Arduino.h>

#ifndef __LREMOTE_H__
#include <LRemote.h>
#define __LREMOTE_H__
#endif

#include "linkit_control/ui_controls.h"
#include "hexapod/debug.h"
#include "hexapod/config.h"
#include "hexapod/hexapod.h"

#define REACT_DELAY hexapod::config::movementInterval

// Upper limit for the time passed to one movement update. Avoids that the
// legs jump after a long pause (e.g. a stalled BLE stack).
static const int kMaxElapsed = 50;

// Stick: values below this (in %) are ignored, avoids creeping
static const float kStickDeadzone = 0.08f;
// Stick backward beyond this: steering is mirrored like a car in reverse
static const float kReverseSteerThreshold = 0.15f;

//
// UI layout (3 x 5 grid, portrait)
//
//   RotateX   RotateY    RotateZ
//   Twist     Seitwärts
//   +-----------------------------+
//   |          Joystick           |
//   |   up/down: forward/back     |
//   |   left/right: steer         |
//   |   (or sideways if switched) |
//   +-----------------------------+
//
static LRemoteJoyStick stick;
static LRemoteSwitch switchSideways;

static Button buttonRotateX(hexapod::MOVEMENT_ROTATEX, "RotateX", 0, 0, 1, 1, RC_YELLOW);
static Button buttonRotateY(hexapod::MOVEMENT_ROTATEY, "RotateY", 1, 0, 1, 1, RC_YELLOW);
static Button buttonRotateZ(hexapod::MOVEMENT_ROTATEZ, "RotateZ", 2, 0, 1, 1, RC_YELLOW);
static Button buttonTwist(hexapod::MOVEMENT_TWIST, "Twist", 0, 1, 1, 1, RC_YELLOW);

static ButtonGroup btnGroup;

// control states tracked from events, so they can be cleared on disconnect
// (LRemote keeps the last received value)
static int _stickX = 0;     // -100..100, + right
static int _stickY = 0;     // -100..100, + up
static bool _sideways = false;

static bool _wasConnected = false;
static uint32_t _lastUpdate = 0;

void normal_setup(void) {
  LRemote.setName("Hexapod");
  LRemote.setOrientation(RC_PORTRAIT);
  LRemote.setGrid(3, 5);

  switchSideways.setText("Seitwärts");
  switchSideways.setPos(1, 1);
  switchSideways.setSize(1, 1);
  switchSideways.setColor(RC_BLUE);
  LRemote.addControl(switchSideways);

  stick.setPos(0, 2);
  stick.setSize(3, 3);
  stick.setColor(RC_GREEN);
  LRemote.addControl(stick);

  LRemote_addControls({
    &buttonRotateX, &buttonRotateY, &buttonRotateZ,
    &buttonTwist
  });
  btnGroup.addControls({
    &buttonRotateX, &buttonRotateY, &buttonRotateZ,
    &buttonTwist
  });

  LRemote.begin();
}

static void resetControls() {
  btnGroup.reset();
  _stickX = 0;
  _stickY = 0;
  _sideways = false;  // the app shows the switch "off" after reconnecting
}

static void readControls() {
  btnGroup.update();

  if (stick.isValueChanged()) {
    auto d = stick.getValue();
    _stickX = d.x;
    _stickY = d.y;
  }

  if (switchSideways.isValueChanged()) {
    _sideways = switchSideways.getValue() == 1;
  }
}

//
// -100..100 -> -1..1 with deadzone and a progressive curve
// (fine control near the center, full speed at the edge)
//
static float shapeAxis(int raw) {
  float v = raw / 100.0f;
  float a = v < 0 ? -v : v;
  if (a <= kStickDeadzone)
    return 0;
  if (a > 1)
    a = 1;
  a = (a - kStickDeadzone) / (1 - kStickDeadzone);
  a = 0.4f * a + 0.6f * a * a;
  return v < 0 ? -a : a;
}

//
// Stick like a car: up/down = speed forward/backward, left/right = steer.
// Steering without speed turns on the spot. When driving backward the
// steering is mirrored like a car in reverse (stick back-right: the rear
// moves to the right).
// With "Seitwärts" switched on, left/right walks sideways instead.
//
static hexapod::WalkCommand stickToCommand() {
  hexapod::WalkCommand cmd;
  const float x = shapeAxis(_stickX);
  const float y = shapeAxis(_stickY);

  cmd.forward = y;
  if (_sideways) {
    cmd.strafe = x;
  }
  else {
    // stick right = turn right = clockwise = negative turn
    cmd.turn = (y < -kReverseSteerThreshold) ? x : -x;
  }
  return cmd;
}

void normal_loop(void) {

  auto t0 = millis();

  // Process the incoming BLE write request
  // and translate them to control events
  LRemote.process();

  // check if we are connect by some
  // BLE central device, e.g. an mobile app
  const bool connected = LRemote.connected();

  auto mode = hexapod::MOVEMENT_STANDBY;
  hexapod::WalkCommand walk;

  if (connected) {
    if (!_wasConnected) {
      // values may be left over from the previous connection - start clean
      resetControls();
    }

    readControls();

    auto flag = btnGroup.getPressFlag();
    for (auto m = hexapod::MOVEMENT_STANDBY; m < hexapod::MOVEMENT_TOTAL; m++) {
      if (flag & (1<<m)) {
        mode = m;
        break;
      }
    }

    walk = stickToCommand();
  }
  else {
    // connection lost: stop and return to standby position
    resetControls();
  }
  _wasConnected = connected;

  // pass the time really spent since the last update, so the gait speed
  // does not depend on how long one loop iteration takes
  int elapsed = _lastUpdate ? (int)(t0 - _lastUpdate) : REACT_DELAY;
  if (elapsed > kMaxElapsed)
    elapsed = kMaxElapsed;
  else if (elapsed < 1)
    elapsed = 1;      // 0 would mean "one full step" in Movement::next()
  _lastUpdate = t0;

  hexapod::Hexapod.process(mode, walk, elapsed);

  auto spent = millis() - t0;

  if(spent < REACT_DELAY) {
    delay(REACT_DELAY-spent);
  }
}
