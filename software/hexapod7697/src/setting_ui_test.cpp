#include <Arduino.h>

#include "setting_ui.h"
#include "hexapod/config.h"

#if SERVO_TEST_ONLY

// The test firmware has only these buttons, for front right / thigh.
// The steps of 10 us are for finding the pulse where a servo jumps back.
namespace {
  const int kWidth = 9;
  const int kHeight = 24;

  Label labelTest("front right thigh", 0, 0, kWidth, 2);
  Label labelResult("0°", 0, 3, kWidth, 2, RC_PINK);
  Button buttonTestMin(-90, "-90°", 0, 6, 3, 5, RC_YELLOW);
  Button buttonTestZero(0, "0°", 3, 6, 3, 5, RC_GREEN);
  Button buttonTestMax(85, "+85°", 6, 6, 3, 5, RC_YELLOW);
  Button buttonStepDown(kIdStepDown, "-1°", 0, 11, 4, 3, RC_ORANGE);
  Button buttonStepUp(kIdStepUp, "+1°", 5, 11, 4, 3, RC_ORANGE);
  Label labelVersion(FIRMWARE_VERSION, 0, 14, kWidth, 1);
  Button buttonUpdate(kIdUpdate, "Wi-Fi update (hold 2s)", 6, 16, 3, 2, RC_BLUE);
}

void setting_ui_setup(ButtonGroup &settings, ButtonGroup &tests) {
  LRemote.setName("Hexapod (T)");
  LRemote.setOrientation(RC_PORTRAIT);
  LRemote.setGrid(kWidth, kHeight);

  LRemote_addControls({
    &labelTest, &labelResult,
    &buttonTestMin, &buttonTestZero, &buttonTestMax,
    &buttonStepDown, &buttonStepUp,
    &labelVersion, &buttonUpdate
  });

  settings.addControls({&buttonUpdate});
  tests.addControls({
    &buttonTestMin, &buttonTestZero, &buttonTestMax,
    &buttonStepDown, &buttonStepUp
  });
}

void setting_ui_show_servo(int, int, int, int) {
}

void setting_ui_show_offsets(int, const int[3], bool) {
}

void setting_ui_show_angle(int angle, int us) {
  labelResult.updateText(String(angle) + "° " + us + "us");
}

void setting_ui_show_battery(const String &) {
}

void setting_ui_show_status(const char *text) {
  labelVersion.updateText(text);
}

#endif
