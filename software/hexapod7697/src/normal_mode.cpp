#include <Arduino.h>

#include "normal_mode.h"
#include "battery.h"
#include "wifi_update.h"
#include "hexapod/config.h"
#include "hexapod/hexapod.h"
#include "linkit_control/ui_controls.h"

using hexapod::Hexapod;

namespace {

  // Upper limit for the time passed to one movement update. Avoids that the
  // legs jump after a long pause (e.g. a stalled BLE stack).
  const int kMaxElapsed = 50;

  // Stick: values below this (part of full scale) are ignored, avoids creeping
  const float kStickDeadzone = 0.08f;

  // hold time of the update button, ms
  const uint32_t kUpdateHold = 2000;

  //
  // UI layout (12 x 14 grid, portrait)
  //
  //   Version        |   Wi-Fi update
  //   Pitch  | Roll  | Circle | Twist
  //   Lie down / Up  |         Attack
  //   +--------------------+  Higher
  //   |      Joystick      |
  //   | up/down: fwd/back  |   Look
  //   | left/right: steer  |
  //   +--------------------+   Lower
  //   <-------- Sideways -------->
  //
  // With the battery monitor (optional) the first row is
  //   Version  |  Battery  |  Wi-Fi update
  //
  const int kGridWidth = 12;
  const int kGridHeight = 14;

  LRemoteJoyStick stick;

  // Poses, played while the button is held. The id is the movement. If more
  // than one is pressed, the first one is played.
  Button poseButtons[] = {
    {hexapod::MOVEMENT_ROTATEX, "Pitch", 0, 1, 3, 2, RC_YELLOW},
    {hexapod::MOVEMENT_ROTATEY, "Roll", 3, 1, 3, 2, RC_YELLOW},
    {hexapod::MOVEMENT_ROTATEZ, "Circle", 6, 1, 3, 2, RC_YELLOW},
    {hexapod::MOVEMENT_TWIST, "Twist", 9, 1, 3, 2, RC_YELLOW},
  };

  // the other buttons are used directly, not by their id
  const int kNoId = -1;

  // lie down and switch the servos off, press again to stand up
  Button buttonRest(kNoId, "Lie down / Up", 0, 3, 6, 2, RC_ORANGE);

  // body height, moves while the button is held
  Button buttonLower(kNoId, "Lower", 9, 10, 3, 2, RC_BLUE);
  Button buttonHigher(kNoId, "Higher", 9, 5, 3, 2, RC_BLUE);

  // Switches Look on and off: joystick and slider tilt and turn the body
  // instead of walking.
  Button buttonLook(kNoId, "Look", 9, 7, 3, 3, RC_PINK);

  // Sideways slider, also together with the stick. It is a joystick, only
  // left/right is used: a joystick goes back to the center when released, an
  // LRemote slider would stay and the hexapod would walk on. The web remote
  // draws a wide, flat joystick as a slider.
  LRemoteJoyStick stickSide;

  // attack gesture with the front legs, once per press
  Button buttonAttack(kNoId, "Attack", 6, 3, 6, 2, RC_ORANGE);

  Label labelVersion(FIRMWARE_VERSION, 0, 0, 6, 1);
  Button buttonUpdate(kNoId, "Wi-Fi update (2s)", 6, 0, 6, 1, RC_GREY);

  // Only added if the battery monitor is switched on. Added last: the other
  // controls keep their index.
  Label labelBattery("", 4, 0, 3, 1, RC_PINK);
  const uint32_t kBatteryShowInterval = 1000;   // ms
  uint32_t batteryShown = 0;

  // everything that moves the standing hexapod, greyed out while it does not stand
  DisabledControls motionControls({
    &stick, &stickSide, &poseButtons[0], &poseButtons[1], &poseButtons[2], &poseButtons[3],
    &buttonLower, &buttonHigher, &buttonLook, &buttonAttack
  });

  ButtonGroup buttons;

  // control states tracked from events, so they can be cleared on disconnect
  // (LRemote keeps the last received value)
  int stickX = 0;     // -100..100, + right
  int stickY = 0;     // -100..100, + up
  int sideX = 0;      // -100..100, + right

  bool lookOn = false;

  // After Look the hexapod must not walk off with a stick that is still
  // deflected: walking is possible again when stick and slider were released.
  bool walkLocked = false;

  // detects the start of a press
  class PressEdge {
  public:
    bool started(bool pressed) {
      const bool result = pressed && !last_;
      last_ = pressed;
      return result;
    }
    void reset() { last_ = false; }

