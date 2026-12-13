# Software

Software contain 2 parts, one is software of running on Linkt 7697 (an arduino C++ program), another is path generation (a python program).

* hexapod7697: an arduino program running on Linkit 7697
* pathTool: a python program that generate 3D points header, included by `hexapod7697`

## hexapod7697

Files/Folder | Description |
------------ | ----------- |
src/normal_mode | joystick control (walking) and pose buttons |
src/setting_mode | provide calirbration functions, to make sure servo is correctly aligned. |
src/linkit_control/ | UI control helper |
src/hexapod | hexapod class |
src/hexapod/gait | real-time insect-like gait for joystick walking |
src/hexapod/movement | plays the predefined movements of `movement_table.h` (poses) |
src/hexapod/config.h | dimensions, timing and all gait limits |
src/hexapod/hal | Hardware Abatraction Layer to running on Linkit 7697 (incl. PCA9685 driver) |

> Note hexapod7697 use c++11 and STL, you may encounter problem if want to port it on pure Arduino platform.

### Build and upload

Requirements:

* Arduino IDE or `arduino-cli` with the board package **LinkIt 7697** (`LinkIt:linkit_rtos:linkit_7697`, tested with 0.10.21)
* No additional libraries. The PCA9685 servo driver is built in (`src/hexapod/hal/pwm.cpp`):
  current versions of the Adafruit PWM Servo Driver library depend on *Adafruit BusIO*,
  which does not compile for the LinkIt 7697.

Upload in the Arduino IDE as usual, or with `arduino-cli`:

```
arduino-cli compile --fqbn LinkIt:linkit_rtos:linkit_7697 software/hexapod7697
arduino-cli upload  --fqbn LinkIt:linkit_rtos:linkit_7697 -p COM3 software/hexapod7697
```

> If the build fails in the LinkIt core with errors like `macro "min" passed 3 arguments`, the
> wrong ARM compiler was picked (e.g. a newer `arm-none-eabi-gcc` of another board package).
> The LinkIt core needs `arduino:arm-none-eabi-gcc 4.8.3-2014q1`; pass its path explicitly:
> `--build-property "runtime.tools.arm-none-eabi-gcc.path=<Arduino15>/packages/arduino/tools/arm-none-eabi-gcc/4.8.3-2014q1"`

### Start up

1. After power on the LED lights for 2 s. Press the USR button now to enter the setting mode (see below).
2. Normal mode: the legs move to a low sitting pose, then the body rises slowly and smoothly to
   standby height (about 2.5 s, see `kStandUp...` in `config.h`).
3. Bluetooth is ready, connect with the remote (device name `Hexapod`).

### Remote control

The LRemote app is no longer available for current phones. Use the browser based replacement in
[`docs/remote`](../docs/remote/) (Web Bluetooth, speaks the LRemote protocol, loads the layout from the robot).

#### Normal Mode UI

```
 RotateX   RotateY    RotateZ
 Twist     Seitwärts
+------------------------------+
|           Joystick           |
+------------------------------+
```

<img src="files/remote_ui.png" width="260" alt="Web remote in normal mode (demo view)">

* **up / down**: walk forward / backward, more stick = faster
  (first longer steps, then faster steps, then the next faster gait)
* **left / right**: steer like a car – combined with up/down the hexapod walks curves,
  without up/down it turns on the spot. Walking backward, steering is mirrored like a car in reverse.
* **Seitwärts** switch on: left / right walks sideways instead of steering.
* **Releasing the stick**: the hexapod slows down and puts all feet back to the standby position.
* **RotateX/Y/Z, Twist**: play the predefined movements while held. If the hexapod is walking,
  it first puts its feet down.
* **Connection lost**: the hexapod stops and returns to the standby position.
  Buttons and stick are reset, so it does not walk on after reconnecting.

#### Gait

The gait is computed in real time (`src/hexapod/gait.cpp`) and changes with the speed like in insects:

