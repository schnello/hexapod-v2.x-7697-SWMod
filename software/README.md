# Software

* `hexapod7697`: the firmware for the LinkIt 7697 (Arduino, C++)
* `pathTool`: a Python program that generates the tables for the pose buttons
* `tools/make_ota.py`: packs a compiled firmware for the update over Wi-Fi

[Build and upload](#build-and-upload) · [Update over Wi-Fi](#update-over-wi-fi) · [Start up](#start-up) ·
[Remote control](#remote-control) · [Gait](#gait) · [Setting mode](#setting-calibration-mode-ui) ·
[Calibration step by step](CALIBRATION.md) · [Changes](#changes-in-this-fork)

> Use at your own risk, without warranty: see the [disclaimer and safety notes](../DISCLAIMER.md).

## hexapod7697

Files/Folder | Description |
------------ | ----------- |
src/normal_mode | joystick control (walking) and pose buttons |
src/setting_mode | calibration, servo test |
src/setting_ui, src/setting_ui_test | remote layout of the setting mode and of the servo test firmware |
src/battery | battery monitor (optional hardware, off by default) |
src/wifi_update | update over Wi-Fi (started by a button in both modes), Wi-Fi settings by the serial port |
src/linkit_control/ | UI control helper |
src/hexapod | hexapod class: standing up, walking, poses, body height |
src/hexapod/gait | real-time insect-like gait for joystick walking |
src/hexapod/posture | standing up and lying down, servos off while lying |
src/hexapod/gesture | attack gesture with the front legs |
src/hexapod/movement | plays the predefined movements of `movement_table.h` (poses) |
src/hexapod/config.h | dimensions, timing and all gait limits |
src/hexapod/leg | one leg: foot position to servo angles |
src/hexapod/kinematics | kinematics of a leg (forward and inverse) |
src/hexapod/servo | angle to pulse width, limits of each joint |
src/hexapod/calibration | offsets and scales of all servos, slow test moves of the setting mode |
src/hexapod/hal | hardware abstraction layer (PCA9685 driver, values in the flash) |

> The firmware uses C++11 and the STL. This can be a problem when porting it to a small Arduino.

### Build and upload

Requirements:

* Arduino IDE or `arduino-cli` with the board package **LinkIt 7697** (`LinkIt:linkit_rtos:linkit_7697`, tested with 0.10.21)
* No additional libraries. The PCA9685 servo driver is built in (`src/hexapod/hal/pwm.cpp`):
  current versions of the Adafruit PWM Servo Driver library depend on *Adafruit BusIO*,
  which does not compile for the LinkIt 7697.

Install the board package (once). MediaTek's own package index (`download.labs.mediatek.com`) is offline, so this
repository contains a copy, [`package_mtk_linkit_7697_index.json`](package_mtk_linkit_7697_index.json). It is reduced to
version 0.10.21, and the missing checksums are added (`arduino-cli` refuses to install without them). The packages
themselves are still downloaded from MediaTek's GitHub releases and from arduino.cc.

* Arduino IDE: add this URL in *File > Preferences > Additional boards manager URLs*, then install **LinkIt 7697** in the
  boards manager:
  `https://raw.githubusercontent.com/schnello/hexapod-v2.x-7697-SWMod/master/software/package_mtk_linkit_7697_index.json`
* `arduino-cli` (tested with 1.3.1 on Windows and Linux):

```
arduino-cli core update-index --additional-urls https://raw.githubusercontent.com/schnello/hexapod-v2.x-7697-SWMod/master/software/package_mtk_linkit_7697_index.json
arduino-cli core install LinkIt:linkit_rtos@0.10.21 --additional-urls https://raw.githubusercontent.com/schnello/hexapod-v2.x-7697-SWMod/master/software/package_mtk_linkit_7697_index.json
```

Upload in the Arduino IDE as usual, or with `arduino-cli`:

```
arduino-cli compile --fqbn LinkIt:linkit_rtos:linkit_7697 software/hexapod7697
arduino-cli upload  --fqbn LinkIt:linkit_rtos:linkit_7697 -p COM3 software/hexapod7697
```

> If the build fails in the LinkIt core with errors like `macro "min" passed 3 arguments`, the
> wrong ARM compiler was picked (e.g. a newer `arm-none-eabi-gcc` of another board package).
> The LinkIt core needs `arduino:arm-none-eabi-gcc 4.8.3-2014q1`; pass its path explicitly:
> `--build-property "runtime.tools.arm-none-eabi-gcc.path=<Arduino15>/packages/arduino/tools/arm-none-eabi-gcc/4.8.3-2014q1"`

### Servo test firmware

For testing new servos before they are mounted. Set `SERVO_TEST_ONLY` to `1` in `src/hexapod/config.h`
(or build with `--build-property "build.extra_flags=-DSERVO_TEST_ONLY=1"`) and upload.

* Starts directly in the setting mode UI, without the USR button. Device name: `Hexapod (T)`.
* Only a few test buttons, for `front right` / `thigh`: `-90°` (2400 us), `0°` (1500 us), `+85°` (650 us),
  steps of 1° (10 us, 500 to 2500 us) and `Wi-Fi update`. Only for loose servos without arm.
* The calibration in the flash is not used; there is no `Save` and no `Reset all`.
  Only an outdated calibration is deleted once, see `kCalibrationVersion`.
* It never walks. All 18 channels are driven to 0° at start, so connect only the servo to be tested.

Upload the normal firmware (`SERVO_TEST_ONLY 0`) afterwards.

### Update over Wi-Fi

The first firmware with this function has to be uploaded by USB. After that:

1. Once, by USB: start the setting mode (or the servo test firmware), open the serial monitor (115200 baud,
   line ending "Newline") and enter `ssid <name>`, `pass <password>` and `url http://<ip>:8080/hexapod-ota.bin`.
   `show` prints the settings without the password. They are stored in the flash of the board only.
2. Pack the compiled firmware: `python3 software/tools/make_ota.py <firmware>.bin hexapod-ota.bin`
3. Serve it in the local network: `python3 -m http.server 8080` in the folder of `hexapod-ota.bin`.
4. Hold `Wi-Fi update` for 2 s, in normal or setting mode. In normal mode the hexapod lies down first
   ("Lie down / Up" cancels it). The board restarts, downloads and restarts again.
   Keep the power on. The label above the buttons shows the firmware version (`FIRMWARE_VERSION`).

If Wi-Fi or the download fails, the LED blinks fast for 3 s and the old firmware starts. The boot loader checks
the package (SHA-1) before it overwrites anything. The download is plain HTTP without a signature: use it only in
your own network. A firmware that does not start can only be replaced by USB.

### Calibration after a servo change

`kCalibrationVersion` in `src/hexapod/config.h` is stored together with the calibration. If it differs, the old
calibration is set to 0 once at the next start; the old values are printed on the serial port.

### Start up

1. After power on the LED lights for 2 s. Press the USR button now to enter the setting mode (see below).
2. Normal mode: the legs stretch out one after the other while the body lies on the ground. This first move is
   fast, because the servos do not report their position: keep about 25 cm around the center free.
   Then the feet move inward in the air, push the body up and step to the standby position in pairs
   (about 11 s, see `src/hexapod/posture.h` and `kRest...` / `kStandUpDuration` in `config.h`).
3. Bluetooth is ready while the hexapod stands up, connect with the remote (device name `Hexapod`).

![Lying pose](files/start_pose.png)

Before switching off press **Lie down / Up**: the hexapod lies down the same way backward and switches
the servos off. The legs are then already in the start pose for the next power on.

### Remote control

The LRemote app is no longer available for current phones. Use the browser based replacement in
[`docs/remote`](../docs/remote/) (Web Bluetooth, speaks the LRemote protocol, loads the layout from the robot).

#### Normal Mode UI

```
 Version         | Wi-Fi update
 Pitch  | Roll   | Circle | Twist
 Lie down / Up   | Attack
+---------------------+
|                     |  Higher
|      Joystick       |  Look
|                     |  Lower
+---------------------+
 <--------- Sideways --------->
```

<img src="files/remote_ui.png" width="260" alt="Web remote in normal mode (demo view)">

* **up / down**: walk forward / backward, more stick = faster
  (first longer steps, then faster steps, then the next faster gait)
* **left / right**: turn – combined with up/down the hexapod walks curves, without up/down it turns on the spot.
  Right always turns the front to the right, also when walking backward (the rear then moves to the left).
* **Sideways** (slider): walk sideways, further out = faster (up to 100 mm/s). Released it returns to the center and the
  hexapod stops. Together with the stick it walks diagonally or in curves; the gait limits the speed of the combined
  movement.
* **Releasing the stick**: the hexapod slows down and puts all feet back to the standby position.
* **Pitch, Roll, Circle, Twist**: play the predefined movements while held: tilt forward / backward, tilt sideways,
  let the tilt go round in a circle, turn the body left / right. If the hexapod is walking, it first puts its feet down.
* **Lie down / Up**: lie down with stretched legs and switch the servos off, press again to stand up.
  A press during the move turns it around. If the hexapod is walking, it stops first.
  While it does not stand (lying, lying down, getting up), the web remote greys out the stick, the slider, the poses,
  `Lower` / `Higher`, `Look` and `Attack`; the firmware ignores them.
* **Lower / Higher**: moves the body slowly while held, 10 mm down to 25 mm up from the standby
  height, also while walking. The feet stay where they are. Away from the standby height the steps get shorter and
  walking slower (about 55 mm/s at the bottom, 60 mm/s at the top). Poses and lying down go back to the standby
  height first; after a pose it stays there.
* **Look**: press once to switch it on, again to switch it off. While it is on, joystick and slider move the body
  instead of walking, the feet stay on the ground, and the first row shows `Look on` instead of the version.
  Up / down: front up / down, left / right: turn the body (up to 15°), slider: lean to this side (tilt up to 11°, less
  near the lowest and highest body height). Release joystick and slider or switch it off: the body goes back to level.
  A pose, `Attack`, `Lie down / Up` and a lost connection switch it off, too. If the hexapod is walking, it stops
  first. After `Look` release stick and slider once before walking again.
* **Attack**: the body moves 40 mm back, both front legs rise and strike forward twice, then the hexapod
  returns to standby (6.4 s, `src/hexapod/gesture.cpp`). Once per press; walking stops first, the body goes to the
  standby height. It is always played to the end, also if the connection is lost. Keep about 25 cm in front free.
* **Wi-Fi update**: hold for 2 s, see [Update over Wi-Fi](#update-over-wi-fi).
* **Battery** (only with the optional [battery monitor](#battery-monitor)): voltage, between version and update button.
* **Connection lost**: the hexapod stops and returns to the standby position (if it lies, it stays there).
  Buttons and stick are reset, so it does not walk on after reconnecting.

#### Battery monitor

Optional: it needs a voltage divider at A0 (and one at A1 for the single cells), see [electronics](../electronics/README.md#battery-monitor-optional). It is
**off by default**. Without the hardware leave it off, an open input gives random values. Off: nothing is measured or
shown and the hexapod never lies down because of the battery.

Set it up in the [setting mode](#setting-calibration-mode-ui):

1. **Battery mode** changes between off, total voltage (`7.84 V`) and cells (`Total 7.84 V`).
2. Adjust the voltage with **-** / **+** until it matches a multimeter at the battery.
3. Only with cells: **Total / cells** shows the total voltage, cell 1 or cell 2. Adjust cell 1 (minus to the middle of the
   balance plug), too. Cell 2 is the difference and is only shown.
4. Press **Save**.

`?` after the value means that it is not possible for this battery. The setting survives restarts and
updates, `Reset all` does not change it.

For a LiPo with 2 cells, values in `src/hexapod/config.h`:

Voltage | Remote | Hexapod
------- | ------ | -------
above 7.0 V | `7.6 V` | normal
below 7.0 V | `LOW 6.9 V` (red) until it is above 7.1 V again | normal
below 6.6 V for 10 s | `EMPTY` (red) | lies down and switches the servos off, also without connection
below 5 V or above 9 V | `Battery ?` | normal: not connected or not adjusted

With cells the remote shows both (`3.9/3.9 V`), and the weaker one counts: `LOW 3.4 V` below 3.5 V until it is above 3.55 V
again, `EMPTY` and lying down when it is below 3.3 V for 10 s. `Cells ?`: the cell voltage at A1 is not possible (e.g. broken
wire), then the total voltage is watched as in the table.

* The value is smoothed over about 1 s, short drops when many servos start do not count.
* After lying down it can stand up again, e.g. to get out of the way. It lies down again if the voltage is still too low.
* Without the cells a single weak cell can be too low before the total voltage is: check the cells when charging.
* The servos are off when it lies, but the electronics still use the battery. **Unplug the battery** after use.

#### Gait

The gait is computed in real time (`src/hexapod/gait.cpp`) and changes with the speed like in insects:

| Speed | Gait | Legs on the ground |
|---|---|---|
| slow | wave gait – one leg after the other, on each side from rear to front | 5 |
| medium | tetrapod gait – two legs at a time (diagonal pairs) | 4 |
| fast (off by default) | tripod gait – front and rear leg of one side with the middle leg of the other side | 3 |

* The tripod gait is switched off (`kGaitTripod`) to protect the servos: with 3 legs on the ground the
  middle leg carries about 59 % of the weight. At least 4 legs stand on the ground, top speed is 100 mm/s.
* The slower the gait, the longer each leg stands, so the load is spread over more legs.
* A leg only lifts when its neighbors (same side and opposite leg) stand on the ground.
* When the gait changes, the new gait continues from where the legs are.
* Stance feet follow the exact rotation around the turning center: curves without slipping feet.
* The body never moves faster than the legs can step (also while speeding up), so the feet do not slip.
* Step length and lift height are limited so every joint stays within its range
  (computed with the leg kinematics and joint limits, also depending on the body height).
* Speed changes are ramped, swings start and end without horizontal speed and set the foot down vertically.

Main settings in `src/hexapod/config.h`:

Setting | Default | Meaning
------- | ------- | -------
kGaitTripod | false | allow the fast tripod gait (doubles the possible top speed, raise kGaitMaxSpeed and kGaitMaxTurn, too)
kGaitMaxSpeed | 100 mm/s | speed at full stick (at most kGaitHalfStrideMax / kGaitSwingTimeMin without tripod)
kGaitMaxTurn | 0.6 rad/s | turn rate at full stick (~34 °/s)
kGaitHalfStrideMax | 40 mm | longest step at standby height: foot offset from its standby position
kGaitLift | 25 mm | foot lift (lower when the foot is close to the body)
kGaitSwingTimeMin | 0.4 s | fastest swing of a leg (servo speed)
kGaitAccel / kGaitTurnAccel | 320 mm/s² / 2 rad/s² | speed ramps
kHeightMin / kHeightMax | -10 / 25 mm | range of the body height (table `kReach` in `gait.cpp` belongs to it)
kHeightSpeed | 15 mm/s | speed of the body height adjustment
kLookTilt / kLookTurn | 11° / 15° | `Look`: largest tilt and turn of the body
kLookSpeed | 40 °/s | speed of `Look`
kAttackShift | 40 mm | attack gesture: way of the body to the rear, takes load off the middle legs
kStandUpDuration | 3000 ms | time for lifting the body when standing up
kRestPullDuration | 2500 ms | time for moving the feet inward (or outward when lying down) in the air
kRestStepDuration | 1500 ms | time for the step of each leg pair to the standby position
kRestReach / kRestZ | 155.5 mm / -2.4 mm | stretched pose: foot tip from joint 1, height relative to the joints
kRestFootReach / kRestFootZ | 115 mm / -12 mm | where the feet are put down before the body is lifted
kCalibrationSpeed | 90 °/s | speed of the servos in the setting mode
kCalibrationStartSpeed | 30 °/s | setting mode: speed from the start pose to 0° after power on

#### Setting (Calibration) Mode UI

![setting](files/setting_mode.png)

Press the USR button within 2 s after power on, while the LED is lit. The remote then shows the device `Hexapod (S)`
with this layout.

It adjusts each servo so that the joint is straight at 0°. The complete procedure from the loose servo to the first
start is described in [CALIBRATION.md](CALIBRATION.md). In short:

1. Select leg and joint (`body`, `thigh`, `foot`).
2. Press `0°` and adjust `Servo offset` until the joint is straight. Check `-45°` / `+45°` and adjust
   `Servo scale` only if the joint turns too far or not far enough to both sides
   ([offset or scale?](CALIBRATION.md#offset-or-scale)).
3. Press `Save` to store all values in the flash.

After replacing a servo, reset its offset and scale to 0 first: the stored values belong to the old servo.

* **-5° / +5°**: moves the selected joint in steps of 5° from its current test angle: `thigh` and `foot`
  -90° to +90° (600 to 2400 us), `body` -45° to +45°. The label above shows angle and pulse width.
  Stop and go back with `0°` as soon as the servo hums.
  Walking and poses keep the normal limits (body ±45°, thigh -45° to +75°, foot ±60°).
* All moves in this mode are at reduced speed (90 °/s, `kCalibrationSpeed`), 45° take 0.5 s. The label shows the end of the move.
* **After power on** the legs are assumed to be in the start pose of the normal mode (lying, stretched). They hold it
  for 1 s and then move slowly to 0° (30 °/s, `kCalibrationStartSpeed`, about 2 s). The servos do not report their
  position: legs that are somewhere else first jump to the start pose at full speed. So lie down with
  **Lie down / Up** before restarting into the setting mode, and support the body.
* **All legs: start pose / 0°**: moves all legs to the pose in which the normal mode starts after power on
  (body 0°, thigh +20°, foot +59°, see [Start up](#start-up)). Pressed again, all joints go back to the calibration
  pose (0°). Support the body before: at 0° the feet push down, and all 18 servos move at the same time.
  Offsets are not changed.
* **Battery mode, Total / cells, - / +**: only with the optional [battery monitor](#battery-monitor). The hexapod does not react to
  the battery in this mode.
* **Overview of all offsets** at the bottom: body / thigh / foot of each leg, arranged like the legs seen from above,
  front at the top. `*` means that a scale of this leg is not 1.0. It shows the values as used now, also before `Save`.
  A screenshot is a backup of the calibration.
* **Reset all (hold 2s)**: sets offset and scale of all 18 servos to 0 and writes this to the flash.
  The old values are printed on the serial port (115200 baud) before.
* **Save** stores the calibration and the battery setting.
* **Wi-Fi update (hold 2s)**: see [Update over Wi-Fi](#update-over-wi-fi). Press `Save` before, unsaved values are lost.
* `0°` is 1500 us for all 18 servos. In older versions it was 1550 us for the thigh and 1400 us for body and foot:
  after updating a robot that was assembled with an older version, mount the servo arms again and recalibrate.
* The tested MG92B have no end stop. At 520 us they jump the long way round, at 2500 us they still hold. The
  firmware never gets there, but a servo that was turned beyond this range by hand while switched off also takes the
  long way at power on. Mount the arms at `0°` as exactly as possible, so that the leg cannot leave the range.

> Do not hold the USR button while switching on, press it right after the LED lights up.

### Changes in this fork

* Joystick control with real-time insect-like gait (wave / tetrapod, optional tripod), curves, sideways walking
  by a slider that can be combined with the stick
* Slow stand up after power on from a stretched pose, lie down with servos off by button
* Body height adjustable from the remote, also while walking
* Attack gesture with the front legs
* Look: tilt and turn the body with the joystick
* Optional battery monitor (total voltage or both cells): voltage in the remote, warning, lies down when the battery is empty
* Walking slowed down to 100 mm/s, so that the joints do not have to move faster than the servos can
* 0° is the same pulse (1500 us) for all servos; pulse limits keep away from the point where the servos jump
* Setting mode: slow moves, 5° steps up to ±90°, display of angle, pulse width and firmware version, reset of all values,
  overview of all 18 offsets
* Walking backward turns in the same direction as walking forward (no mirrored steering)
* Servo test firmware, update over Wi-Fi
* Hexapod stops on connection loss, no walking on with stale button states after reconnecting;
  in setting mode a held button no longer keeps changing the calibration after a connection loss
* Servo angle limit of the thigh joint fixed (was clamped to ±60° instead of -45°..75°)
* Leg kinematics protected against unreachable positions (no random servo values)
* Movement timing uses the real elapsed time; I²C at 400 kHz
* Calibration data in flash is checked before use; bounded log output
* Built-in PCA9685 driver, no external library needed

## pathTool

* Python compatibility:
    * 3.x: ok.
    * 2.x: not verified. 
* Required package
    * numpy: `pip3 install numpy`

The generated `movement_table.h` contains the poses of the buttons Pitch, Roll, Circle and Twist (`rotatex`,
`rotatey`, `rotatez`, `twist`). Walking with the joystick does not use tables (see `gait.cpp`), so the scripts for walking (`forward.py`, `turnleft.py`, ...) are not part of the default
output. `--paths <name> ...` selects other scripts; a new pose also needs an entry in `movement.h` and `movements.cpp`.

Run it in `software/pathTool/src` and write directly into the firmware folder:

```
python3 main.py --outPath ../../hexapod7697/src/hexapod/movement_table.h
```

> The default output `output/movement_table.h` is a symbolic link to this file. On Windows git usually
> checks it out as a plain text file, so always pass `--outPath` there.