  private:
    bool last_ = false;
  };

  PressEdge restEdge;
  PressEdge attackEdge;
  PressEdge lookEdge;
  PressEdge updateEdge;

  bool updateHandled = false;     // this press has already been used
  uint32_t updateSince = 0;
  bool updatePending = false;     // restart as soon as it lies

  bool wasConnected = false;
  uint32_t lastUpdate = 0;

  // While Look is on, "Look on" replaces the version. The web remote then
  // highlights the button with this name.
  void setLook(bool on) {
    if (on == lookOn)
      return;
    lookOn = on;
    labelVersion.updateText(on ? "Look on" : FIRMWARE_VERSION);
  }

  void resetControls() {
    setLook(false);
    buttons.reset();
    restEdge.reset();
    attackEdge.reset();
    lookEdge.reset();
    updateEdge.reset();
    stickX = 0;
    stickY = 0;
    sideX = 0;
    walkLocked = false;
  }

  void readControls() {
    buttons.update();

    if (stick.isValueChanged()) {
      const auto d = stick.getValue();
      stickX = d.x;
      stickY = d.y;
    }

    if (stickSide.isValueChanged())
      sideX = stickSide.getValue().x;
  }

  // Update over Wi-Fi, button held for 2 s: lie down, then restart. The
  // PCA9685 keeps the servos where they are during the restart, but the new
  // start would throw the standing hexapod.
  // Standing up again ("Lie down / Up") cancels it.
  void handleUpdateButton() {
    const bool pressed = buttonUpdate.pressed();
    if (updateEdge.started(pressed)) {
      updateHandled = false;
      updateSince = millis();
    }
    if (!pressed || updateHandled || millis() - updateSince < kUpdateHold)
      return;

    updateHandled = true;
    if (!wifi_update_configured()) {
      labelVersion.updateText("no WiFi config");
      return;
    }
    setLook(false);
    labelVersion.updateText("Update ...");
    Hexapod.lieDown();
    updatePending = true;
  }

  // also without connection: the hexapod lies down anyway
  void processUpdate() {
    if (!updatePending)
      return;
    if (Hexapod.wantsUp()) {
      updatePending = false;
      labelVersion.updateText(FIRMWARE_VERSION);
    }
    else if (Hexapod.lying()) {
      updatePending = false;
      if (!wifi_update_request())   // restarts
        labelVersion.updateText("Update failed");
    }
  }

  // Total voltage or both cells ("3.9/3.9 V"). Too low: total or weaker cell.
  // The web remote shows a text that starts with "LOW" or "EMPTY" in red.
  void showBattery() {
    const int all = battery.millivolt(Battery::ALL);
    const int cell1 = battery.millivolt(Battery::CELL1);
    const int cell2 = battery.millivolt(Battery::CELL2);
    const bool cells = battery.cellsValid();

    String text;
    if (battery.state() == Battery::UNKNOWN)
      text = "Battery ?";
    else if (battery.state() == Battery::EMPTY)
      text = "EMPTY";
    else if (battery.state() == Battery::LOW_VOLTAGE)
      text = "LOW " + Battery::text(cells ? battery.weakerCell() : all, 1) + " V";
    else if (cells)
      text = Battery::text(cell1, 1) + "/" + Battery::text(cell2, 1) + " V";
    else if (battery.mode() == Battery::CELLS)
      text = "Cells ?";     // only the total voltage is watched
    else
      text = Battery::text(all, 1) + " V";
    if (text != labelBattery.m_text)
      labelBattery.updateText(text);
  }

  // also without connection: an empty battery must not be discharged further
  void processBattery() {
    if (!battery.enabled())
      return;
    if (battery.process())
      Hexapod.lieDown();
    if (millis() - batteryShown >= kBatteryShowInterval) {
      batteryShown = millis();
      showBattery();
    }
  }

