#include "src/setting_mode.h"
#include "src/normal_mode.h"
#include "src/wifi_update.h"
#include "src/battery.h"

#include "src/hexapod/config.h"
#include "src/hexapod/debug.h"
#include "src/hexapod/hexapod.h"
#include "src/hexapod/hal/storage.h"

static const int kUsrButtonPin = 6;
static const int kBootWait = 2000;    // ms, time to press the USR button

// false: normal mode, true: setting mode (for servo calibration)
static bool settingMode = false;

static void logOutput(const char* log) {
  Serial.println(log);
}

// LED on, returns true if the USR button is pressed during this time
static bool waitForUsrButton() {
  bool pressed = false;
  digitalWrite(LED_BUILTIN, HIGH);

  pinMode(kUsrButtonPin, INPUT);
  for (int t = 0; t < kBootWait && !pressed; t += 100) {
    pressed = digitalRead(kUsrButtonPin) == HIGH;
    if (!pressed)
      delay(100);
  }

  digitalWrite(LED_BUILTIN, LOW);
  return pressed;
}

void setup() {
  Serial.begin(115200);
  Serial.println("Starting... " FIRMWARE_VERSION);

  pinMode(LED_BUILTIN, OUTPUT);

  // Workaround for beta PCB
  pinMode(2, INPUT);
  pinMode(3, INPUT);

  // used by the update, the calibration and the battery monitor
  hexapod::hal::storageBegin();

  // does not return if a firmware update was requested
  wifi_update_boot();

#if SERVO_TEST_ONLY
  settingMode = true;
#else
  settingMode = waitForUsrButton();
#endif

  battery.begin();

  hexapod::initLogOutput(logOutput, millis);
  hexapod::Hexapod.init(settingMode);

  if (settingMode)
    setting_setup();
  else
    normal_setup();

  Serial.print("Started, mode=");
  Serial.println(settingMode ? 1 : 0);
}

void loop() {
  if (settingMode)
    setting_loop();
  else
    normal_loop();
}