| Speed | Gait | Legs on the ground |
|---|---|---|
| slow | wave gait – one leg after the other, on each side from rear to front | 5 |
| medium | tetrapod gait – two legs at a time (diagonal pairs) | 4 |
| fast (off by default) | tripod gait – front and rear leg of one side with the middle leg of the other side | 3 |

* The tripod gait is switched off (`kGaitTripod`) to protect the servos: with 3 legs on the ground the
  middle leg carries about 59 % of the weight. At least 4 legs stand on the ground, top speed is 200 mm/s.
* The slower the gait, the longer each leg stands, so the load is spread over more legs.
* A leg only lifts when its neighbors (same side and opposite leg) stand on the ground.
* When the gait changes, the new gait continues from where the legs are.
* Stance feet follow the exact rotation around the turning center: curves without slipping feet.
* The body never moves faster than the legs can step (also while speeding up), so the feet do not slip.
* Step length and lift height are limited so every joint stays within its range
  (computed with the leg kinematics and joint limits of `pathTool`).
* Speed changes are ramped, swings start and end without horizontal speed and set the foot down vertically.

Main settings in `src/hexapod/config.h`:

Setting | Default | Meaning
------- | ------- | -------
kGaitTripod | false | allow the fast tripod gait (then use kGaitMaxSpeed 350, kGaitMaxTurn 1.6)
kGaitMaxSpeed | 200 mm/s | speed at full stick
kGaitMaxTurn | 1.2 rad/s | turn rate at full stick (~70 °/s)
kGaitHalfStrideMax | 40 mm | longest step: foot offset from its standby position
kGaitLift | 25 mm | foot lift (lower when the foot is close to the body)
kGaitSwingTimeMin | 0.2 s | fastest swing of a leg (servo speed)
kGaitAccel / kGaitTurnAccel | 800 mm/s² / 5 rad/s² | speed ramps
kStandUpLower / kStandUpDuration | 28 mm / 2000 ms | stand up after power on

The old button layout (Forward/Backward/Turn/Shift with speed slider) looked like this:

![normal](files/normal_mode.jpg)

#### Setting (Calibration) Mode UI

![setting](files/setting_mode.png)

During Linkit 7697 boot up, quick press the user button. The remote shows the device `Hexapod (S)` with above UI.

It is used to adjust the settings of each servo, make sure they align to center:

1. Select leg and joint (`body`, `thigh`, `foot`).
2. Press `0°` and adjust `Servo offset` until the joint is straight. Check `-45°` / `+45°` and adjust
   `Servo scale` if the joint does not turn equally far to both sides.
3. Press `Save` to store all values in the flash.

After replacing a servo, reset its offset and scale to 0 first: the stored values belong to the old servo.

* **Reset all (hold 2s)**: sets offset and scale of all 18 servos to 0 and writes this to the flash.
  The old values are printed on the serial port (115200 baud) before.
* **Stretch +5°** (joint `foot` only): moves the foot joint beyond the normal range, first to 60°, then in
  steps of 5° up to 90° (leg straight, 2300 us). The label above shows angle and pulse width.
  Stop and go back with `0°` as soon as the servo hums: it has reached its end stop.
  Walking and poses keep the normal limit of 60°.

> Note. Dont press user button when power on, but just after power on.

### Changes in this fork

* Joystick control with real-time insect-like gait (wave / tetrapod, optional tripod), curves, sideways walking
* Slow stand up after power on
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

The generated `movement_table.h` is still used for the pose buttons (RotateX/Y/Z, Twist).
Walking with the joystick does not use the tables (see `gait.cpp`), so `forward.py` (ripple gait) and
`forwardslow.py` (wave gait) have no effect on it.

Run it in `software/pathTool/src` and write directly into the firmware folder:

```
python3 main.py --outPath ../../hexapod7697/src/hexapod/movement_table.h
```

> The default output `output/movement_table.h` is a symbolic link to this file. On Windows git usually
> checks it out as a plain text file, so always pass `--outPath` there.
