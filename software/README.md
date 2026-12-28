# Software

[Build and upload](#build-and-upload) · [Start up](#start-up) · [Controls](#controls) ·
[Battery monitor](#battery-monitor) · [Update over Wi-Fi](#update-over-wi-fi) · [Servo guide](CALIBRATION.md)

> Use at your own risk, without warranty: see the [disclaimer and safety notes](../DISCLAIMER.md).

The firmware is in [`hexapod7697`](hexapod7697/). Dimensions, speeds and limits are set in
[`config.h`](hexapod7697/src/hexapod/config.h).

## Build and upload

You need the Arduino IDE or `arduino-cli` and the board package **LinkIt 7697** 0.10.21. No libraries are required.

**Remove the jumper JP9 before you connect USB**, see [Power](../electronics/README.md#power).

### Arduino IDE

1. *File > Preferences > Additional boards manager URLs*, add:
   `https://raw.githubusercontent.com/schnello/hexapod-v2.x-7697-SWMod/master/software/package_mtk_linkit_7697_index.json`
   (MediaTek's own address is offline)
2. Install **LinkIt 7697** in the boards manager and select the board.
3. Open `hexapod7697/hexapod7697.ino`, select the port and upload.

### arduino-cli

```
arduino-cli core update-index --additional-urls https://raw.githubusercontent.com/schnello/hexapod-v2.x-7697-SWMod/master/software/package_mtk_linkit_7697_index.json
arduino-cli core install LinkIt:linkit_rtos@0.10.21 --additional-urls https://raw.githubusercontent.com/schnello/hexapod-v2.x-7697-SWMod/master/software/package_mtk_linkit_7697_index.json
arduino-cli compile --fqbn LinkIt:linkit_rtos:linkit_7697 software/hexapod7697
arduino-cli upload  --fqbn LinkIt:linkit_rtos:linkit_7697 -p COM3 software/hexapod7697
```

> Error `macro "min" passed 3 arguments`: the wrong compiler was picked. Add this to `compile`:
> `--build-property "runtime.tools.arm-none-eabi-gcc.path=<Arduino15>/packages/arduino/tools/arm-none-eabi-gcc/4.8.3-2014q1"`

New robot? Continue with the [servo guide](CALIBRATION.md) before you switch it on with all servos.

## Start up

1. Put the hexapod flat on the floor and keep about 25 cm around it free.
2. Switch on. The LED lights for 2 s, then the legs stretch out. **This first move is fast.** Then the hexapod stands up
   (about 11 s).
3. Connect the [web remote](https://schnello.github.io/hexapod-v2.x-7697-SWMod/remote/) to `Hexapod`.

![Lying pose](files/start_pose.png)

Before switching off press **Lie down / Up**. The hexapod lies down and switches the servos off. Then **unplug the battery**.

To start the [setting mode](CALIBRATION.md#3-calibrate), press the USR button within 2 s after the LED lights up. Do not hold
it while switching on. The device is then called `Hexapod (S)`.

## Controls

<img src="files/remote_ui.png" width="260" alt="Web remote in normal mode (demo view)">

* **Joystick**: up / down walks forward / backward, left / right turns. Further out is faster. Release it to stop.
* **Sideways**: walk sideways, can be combined with the joystick. Release it to stop.
* **Pitch, Roll, Circle, Twist**: poses, played while held.
* **Lie down / Up**: lie down and switch the servos off, press again to stand up. While the hexapod does not stand, the
  other movements are greyed out.
* **Higher / Lower**: body height, moves while held, also while walking.
* **Look**: switches on and off. While it is on, joystick and slider tilt and turn the body instead of walking. Release both
  once before walking again.
* **Attack**: both front legs strike forward twice (6.4 s). Keep about 25 cm in front free, it cannot be stopped.
* **Wi-Fi update**: hold for 2 s, see [below](#update-over-wi-fi).

If the connection is lost, the hexapod stops.

## Battery monitor

Only with the [additional parts](../electronics/README.md#battery-monitor-optional). Without them leave it off, otherwise it
shows random values and the hexapod may lie down.

Set it up in the [setting mode](#start-up):

1. **Battery mode**: off, total voltage (`7.84 V`) or cells (`Total 7.84 V`).
2. Adjust the voltage with **-** / **+** until it matches a multimeter at the battery.
3. Only with cells: press **Total / cells** and adjust cell 1 (minus to the middle of the balance plug), too.
4. Press **Save**.

Total voltage | Weaker cell | Remote | Hexapod
------------- | ----------- | ------ | -------
below 7.0 V | below 3.5 V | `LOW` (red) | normal
below 6.6 V for 10 s | below 3.3 V for 10 s | `EMPTY` (red) | lies down, servos off

`Battery ?` or `Cells ?`: the measured voltage is not possible. Check the wiring and the adjustment.

**Always unplug the battery after use**, the electronics still need power when the servos are off.

## Update over Wi-Fi

Optional, the first upload has to be by USB. Use it only in your own network, the download is not encrypted.

1. Once, by USB: start the setting mode, open the serial monitor (115200 baud, line ending "Newline") and enter
   `ssid <name>`, `pass <password>` and `url http://<ip of your PC>:8080/hexapod-ota.bin`. `show` prints the settings.
2. Compile, then pack the firmware: `python3 software/tools/make_ota.py <firmware>.bin hexapod-ota.bin`
3. In the folder of `hexapod-ota.bin` run `python3 -m http.server 8080`.
4. Hold **Wi-Fi update** for 2 s. The hexapod lies down, restarts, loads the new firmware and restarts again. Keep the power
   on.

If the LED blinks fast for 3 s, the download failed and the old firmware starts again.
