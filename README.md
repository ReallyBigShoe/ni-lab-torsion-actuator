# Ni Lab Torsion Actuator

This firmware drives sinusoidal servo motion, reads a potentiometer on the output shaft, and displays command amplitude, frequency, and measured angle. It covers the motion and angle functions of the Ni Lab torsion instrument, also called the shearing experiment. Force acquisition is not implemented.

## Instrument background

The instrument is designed for freezing experiments. In a mechanical revision, the fixed end of the load cell was moved from the surrounding bracket frame to a supported arm on a stationary carrier. The gear and shaft rotate inside this carrier. A short side extension hugs the instrument wall to keep the carrier from spinning, which gives the rotation sensor mounted within it a stationary reference. Observed readings then stayed stable as the adjustable head height changed. This was a bench observation, not a calibration or accuracy validation, and the revision is separate from this firmware.

## Hardware and dependencies

- ESP32-compatible board with the GPIOs below; the exact board model and library versions are not specified.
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
- Frequency command: 0.05–10 Hz. The configured maximum is not a demonstrated mechanical bandwidth; the current servo has a working limit of about 6 Hz.
- The servo is configured for 50 Hz pulses and 1000–2000 μs pulse widths. Serial baud rate: 115200.
- The angle sensor is zeroed after centering at startup. Conversion assumes 270° potentiometer travel and a 12-bit ADC; calibration remains hardware-specific.
- Angle measurement is readout only: the sketch does not close an external position loop around the output-shaft sensor.
- The sketch has no HX711/load-cell acquisition, although force measurement is part of the broader instrument.
- Check the GPIO mapping against the connected board, since the exact ESP32 variant is not specified.

## Open the sketch

Open `Ni_Lab_Torsion_Actuator.ino` in Arduino IDE. If prompted, allow the IDE to move it into a matching `Ni_Lab_Torsion_Actuator/` sketch folder. Select the actual connected board and port, install the listed libraries, and verify the GPIO map and attached electronics before uploading.

No compile or hardware test is recorded for this version of the sketch, and exact board and dependency versions are not pinned.

## Project resources

- [CAD in Onshape](https://cad.onshape.com/documents/6fcd6165add7c001b9fa00e3/w/791519c03369b1c9993b580f/e/6ddfc40f137af53b780ee239)
- [Engineering portfolio repository](https://github.com/ReallyBigShoe/engineering-portfolio)

## License

No license has been selected for this snapshot. Public visibility does not itself grant a reuse license.
