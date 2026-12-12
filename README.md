# BLE based LED controller

Code for a simple LED controller using an Arduino UNO r4.

## Features

The controller connects to the WiFi provided in `arduino_secrets.h` (not committed) to retrieve time information which is displayed on the LED matrix.

It then makes the plugged LED bands cycle through R,G,B depending on the minute and second, essentially:
* minute 0->20: R -> G
* minute 20 -> 40: G -> B
* minute 40 -> 0: B -> R


## Wiring

![Schematics](./led_controller.svg)

