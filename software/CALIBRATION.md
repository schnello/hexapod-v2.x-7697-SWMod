# Servos: test, mount and calibrate

From 18 loose servos to a robot that stands straight. Read the [disclaimer](../DISCLAIMER.md) first.

The servo arms are mounted at 0° (1500 µs), the rest is corrected with an offset. Plug and unplug servos only with
the power off.

> Is your robot already built with the original firmware? It used another zero. Mount all servo arms again (step 2) and
> calibrate. The old calibration is deleted at the first start.

## 1. Test the loose servos

Not every servo reaches the angle that the thigh needs, so test all of them before you build them in.

1. Set `SERVO_TEST_ONLY` to `1` in `hexapod7697/src/hexapod/config.h` and [upload](README.md#build-and-upload).
2. Switch off, connect **one** servo without arm to `front right` / `thigh`, switch on.
3. Connect the [web remote](https://schnello.github.io/hexapod-v2.x-7697-SWMod/remote/) to `Hexapod (T)`.
4. Try `0°`, `+85°` and `-90°`. The servo must stop there and stay quiet. If it hums or turns back, press `0°` at once
   and do not use it.

## 2. Mount the servo arms

1. Set `SERVO_TEST_ONLY` back to `0` and upload.
2. Start the setting mode: switch on and press the USR button **after** the LED lights up, within 2 s.
   All servos move at once and then go slowly to 0°. Wait until they stand still (about 4 s).
3. Connect to `Hexapod (S)`. Put every arm on so that the leg is as close as possible to this position:

![Calibration position](files/calibration_position.png)

* `body`: middle legs straight to the side, corner legs at 45°
* `thigh`: level, measured from axis to axis
* `foot`: at a right angle to the thigh, tip exactly below the knee axis

The arm fits only every few degrees, because of the teeth. Choose the closest tooth.

Finish **one leg completely**, including step 3, before you go on with the other five.

## 3. Calibrate

<img src="files/setting_mode.png" width="360" alt="Setting mode">

1. Select leg and joint, press `0°`.
2. Change `Servo offset` until the joint is straight. One step is about 0.1°.
3. Press `-45°` and `+45°` and measure the angles. Change `Servo scale` only if the joint turns too far (`-`) or not far
   enough (`+`) to **both** sides. It can usually stay at 1.00.
4. Do this for all three joints, then press **Save**. Without it the values are lost at power off.
5. Take a screenshot of the offsets at the bottom as a backup. A `*` means that a scale of this leg is not 1.00: write
   that value down, too.

Offsets of up to about 80 steps are normal. Above that, moving the arm by one tooth may be better.

Good to know:

* `-5°` / `+5°` moves the joint in small steps. Go back with `0°` if the servo hums.
* `All legs: start pose / 0°` moves all 18 servos. Support the body before, at 0° the feet push down.
* `Reset all` (hold 2 s) deletes the calibration of all servos.
* Before you restart a finished robot into the setting mode, press `Lie down / Up` in normal mode and support the body.
* **After replacing or swapping a servo**, set its offset to 0 and its scale to 1.00, mount the arm at 0° and calibrate the joint again.

## 4. First start

1. Support the body so that all legs can move freely, also downward.
2. Switch on **without** the USR button. The legs stretch out (fast), move inward, push down and go to the standing
   position. This takes about 11 s.
3. Connect to `Hexapod` and press `Lie down / Up`. The legs go back to the stretched pose. After that they must be loose.
4. Only then put the robot on the floor.

Switch off immediately if a leg hits something or a servo hums.
