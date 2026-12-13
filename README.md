# Hexapod 7697 – SWMod

A six-legged walking robot with 18 servos, controlled from the phone's browser. It runs on a
LinkIt 7697 with a firmware that computes an insect-like gait in real time, and has a reinforced,
3D-printed frame.

Based on [hexapod-v2-7697 by SmallpTsai](https://github.com/SmallpTsai/hexapod-v2-7697).

> [!WARNING]
> **Work in progress.** The robot is being rebuilt with the new frame parts and new servos.
> The latest firmware changes compile but have not been tested on the robot yet.

## Frame v2

Two printed parts have been redesigned. They replace the old versions; all other parts stay the same.

| | Part | Print | Replaces | Changes |
|---|---|---|---|---|
| <img src="mechanism/files/body_bottom_v2.png" width="300" alt="Body bottom v2"> | [`body_bottom_v2.stl`](mechanism/body_bottom_v2.stl) | 1x | `body_bottom.stl` | Sloped ribs support the posts of all six leg mounts, the four corners are filled in, every leg mount has a through-hole, and one end has two loops instead of one |
| <img src="mechanism/files/thigh_bottom_v2.png" width="220" alt="Thigh bottom v2"> | [`thight_bottom_v2.stl`](mechanism/thight_bottom_v2.stl) | 6x | `thigh_bottom.stl` | Full-height end block instead of a wedge, with a vertical through-hole |

The outer dimensions are unchanged: 75.7 x 127.0 x 9.0 mm (body) and 33.8 x 20.0 x 16.0 mm (thigh).

The [parts list](mechanism/BOM.md) and the [leg assembly guide](mechanism/LEG.md) still show the old
versions of these two parts.

## Firmware

* **Joystick control**: forward and backward, curves like a car, turning on the spot, walking sideways.
  More stick means faster.
* **Real-time gait**: wave gait when slow (5 legs on the ground), tetrapod gait when faster (4 legs).
  A tripod gait (3 legs) is available but switched off to protect the servos.
* **Slow stand-up** after power on.
* **Stops on connection loss** and does not walk on after reconnecting.
* **Calibration mode** for offset and scale of each servo.
* **No external libraries**: the PCA9685 servo driver is built in.

<img src="software/files/remote_ui.png" width="260" alt="Web remote with pose buttons, sideways switch and joystick">

The web remote (demo view).

Dimensions, speeds and gait limits are set in
[`config.h`](software/hexapod7697/src/hexapod/config.h).

## Hardware

| Part | Quantity | Purpose |
|---|---|---|
| LinkIt 7697 | 1 | Controller with Bluetooth LE |
| PCA9685 | 2 | PWM for the servos |
| Servo, MG92B size | 18 | 3 per leg: body, thigh, foot |
| mini360 DC-DC converter | 7 | 1 for the controller, 1 per leg |
| 2S LiPo battery (7.4 V) | 1 | Power supply |

## Getting started

1. **Print** the parts from [`mechanism/`](mechanism/), using the two v2 files above.
2. **Build the electronics** as described in [`electronics/`](electronics/).
3. **Flash the firmware**: see [Build and upload](software/README.md#build-and-upload).
4. **Calibrate the servos**: press the USR button while the LED is lit after power on (2 s), not
   before. See [Calibration](software/README.md#setting-calibration-mode-ui).
5. **Connect**: open the [web remote](https://schnello.github.io/hexapod-v2.x-7697-SWMod/remote/), tap
   "Verbinden" and select "Hexapod". Use Chrome or Edge, or the Bluefy app on iPhone and iPad.

After replacing a servo, reset its calibration first: the stored values belong to the old servo.

## Documentation

* [Mechanism](mechanism/): printed parts, screws, assembly
* [Electronics](electronics/): schematics, boards, servo connections
* [Software](software/): firmware, controls, gait, calibration, path tool
* [Web remote](docs/remote/): supported browsers, safety functions

## License

[GPL v3](LICENSE)
