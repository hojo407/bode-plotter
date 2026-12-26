# Bode plotter on an Arduino UNO R4 WiFi

Measures the gain and phase of an analog circuit from 10 Hz to 2 kHz and compares them with theory.

!\[Bode plot](images/bode.png)
!\[Breadboard](images/breadboard.jpg)

## How it works

A hardware timer drives the R4's DAC at 20 kHz to make a sine wave. An LM358 buffers it into the circuit under test.
The R4 samples the input (A1) and output (A2), fits a sine to each by least squares, and sends the ratio to Python.

## Parts

UNO R4 WiFi, LM358, 4.7 kΩ and 10 kΩ resistors, two 100 nF capacitors, breadboard, jumpers.

## Wiring

|From|To|
|-|-|
|A0|LM358 pin 3|
|LM358 pin 1|pin 2, A1, 4.7 kΩ to GND, 10 kΩ to OUT|
|OUT|A2, 100 nF to GND|
|LM358 pin 8 / pin 4|5V / GND, 100 nF between 5V and GND|
|LM358 pin 5 / pin 6|GND / pin 7|

## Run it

1. Upload `bode-plotter.ino` with the Arduino IDE.
2. `pip install pyserial numpy matplotlib`
3. `python lab.py COM8 bode` (use your own port)

## Results

The response has the shape of a first-order low-pass filter. The nominal cutoff is 159 Hz, but the measured cutoff was about 330 Hz.
The cause of this difference is still under investigation.

## Problems solved

- **Serial stalls:** sending 1000 raw samples per frequency stopped partway, so the sine fit moved onto the board.
- **Impossible phase:** phase went past -90° and gain rose at high frequency. Updating the DAC between slow measurements caused it; a hardware timer fixed it.

## Next steps

Diode and transistor curve tracing, and second-order active filters.

<<<<<<< HEAD
*AI used for assistance in calculations*

>>>>>>> 026de7c (Rename project)
