# Firmware for the physical board

Code for the LED version of the board, built on an [Adafruit Matrix Portal S3](https://www.adafruit.com/product/5778) (ESP32-S3 with Wi-Fi). It's being built up in steps; each folder is one Arduino sketch.

| Sketch | What it does | Needs |
| --- | --- | --- |
| [`hello_board`](hello_board/) | Checks that the board, cable and setup work: the little RGB LED cycles 1 Line green, 2 Line blue and amber, and the UP/DOWN buttons print to the Serial Monitor | Just the board |
| [`next_trains`](next_trains/) | Joins Wi-Fi, gets the next trains at one station from OneBusAway every 30 seconds, and prints them like the web board (`2 Line to Downtown Redmond: 4, 17 min (live)`). The LED shows the next train's line color and blinks amber when it's 2 min out. UP refreshes right away | The board, your Wi-Fi, a OneBusAway API key |

Coming next: drawing the departures on the four 64x64 LED panels, the LED strip map, a settings page at `linkboard.local`, and Apple Home (Matter) control.

## Setup (Mac)

1. Install the Arduino command-line tools and the ESP32 board support:
   ```
   brew install arduino-cli
   arduino-cli config init
   arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
   arduino-cli core update-index
   arduino-cli core install esp32:esp32
   arduino-cli lib install "Adafruit NeoPixel" ArduinoJson
   ```
   (Or use the Arduino IDE: add that URL under Settings > Additional boards manager URLs, install **esp32** by Espressif, pick **Adafruit MatrixPortal ESP32-S3** as the board.)
2. Plug the board in with a USB-C **data** cable and find its port: `ls /dev/cu.usbmodem*`.
3. For `next_trains`, copy `secrets.example.h` to `secrets.h` in the same folder and fill in your Wi-Fi name and password and your OneBusAway key. The board only sees 2.4 GHz Wi-Fi. `secrets.h` is git-ignored, so it never ends up in the repo.
4. Compile and flash, from this folder (swap in your port):
   ```
   arduino-cli compile --fqbn esp32:esp32:adafruit_matrixportal_esp32s3 next_trains
   arduino-cli upload -p /dev/cu.usbmodem1101 --fqbn esp32:esp32:adafruit_matrixportal_esp32s3 next_trains
   arduino-cli monitor -p /dev/cu.usbmodem1101 -c baudrate=115200
   ```

To watch a different station, change `STATION` and `STOP_IDS` at the top of `next_trains.ino`. Each station has two stop IDs, one per direction; they're all in the `STOPS` table near the top of [`index.html`](../index.html).

## Hardware prep

The 64x64 panels need the **Address E** jumper on the back of the Matrix Portal bridged with a small blob of solder. It's easiest to do before anything else is attached.
