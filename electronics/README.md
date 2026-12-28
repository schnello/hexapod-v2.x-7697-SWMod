# Electronics

> Build and use at your own risk. LiPo batteries and wrong voltages can cause fire: see the
> [disclaimer and safety notes](../DISCLAIMER.md).

## Connection Diagram

![connections](files/connections.jpg)

## Bill of Materials (BOM)

### PCB

Name | Thumbnail | Required | Note |
-------- | --------- | -------- | ---- | 
main | ![main](files/main_pcb_s.jpg) | 1 |
sub | ![sub](files/sub_pcb_s.jpg) | 2 | there is a difference (SJ1) between<br>the 2 PCB, refer to below

### Components

Name | Thumbnail | Required | Note |
-------- | --------- | -------- | ---- | 
LinkIt 7697 | | 1 | hard to find, get it first
[mini360 DC-DC](https://www.aliexpress.com/w/wholesale-mini360-dc-dc.html) Buck voltage regulator | ![](files/mini360.png) | 7 | adjust the voltage before connecting anything, see [Power](#power)
[PCA9685](https://cdn-shop.adafruit.com/datasheets/PCA9685.pdf) (TSSOP28)| ![](files/pca9865.png) | 2 | TSSOP28 |
Resistor: 220 ohm (0805) | | 18 | SMD |
Resistor: 10K ohm (0805) | | 12 | SMD |
Resistor: 470 ohm (0805) | | 1 | SMD |
LED: green or any color (0805) | | 1 | SMD |
Capacitor: 10 uF (0805) | | 2 | SMD |
14 pin 2.54mm female header | | 4 | |
4 pin 2.54mm female header | | 2 |
6 pin 2.54mm female header | | 2 |
4 pin 2.54mm 90 degrees male header | | 2 |
6 pin 2.54mm 90 degrees male header | | 2 |
4 pin 2.54mm male header | | 2 |
3 pin 2.54mm male header (black) | | 6 |
3 pin 2.54mm male header (yellow) | | 6 |
3 pin 2.54mm male header (red) | | 6 |
2 pin 2.54mm male header | | 1 |
Jumper 2.54mm | | 1 | JP9

## PCBs

Upload these files to any PCB service to order the boards. Both boards have 2 layers.

Board | Files for the PCB service | Size | Required
----- | ------------------------- | ---- | --------
main | [main_gerber.zip](files/main_gerber.zip) | 100 x 35.5 mm | 1
sub | [sub_gerber.zip](files/sub_gerber.zip) | 100 x 29 mm | 2

The ZIP files contain the Gerber files and the drill file (`.XLN`). Check the preview of the PCB service before you order.
You get the bare boards, the components are not included.

To change the boards, use the **Eagle 7.7** files `main.sch` / `main.brd` and `sub.sch` / `sub.brd`.

### Main

`main.brd`/`main.sch`

##### Schematic

![main_sch](files/main_sch.png)

    Note.
    `MP2307` refer to mini360 DC-DC converter

##### Layout

![main_brd](files/main_brd.png)

##### PCB

![main_pcb](files/main_pcb_l.jpg)


### Sub (x2)

`sub.brd`/`sub.sch`

> **The two boards differ in one solder jumper:** leave `SJ1` open on the right PCB and **close** it on the left PCB.
> It sets the I2C address of the PCA9685 (right 0x40, left 0x41).

##### Schematic

![sub_sch](files/sub_sch.png)

    Note.
    `MP2307` refer to mini360 DC-DC converter

##### Layout

![sub_brd](files/sub_brd.png)

##### PCB

![sub_pcb](files/sub_pcb_l.jpg)

## Power

Adjust all converters **before** you connect the LinkIt or a servo:

Converter | Voltage
--------- | -------
main PCB (LinkIt 7697 and logic) | **5.0 V**, check it at the jumper JP9. The LinkIt must not get more.
sub PCBs (6 x, one per leg) | **5.5 V** without load. The [MG92B](https://www.towerpro.com.tw/product/mg92b/) allows 5.0 to 6.6 V.

* The jumper **JP9** has to be closed for operation with the battery. **Remove it when the LinkIt is connected by USB**,
  otherwise the USB port and the converter are connected to each other.
* Plug and unplug servos only with the power off.

## Servo connection

Each leg has 3 servos (body, thigh, foot):

![leg](files/leg.png)

![servo_conn](files/servo_conn.jpg)

## Battery monitor (optional)

Shows the battery voltage in the remote. The hexapod lies down when the battery is empty. Only for a LiPo with **2 cells**.
Set it up in the [setting mode](../software/README.md#battery-monitor) afterwards, it is off by default.

> The warning and the lying down with an empty battery have not been tested on a real robot yet. Do not rely on them.

Name | Required | Note |
---- | -------- | ---- |
Resistor 33K ohm, 1/4 W | 1 | IN+ of the converter on the main PCB to A0 |
Resistor 10K ohm, 1/4 W | 1 | A0 to GND |
Capacitor 100 nF, ceramic | 1 | parallel to the 10K resistor |
5 pin 2.54mm male header | 1 | plug for JP11, only the pins 10 (A0) and 14 (GND) are used |
Wire, heat shrink tube | | |

![battery monitor](files/battery_monitor.png)

* Work only with the battery unplugged. Solder the 33K resistor directly to IN+, the wire comes after it. Insulate everything.
* **Before you plug in the LinkIt**: battery on, measure A0 against GND. Slightly below 2 V is right. Above 2.5 V do not
  plug it in.
* Three 10K resistors in series can replace the 33K resistor.

### Single cells by the balance plug

To watch both cells, take the voltages from the 3 pin balance plug instead of IN+:

Balance plug | Resistor at the plug | JP11 | Resistor to GND (pin 14)
------------ | -------------------- | ---- | ------------------------
plus | 33K (or 3 x 10K in series) | pin 10 (A0) | 10K, capacitor 100 nF parallel
middle | 10K | pin 11 (A1) | 10K, capacitor 100 nF parallel
minus | **do not connect** | |

* **Leave the minus pin of the balance plug open.** Otherwise the current of all servos can flow through the thin balance
  wire: fire hazard.
* Measure the plug first, do not trust the colors: plus to middle about 4 V, plus to minus about 8 V.
* The balance wires have no fuse. Put the resistors directly at the plug, before the wires, and insulate them.
* Plug in the main plug first, then the balance plug. Unplug the other way round.
* **Before you plug in the LinkIt**: measure A0 and A1 against GND. Both are about 2 V, never above 2.5 V.
