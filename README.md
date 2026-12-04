# Flappy Bird on ESP32 (OLED SH1106, 3 difficulty modes)

A mini Flappy Bird game running on an **ESP32** with a **128x64 I2C OLED** display, 3 push buttons and a buzzer.
Built as a beginner-friendly embedded systems / electronics project.

## Features

- 3 difficulty modes: **EASY**, **NORMAL**, **HARD**
- Bird controlled by two buttons (up / down) and a start button
- Buzzer sound effects (score, menu, game over)
- **High score saved per mode** in the ESP32 non-volatile memory (NVS / `Preferences`), it survives power-off and re-uploading the code

## Hardware

| Qty | Component |
|---|---|
| 1 | ESP32 DevKit |
| 1 | OLED 128x64 I2C (**SH1106**, 1.3" - see note below) |
| 3 | Push buttons (yellow = up, red = down, black = start) |
| 1 | Buzzer (passive recommended) |
| 1 | Breadboard + jumper wires |

## Wiring

| Component | Pin | ESP32 |
|---|---|---|
| OLED | VCC | 3V3 |
| OLED | GND | GND |
| OLED | SDA | GPIO 27 |
| OLED | SCL | GPIO 13 |
| Button yellow (up) | one leg / other leg | GPIO 32 / GND |
| Button red (down) | one leg / other leg | GPIO 33 / GND |
| Button black (start) | one leg / other leg | GPIO 25 / GND |
| Buzzer | + / - | GPIO 26 / GND |

Buttons use the internal pull-up (`INPUT_PULLUP`), so **no external resistor is needed**.
Tip: a 4-leg button has its two legs on the same side already connected, so wire one side to GND and the other side to the GPIO.

## Software setup

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Add the ESP32 board package (Boards Manager -> `esp32` by Espressif).
3. Install these libraries (Library Manager): **Adafruit SH110X**, **Adafruit GFX Library**, **Adafruit BusIO**.
4. Open `flappy_bird_esp32/flappy_bird_esp32.ino`.
5. Select board **ESP32 Dev Module** and the right port, then **Upload** (hold the **BOOT** button if it shows `Connecting....`).

## How to play

- **Menu**: yellow / red to choose the mode, black to start.
- **In game**: hold yellow to go up, hold red to go down. Pass between the pipes to score.
- **Game over**: black = retry the same mode, yellow or red = back to the menu.

## Difficulty modes

| Mode | Gap | Pipe speed | Bird speed | Pipe spacing |
|---|---|---|---|---|
| EASY | 32 | 1.5 | 2.5 | 76 |
| NORMAL | 26 | 1.9 | 2.7 | 66 |
| HARD | 20 | 2.6 | 3.0 | 58 |

You can tweak these values in the `MODES` table at the top of the sketch.

## Troubleshooting

- **Screen full of noise / stripes**: your OLED is probably an **SH1106**, not an SSD1306. This project uses the `Adafruit SH110X` library. If you have a real SSD1306, use `Adafruit_SSD1306` instead.
- **Blank screen**: run `tools/i2c_scanner` and open the Serial Monitor (115200). It should report the OLED at `0x3C` (or `0x3D`).
- **Quick display test**: `tools/oled_test_sh1106`.
- **Upload fails**: hold the BOOT button while it says `Connecting....` and use a USB **data** cable.

## Repository structure

```
flappy_bird_esp32/        main game sketch
tools/i2c_scanner/        I2C scanner (finds the OLED address / pins)
tools/oled_test_sh1106/   simple display test
```

## Credits

Idea inspired by a Flappy Bird ESP32 project shared on LinkedIn by Nikhil Manandhar.

## License

MIT, see `LICENSE`.
