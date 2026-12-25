# Ni Lab Torsion Actuator

This snapshot drives sinusoidal servo motion, reads a potentiometer on the output shaft, and displays command amplitude, frequency, and measured angle. It is the motion/angle portion of the Ni Lab torsion instrument, also called the shearing experiment.

## Hardware and dependencies

- ESP32-compatible board with the GPIOs below; exact board model and tested library versions remain to be confirmed.
- ESP32Servo and LiquidCrystal libraries.
- Servo, output-angle potentiometer, two control potentiometers, parallel 16×2 LCD, and a 4:1 gear reduction.

| Connection | GPIO |
| --- | --- |
| Servo signal | 25 |
| Angle sensor | 26 |
| Amplitude / frequency potentiometers | 35 / 34 |
| LCD RS / E / D4 / D5 / D6 / D7 | 15 / 13 / 23 / 16 / 17 / 4 |

## Behavior and limits

- Servo command: 65° center with up to ±60° amplitude; 4:1 reduction gives a theoretical sample-side amplitude up to ±15°.
- Frequency command: 0.05–10 Hz. The configured maximum is not a demonstrated mechanical bandwidth; the portfolio reports about 6 Hz as the current servo working limit.
- The servo is configured for 50 Hz pulses and 1000–2000 μs pulse widths. Serial baud rate: 115200.
- The angle sensor is zeroed after centering at startup. Conversion assumes 270° potentiometer travel and a 12-bit ADC; calibration remains hardware-specific.
- Angle measurement is readout only: the sketch does not close an external position loop around the output-shaft sensor.
- HX711/load-cell force acquisition is not present in this code snapshot, even though force measurement is part of the broader instrument project.
- The supplied GPIO mapping should be checked against the actual board; the exact ESP32 variant has not been established from this file.

## Open the sketch

Open `Ni_Lab_Torsion_Actuator.ino` in Arduino IDE. If prompted, allow the IDE to move it into a matching `Ni_Lab_Torsion_Actuator/` sketch folder. Select the actual connected board and port, install the listed libraries, and verify the GPIO map and attached electronics before uploading.

The `.ino` file is preserved byte-for-byte from David John's supplied sketch. It has been read and statically reviewed for this repository, but this snapshot has not been compiled or hardware-tested during repository preparation. Exact board and dependency versions are not pinned because they were not supplied.

## Project resources

- [CAD in Onshape](https://cad.onshape.com/documents/6fcd6165add7c001b9fa00e3/w/791519c03369b1c9993b580f/e/6ddfc40f137af53b780ee239)
- [Engineering portfolio repository](https://github.com/ReallyBigShoe/engineering-portfolio)

## License

No license has been selected for this snapshot. Public visibility does not itself grant a reuse license.
