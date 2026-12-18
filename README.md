# SAURS: Servo-Actuated Ultrasonic Radar System

A desk-sized radar built on an Arduino Uno. A servo sweeps an ultrasonic sensor across 180°, and every 2° the Arduino measures the distance to the nearest object. A color TFT screen draws the result as a classic radar display, and a 16×2 LCD shows the exact angle and distance.

Final project for **ECE 203** at Princeton University, Spring 2026, by **Olatunbosun Lapite** and **Ehsan Ibrahim**.

▶️ **[Watch the demo](https://youtube.com/shorts/aYHwLAtW1BY)** · 🌐 **[Project write-up on my portfolio](https://bosunl.github.io/projects/saurs)**

<p align="center">
  <img src="images/tft-radar-display.jpg" alt="The TFT screen showing range rings at 25, 50, 75 and 100 cm, a green sweep line, and red dots outlining nearby objects" width="560">
</p>

---

## What it does

| Output | What you see |
|---|---|
| **TFT radar screen** (1.8", SPI) | Range rings at 25, 50, 75 and 100 cm, a fading green sweep line, and a dot for every reading: **red** for an object within 100 cm, **yellow** at the edge when nothing is in range. The screen clears after each full sweep. |
| **LCD readout** (16×2, I2C) | The live angle and distance, for example `Angle: 61 deg` / `Dist: 36 cm`. |

<p align="center">
  <img src="images/lcd-readout.jpg" alt="Blue 16x2 LCD reading Angle: 61 deg, Dist: 36 cm" width="420">
</p>

## How it works

<p align="center">
  <img src="images/block-diagram.jpg" alt="Block diagram: Arduino Uno to V5 expansion board, which drives the servo, ultrasonic module, LCD and TFT module" width="560">
</p>

- **Sensing (HC-SR04):** the Arduino sends a 10 µs pulse to the sensor's Trig pin, and the sensor sends out an ultrasonic burst. The Echo pin stays high until the sound bounces back, and `pulseIn()` measures how long that took. Sound goes out and back, so the distance is half the round trip:

  `distance (cm) = duration (µs) × 0.034 cm/µs ÷ 2`

- **Moving (servo):** a PWM signal on pin 3 sets the servo angle. The sketch sweeps right to left (180° → 4°) and then back (1° → 176°) in 2° steps, taking one reading per step.
- **Drawing (TFT over SPI):** each reading becomes a polar point, scaled at 1.15 px per cm from the base of the arc:
  `x = 80 + 1.15·d·cos θ`, `y = 118 − 1.15·d·sin θ`.
  The sweep line is drawn three times per step (bright green, dim green, then black two steps back), which gives the fading-needle effect without redrawing the whole screen.
- **Reading out (LCD over I2C):** the angle and distance are rewritten every step. Trailing spaces overwrite leftover digits, so `100` → `99` doesn't show as `990`.

## Hardware

| Part | Notes |
|---|---|
| Arduino Uno + V5 sensor shield | The shield breaks out power and ground for every module |
| HC-SR04 ultrasonic sensor | Trig → D6, Echo → D5 |
| Servo | Signal → D3 (PWM) |
| ST7735 1.8" 128×160 TFT | Hardware SPI (SCK → D13, SDA/MOSI → D11), CS → D10, A0/DC → D9, RESET → D8 |
| 16×2 LCD with I2C backpack | Address `0x27`, SDA → A4, SCL → A5 |

## Run it

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. From **Library Manager**, install **Ucglib** (by olikraus) and **LiquidCrystal I2C** (by Frank de Brabander). `Servo`, `SPI` and `Wire` come with the IDE.
3. Open [`SAURS/SAURS.ino`](SAURS/SAURS.ino), select **Arduino Uno**, and upload.
4. On power-up the TFT shows "Mini Radar" while the servo does a slow calibration sweep, then the radar starts.

If the LCD lights up but shows nothing, turn the contrast screw on its I2C backpack (see below).

## Testing it

We spread objects at different distances around the radar and watched the readings rise and fall as the sweep passed each one.

<p align="center">
  <img src="images/test-setup.jpg" alt="The radar on a lab bench with objects at different distances around it" width="560">
</p>

## Challenges

- **20+ wires in a few inches.** Every module connects within a small frame. Zip ties and routing the wires under the display frame kept them from pulling loose.
- **No room for the LCD.** We added the second display late, and the frame had no spot for it. A cardboard mount, cut to shape and hot-glued to the frame, put it at a readable height and left room for wires to reach the Arduino.
- **A garbled radar screen.** For a while the display drew labels and lines in the wrong places. The dots still landed where they should, which told us the sensor readings were right and the bug was in the drawing code. Lots of trial and error got the display looking right.
- **A blank LCD.** The LCD lit up but showed no text, even though the serial monitor printed the right values. The I2C backpack's contrast potentiometer was set to minimum from the factory. Turning it up fixed the problem.

## What we'd improve

The small, low-resolution TFT makes dots crowd together at close range, and the LCD is hard to read at an angle. A larger, higher-resolution screen would fix both.

## Credits

Olatunbosun Lapite and Ehsan Ibrahim, ECE 203, Princeton University. The sketch is built on a mini radar kit's example code; we added the I2C LCD readout.
