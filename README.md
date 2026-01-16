# IR remote for Fidek iDeco 100 BT speakers

A simple 3-button IR remote with power and volume controls.

Easily modifiable to support any other NEC-compatible IR receiver. The repository includes both the 3D-printable model files and the Arduino scetch with circuit drawing.

## Pictures

![Enclosure](images/enclosure.jpg)
![Wiring](images/wiring.jpg)
![Assembled (without cover)](images/assembled-without-cover.jpg)
![Assembled](images/assembled.jpg)

## Instructions

### Enclosure

- Ensure you get a battery case that fits into this model or be prepared to edit the model
- The OpenSCAD files aren't very parametrized, because I got lazy
- The enclosure is published as [Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International (CC BY-NC-SA 4.0)](https://creativecommons.org/licenses/by-nc-sa/4.0/)

### Wiring and components

![Circuit](images/circuit.png)

- Arduino Pro Mini 3.3V
- 3x 12mm x 12mm tactile buttons
- 1x 220 ohm resistor
- 1x 10 ohm resistor
- 1x NPN transistor (e.g. S8050)
- 1x IR LED
- 1x AAA battery case
- Wires

### Arduino

- I used an original Arduino Pro Mini 3.3V
- Solder off the red power led to improve battery life, other leds are disabled in software
- Burn MiniCore bootloader for ATmega328 using Arduino IDE with following options (for longer battery life). Do note that bootloader can not be burned using UART pins.
  - BOD: disabled
  - Clock: Internal 1MHz
- Flash the scetch using Arduino IDE
