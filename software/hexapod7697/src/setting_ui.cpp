#include <Arduino.h>

#include "setting_ui.h"
#include "hexapod/base.h"
#include "hexapod/config.h"

#if !SERVO_TEST_ONLY

namespace {
  const int kWidth = 9;
  const int kHeight = 26;

  // The upper part consists of groups: a title line and a row of buttons
  // below it.
  const int kTitleH = 1;
  const int kButtonW = 2;
  const int kButtonH = 2;
  const int kTextW = kWidth - 2 * kButtonW;
  const int kRightX = kButtonW + kTextW;

  constexpr int titleY(int group) { return (kTitleH + kButtonH) * group; }
  constexpr int buttonY(int group) { return titleY(group) + kTitleH; }

  // group 0..3: selected servo and its calibration
  Label titleLeg("Select leg", 0, titleY(0), kWidth, kTitleH);
  Label textLeg("", kButtonW, buttonY(0), kTextW, kButtonH, RC_PINK);
  Button buttonLegPrevious(kIdLegPrevious, "<", 0, buttonY(0), kButtonW, kButtonH, RC_BLUE);
  Button buttonLegNext(kIdLegNext, ">", kRightX, buttonY(0), kButtonW, kButtonH, RC_BLUE);

  Label titleJoint("Select joint", 0, titleY(1), kWidth, kTitleH);
  Label textJoint("", kButtonW, buttonY(1), kTextW, kButtonH, RC_PINK);
  Button buttonJointPrevious(kIdJointPrevious, "<", 0, buttonY(1), kButtonW, kButtonH, RC_BLUE);
  Button buttonJointNext(kIdJointNext, ">", kRightX, buttonY(1), kButtonW, kButtonH, RC_BLUE);

  Label titleOffset("Servo offset", 0, titleY(2), kWidth, kTitleH);
  Label textOffset("0", kButtonW, buttonY(2), kTextW, kButtonH, RC_PINK);
  Button buttonOffsetDown(kIdOffsetDown, "-", 0, buttonY(2), kButtonW, kButtonH, RC_BLUE);
  Button buttonOffsetUp(kIdOffsetUp, "+", kRightX, buttonY(2), kButtonW, kButtonH, RC_BLUE);

  Label titleScale("Servo scale", 0, titleY(3), kWidth, kTitleH);
  Label textScale("0", kButtonW, buttonY(3), kTextW, kButtonH, RC_PINK);
  Button buttonScaleDown(kIdScaleDown, "-", 0, buttonY(3), kButtonW, kButtonH, RC_BLUE);
  Button buttonScaleUp(kIdScaleUp, "+", kRightX, buttonY(3), kButtonW, kButtonH, RC_BLUE);

  // group 4: servo test, the title shows angle and pulse
  Label titleTest("Servo test", 0, titleY(4), kWidth, kTitleH);
  Button buttonTestMin(-45, "-45°", 0, buttonY(4), 2, kButtonH, RC_YELLOW);
  Button buttonTestZero(0, "0°", 2, buttonY(4), 1, kButtonH, RC_YELLOW);
  Button buttonTestMax(45, "+45°", 3, buttonY(4), 2, kButtonH, RC_YELLOW);
  Button buttonStepDown(kIdStepDown, "-5°", 5, buttonY(4), 2, kButtonH, RC_ORANGE);
  Button buttonStepUp(kIdStepUp, "+5°", 7, buttonY(4), 2, kButtonH, RC_ORANGE);

  // group 5
  Label titleVersion(FIRMWARE_VERSION, 0, titleY(5), kWidth, kTitleH);
  Button buttonSave(kIdSave, "Save", 0, buttonY(5), 3, kButtonH, RC_GREEN);
  Button buttonReset(kIdReset, "Reset all (hold 2s)", 3, buttonY(5), 3, kButtonH, RC_ORANGE);
  Button buttonUpdate(kIdUpdate, "Wi-Fi update (hold 2s)", 6, buttonY(5), 3, kButtonH, RC_BLUE);

  Button buttonStartPose(kIdStartPose, "All legs: start pose / 0°", 0, titleY(6), kWidth, kButtonH, RC_GREEN);

  // battery monitor (optional hardware): adjust the shown voltage, select it
  // (total or cell), select what is measured (off, total, cells)
  const int kBatteryY = titleY(6) + kButtonH;
  Button buttonBatteryDown(kIdBatteryDown, "-", 0, kBatteryY, 1, kButtonH, RC_BLUE);
  Label textBattery("Battery off", 1, kBatteryY, 3, kButtonH, RC_PINK);
  Button buttonBatteryUp(kIdBatteryUp, "+", 4, kBatteryY, 1, kButtonH, RC_BLUE);
  Button buttonBatteryValue(kIdBatteryValue, "Total / cells", 5, kBatteryY, 2, kButtonH, RC_BLUE);
  Button buttonBatteryMode(kIdBatteryMode, "Battery mode", 7, kBatteryY, 2, kButtonH, RC_ORANGE);

