# Servos: test, mount and calibrate

How to get from 18 loose servos to a robot that stands straight. Read the [disclaimer](../DISCLAIMER.md) first.

All servos use the same zero: **0° = 1500 µs**. The servo arms are mounted at 0°, the rest is corrected with an offset.

> [!IMPORTANT]
> Up to the end of 2026 the zero was 1550 µs for the thigh and 1400 µs for body and foot. If your robot was assembled
> with an older version, the servo arms sit at the wrong angle for the current firmware: mount them again and
> recalibrate. The old calibration is deleted once at the first start.

## 1. Test the loose servos

The thigh needs a pulse of 650 to 750 µs, which not every servo reaches. Test before you build them in.

1. Build and upload the [servo test firmware](README.md#servo-test-firmware).
2. Switch off, connect **one** servo without arm to `front right` / `thigh`, switch on.
3. Connect the [web remote](../docs/remote/) to `Hexapod (T)`.
4. Try `0°`, `+85°` (650 µs) and `-90°` (2400 µs). The servo must stop there and stay quiet.
   If it hums or turns back, press `0°` at once and sort it out.

Measured with the MG92B of this robot: quiet at 650 µs and 2400 µs. At 520 µs a servo jumps the long way round, at
2500 µs it still holds. They have no mechanical end stop. A worn servo from the old build only reached 750 µs.

There is also a continuous rotation (360°) version of the MG92B. It cannot be used here.

## 2. Mount the servo arms

1. Upload the normal firmware (`SERVO_TEST_ONLY 0`).
2. Enter the setting mode: switch on and press the USR button **after** the LED lights up, within 2 s.
   All connected servos go to the start pose at once and then slowly to 0°. Wait until they stand still (about 4 s).
3. Connect to `Hexapod (S)`. Put every arm on so that the leg is as close as possible to this position:

![Calibration position](files/calibration_position.png)

* `body`: middle legs straight to the side, corner legs at 45°
* `thigh`: level, measured from axis to axis
* `foot`: at a right angle to the thigh, tip exactly below the knee axis

The arm fits only every few degrees, because of the teeth. Choose the tooth that is closest.

Build **one leg completely** first and check it before you go on with the other five.

## 3. Set the offset

![Setting mode](files/setting_mode.png)

1. Select leg and joint, press `0°`.
2. Correct the rest with `Servo offset`. One step is 1 µs, about 0.1°.
3. Press `-45°` and `+45°` and measure the angles, see [Offset or scale?](#offset-or-scale) below.
4. Do this for all three joints, then press **Save**. Without it the values are lost at power off.
5. Switch off and on again (USR button) and check that the values are still there.
6. Take a screenshot of the overview at the bottom (offsets of all 18 servos, body / thigh / foot of each leg).
   You need the values again after `Reset all`. The overview also shows values that are not saved yet, so take it
   after the restart. A `*` means that a scale of this leg is not 1.00: write that value down, too.

An offset of some tens of steps is to be expected. Above about 80 steps moving the arm by one tooth may be better.
As an example, the offsets of this robot (scale 1.00 everywhere):

| Leg | body | thigh | foot |
|---|---|---|---|
| front right | 0 | -72 | -42 |
| right | 0 | 54 | -19 |
| rear right | 0 | 79 | -90 |
| rear left | 0 | 6 | 19 |
| left | -58 | -27 | -67 |
| front left | -40 | 41 | 48 |

While walking, the pulses are limited (body 900 to 2100 µs, thigh 650 to 2100 µs, foot 800 to 2200 µs). The full
range of the joint stays available with offsets of ±150 (body), -100 to +150 (thigh) and ±100 (foot).

The values belong to the joint **and** its servo: after swapping or replacing a servo, set the offset again.

### Offset or scale?

* **Servo offset** shifts the zero: the joint is not straight at `0°`, or it turns too far to one side and not far
  enough to the other.
* **Servo scale** changes the size of the movement: `0°` is right, but the joint turns too far (press `-`) or not far
  enough (press `+`) to **both** sides. One step is 1 %, at 45° about half a degree.

Set the offset first. The scale can usually stay at 1.00, a difference of 1 to 2° hardly matters for walking.

### A joint swings back and forth

One body joint of this robot (front left) kept swinging while the leg was in the air and was quiet with the foot on
the ground. A first replacement servo did not help, swapping the body servo with the foot servo of the same leg did.
The cause was not found. Set the offsets of both joints again after such a swap.

## 4. First start

1. Support the body so that all legs can move freely, also downward.
2. Switch on **without** the USR button. The legs stretch out (fast), move inward, push down and go to the standing
   position. This takes about 11 s, see [Start up](README.md#start-up).
3. Press `Lie down / Up`. The legs go back to the stretched pose. After that they must be loose.
4. Only then put the robot on the floor.

Switch off immediately if a leg hits something or a servo hums.
