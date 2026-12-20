# Tilt Dino Controller

Play the Chrome dino game by flicking your wrist. An ESP32 reads a motion sensor (MPU6050) and pretends to be a Bluetooth keyboard, so Chrome thinks you're pressing space.

- **Flick up** → jump (space)
- **Flick down** → duck (down arrow)
- **Press BOOT** on the ESP32 → switch to steering mode (tilt left/right holds the arrow keys), for other games

<p align="center">
  <img src="demo.gif" width="320" alt="Flicking the controller makes the dino jump">
  <br>
  🎥 <b>Full video:</b> <a href="https://www.tiktok.com/@inkedbhav/video/7713439562588097823">watch it on TikTok</a>
</p>

## Parts

| Part | Notes |
|---|---|
| ESP32 dev board (ESP32-WROOM-32) | I used the one from the LAFVIN ESP32 starter kit |
| MPU6050 module (GY-521) | accelerometer + gyroscope |
| Breadboard + 4 jumper wires | |
| USB cable | for power and uploading |
| Soldering iron + solder | **the MPU6050 header pins have to be soldered**, see Troubleshooting |

## Wiring

| MPU6050 | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCL | GPIO 22 |
| SDA | GPIO 21 |

## Setup

1. Install the [Arduino IDE](https://www.arduino.cc/en/software) and add the ESP32 board package (Boards Manager → "esp32" by Espressif).
2. Install the [ESP32-BLE-Keyboard](https://github.com/T-vK/ESP32-BLE-Keyboard) library: download the latest release `.zip`, then Sketch → Include Library → Add .ZIP Library.
3. Open `tilt_controller/tilt_controller.ino`, pick your board (e.g. "ESP32 Dev Module") and port, and upload.
4. **Keep the sensor still for about 1 second after it powers on.** It calibrates the gyro on boot.
5. Pair "Tilt Controller" in your computer's Bluetooth settings.
6. Open `chrome://dino`, click the page once so Chrome has focus, and flick.

## How it works

The MPU6050's gyroscope measures how fast it's rotating, in degrees per second. Holding still reads about 0; a wrist flick spikes to several hundred.

- If the rotation speed crosses **+250°/s**, the ESP32 sends a space bar press. If it crosses **−250°/s**, it holds the down arrow for 400 ms.
- **Calibration:** a gyro never reads exactly zero when it's still. On boot the code averages ~200 readings and subtracts that offset.
- **Cooldown:** one flick wobbles back and forth and can cross the threshold twice, so after each jump the code ignores input for 220 ms.
- **Bluetooth:** the ESP32-BLE-Keyboard library makes the ESP32 show up as a normal Bluetooth keyboard, so it works with any game or app without extra software.

The sensor is read directly over I2C (no MPU6050 library needed): gyro set to ±1000°/s, accel to ±2 g.

## Tuning

Open the Serial Plotter (115200 baud) and flick. Then adjust the values at the top of the sketch:

| Setting | What to change |
|---|---|
| `FLICK_AXIS` | `0`, `1` or `2`: whichever of gx/gy/gz spikes when you flick (depends on how your board is mounted) |
| `FLICK_SIGN` | set to `-1.0` if up and down are swapped |
| `FLICK_THRESH` | lower it (e.g. `150`) if flicks don't register, raise it if it jumps by accident |
| `COOLDOWN_MS` | raise it if one flick causes two jumps |
| `TILT_AXIS`, `TILT_THRESH` | for steering mode |

## Troubleshooting

- **All readings are 0 / sensor not found.** Run an I2C scanner sketch. If it finds nothing at `0x68`, check wiring, and make sure the MPU6050's header pins are actually **soldered**. Just pushing them through the holes doesn't make contact.
- **`BleKeyboard.h` errors when compiling.** Newer versions of the ESP32 board package (3.x) changed some string types, and older releases of the library don't compile. Use the latest library release; if it still fails, check the library's GitHub issues for the 3.x fix, or install an older ESP32 board package (2.0.x).
- **Pairs but nothing happens in the game.** Click inside the Chrome tab first. Keyboard input only goes to the focused window. Test in a text box: a flick should type a space.
- **Shows up in Bluetooth but won't connect.** Remove the device, press the ESP32's EN/RST button, and pair again.

## License

MIT, see [LICENSE](LICENSE).