  // Overview of all offsets (body / thigh / foot), arranged like the legs seen
  // from above, front at the top. For a screenshot as a backup.
  const int kOverviewY = kBatteryY + kButtonH;
  Label titleOverview("Offsets: left | body / thigh / foot | right", 0, kOverviewY, kWidth, 1);
  Label labelFront("front", 3, kOverviewY + 1, 3, 1);
  Label labelMiddle("middle", 3, kOverviewY + 2, 3, 1);
  Label labelRear("rear", 3, kOverviewY + 3, 3, 1);
  Label labelOffsets[hexapod::kLegCount] = {
    {"", 6, kOverviewY + 1, 3, 1, RC_PINK},   // front right
    {"", 6, kOverviewY + 2, 3, 1, RC_PINK},   // right
    {"", 6, kOverviewY + 3, 3, 1, RC_PINK},   // rear right
    {"", 0, kOverviewY + 3, 3, 1, RC_PINK},   // rear left
    {"", 0, kOverviewY + 2, 3, 1, RC_PINK},   // left
    {"", 0, kOverviewY + 1, 3, 1, RC_PINK},   // front left
  };

  const char *const kLegNames[hexapod::kLegCount] = {
    "front right", "right", "rear right", "rear left", "left", "front left",
  };
  const char *const kJointNames[hexapod::kJointCount] = {
    "body", "thigh", "foot",
  };
}

void setting_ui_setup(ButtonGroup &settings, ButtonGroup &tests) {
  LRemote.setName("Hexapod (S)");
  LRemote.setOrientation(RC_PORTRAIT);
  LRemote.setGrid(kWidth, kHeight);

  LRemote_addControls({
    &titleLeg, &textLeg, &buttonLegPrevious, &buttonLegNext,
    &titleJoint, &textJoint, &buttonJointPrevious, &buttonJointNext,
    &titleOffset, &textOffset, &buttonOffsetDown, &buttonOffsetUp,
    &titleScale, &textScale, &buttonScaleDown, &buttonScaleUp,
    &titleTest, &buttonTestMin, &buttonTestZero, &buttonTestMax, &buttonStepDown, &buttonStepUp,
    &buttonSave, &buttonReset,
    &titleVersion, &buttonUpdate,
    &buttonStartPose,
    &titleOverview, &labelFront, &labelMiddle, &labelRear
  });
  for (auto &label : labelOffsets)
    LRemote.addControl(label);
  LRemote_addControls({&buttonBatteryDown, &textBattery, &buttonBatteryUp, &buttonBatteryValue, &buttonBatteryMode});

  settings.addControls({
    &buttonLegPrevious, &buttonLegNext,
    &buttonJointPrevious, &buttonJointNext,
    &buttonOffsetDown, &buttonOffsetUp,
    &buttonScaleDown, &buttonScaleUp,
    &buttonSave, &buttonReset,
    &buttonUpdate,
    &buttonBatteryDown, &buttonBatteryUp, &buttonBatteryValue, &buttonBatteryMode
  });
  tests.addControls({
    &buttonTestMin, &buttonTestZero, &buttonTestMax,
    &buttonStepDown, &buttonStepUp,
    &buttonStartPose
  });
}

void setting_ui_show_servo(int leg, int joint, int offset, int scale) {
  textLeg.updateText(kLegNames[leg]);
  textJoint.updateText(kJointNames[joint]);
  textOffset.updateText(String(offset));
  textScale.updateText(String(1 + 0.01 * scale));
}

// e.g. "0/-53/-42", a "*" at the end: scaled
void setting_ui_show_offsets(int leg, const int offsets[3], bool scaled) {
  String text = String(offsets[0]) + "/" + offsets[1] + "/" + offsets[2];
  if (scaled)
    text += "*";
  if (text != labelOffsets[leg].m_text)
    labelOffsets[leg].updateText(text);
}

void setting_ui_show_angle(int angle, int us) {
  titleTest.updateText(String(angle) + "° " + us + "us");
}

void setting_ui_show_battery(const String &text) {
  if (text != textBattery.m_text)
    textBattery.updateText(text);
}

void setting_ui_show_status(const char *text) {
  titleVersion.updateText(text);
}

#endif