  //
  // -100..100 -> -1..1 with deadzone and a progressive curve
  // (fine control near the center, full speed at the edge)
  //
  float shapeAxis(int raw) {
    const float v = raw / 100.0f;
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
  // Up/down = speed forward/backward, left/right = turn. Stick right always
  // turns the front to the right: forward, backward and on the spot. So the
  // turning direction never changes while walking (stick back-right: the rear
  // moves to the left).
  // The slider adds a sideways movement. The gait limits the speed of the
  // combined movement.
  //
  hexapod::WalkCommand walkCommand() {
    hexapod::WalkCommand cmd;

    cmd.forward = shapeAxis(stickY);
    cmd.turn = -shapeAxis(stickX);    // stick right = turn right = clockwise = negative turn
    cmd.strafe = shapeAxis(sideX);
    return cmd;
  }

  // Look: stick up/down = front up/down, left/right = turn the body, slider =
  // lean to this side. The feet stay where they are.
  hexapod::LookCommand lookCommand() {
    hexapod::LookCommand cmd;
    cmd.active = lookOn;
    if (cmd.active) {
      cmd.up = shapeAxis(stickY);
      cmd.right = shapeAxis(stickX);
      cmd.lean = shapeAxis(sideX);
    }
    return cmd;
  }

  hexapod::MovementMode pressedPose() {
    for (const auto &button : poseButtons) {
      if (button.pressed())
        return static_cast<hexapod::MovementMode>(button.id());
    }
    return hexapod::MOVEMENT_STANDBY;
  }

  // Time really spent since the last update, so the gait speed does not
  // depend on how long one loop iteration takes. At least 1 ms.
  int elapsedSinceLastUpdate(uint32_t now) {
    int elapsed = lastUpdate ? (int)(now - lastUpdate) : hexapod::config::movementInterval;
    if (elapsed > kMaxElapsed)
      elapsed = kMaxElapsed;
    else if (elapsed < 1)
      elapsed = 1;
    lastUpdate = now;
    return elapsed;
  }

}

void normal_setup() {
  LRemote.setName("Hexapod");
  LRemote.setOrientation(RC_PORTRAIT);
  LRemote.setGrid(kGridWidth, kGridHeight);

  stick.setPos(0, 5);
  stick.setSize(9, 7);
  stick.setColor(RC_GREEN);

  stickSide.setText("Sideways");
  stickSide.setPos(0, 12);
  stickSide.setSize(12, 2);
  stickSide.setColor(RC_BLUE);

  LRemote_addControls({&stick, &stickSide});
  for (auto &button : poseButtons) {
    LRemote.addControl(button);
    buttons.addControls({&button});
  }
  LRemote_addControls({
    &buttonRest, &buttonLower, &buttonHigher, &buttonLook, &buttonAttack, &labelVersion, &buttonUpdate,
    &motionControls
  });
  if (battery.enabled()) {
    labelVersion.setSize(4, 1);
    buttonUpdate.setPos(7, 0);
    buttonUpdate.setSize(5, 1);
    LRemote.addControl(labelBattery);
  }
  buttons.addControls({
    &buttonRest, &buttonLower, &buttonHigher, &buttonLook, &buttonAttack, &buttonUpdate
  });

  LRemote.begin();
}

void normal_loop() {
  const uint32_t start = millis();

  // Process the incoming BLE write request
  // and translate them to control events
  LRemote.process();

  auto pose = hexapod::MOVEMENT_STANDBY;
  hexapod::WalkCommand walk;
  hexapod::LookCommand look;
  int height = 0;

  const bool connected = LRemote.connected();
  // Connection lost: stop and return to standby position. New connection:
  // values may be left over from the previous one, start clean.
  if (!connected || !wasConnected)
    resetControls();
  wasConnected = connected;

  if (connected) {
    readControls();

    if (restEdge.started(buttonRest.pressed()))
      Hexapod.toggleRest();
    if (attackEdge.started(buttonAttack.pressed()))
      Hexapod.attack();
    handleUpdateButton();

    height = (buttonHigher.pressed() ? 1 : 0) - (buttonLower.pressed() ? 1 : 0);
    pose = pressedPose();

    // everything else that moves the body ends Look
    if (lookEdge.started(buttonLook.pressed()))
      setLook(!lookOn);
    if (buttonAttack.pressed() || pose != hexapod::MOVEMENT_STANDBY || !Hexapod.standing())
      setLook(false);
    look = lookCommand();
    walk = walkCommand();
    if (look.active)
      walkLocked = true;
    else if (walk.isZero())
      walkLocked = false;
    if (walkLocked)
      walk = hexapod::WalkCommand();
  }

  Hexapod.moveHeight(height);
  Hexapod.look(look);
  Hexapod.process(pose, walk, elapsedSinceLastUpdate(start));
  processUpdate();
  processBattery();
  motionControls.setDisabled(!Hexapod.standing());

  const uint32_t spent = millis() - start;
  if (spent < (uint32_t)hexapod::config::movementInterval)
    delay(hexapod::config::movementInterval - spent);
}
