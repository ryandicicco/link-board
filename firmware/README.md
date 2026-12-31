# Firmware for the physical board

Code for the LED version of the board, built on an [Adafruit Matrix Portal S3](https://www.adafruit.com/product/5778) (ESP32-S3 with Wi-Fi). It's being built up in steps; each folder is one Arduino sketch.

| Sketch | What it does | Needs |
| --- | --- | --- |
| [`hello_board`](hello_board/) | Checks that the board, cable and setup work: the little RGB LED cycles 1 Line green, 2 Line blue and amber, and the UP/DOWN buttons print to the Serial Monitor | Just the board |
| [`next_trains`](next_trains/) | Joins Wi-Fi, gets the next trains at one station from OneBusAway every 30 seconds, and prints them like the web board (`2 Line to Downtown Redmond: 4, 17 min (live)`). The LED shows the next train's line color and blinks amber when it's 2 min out. UP refreshes right away | The board, your Wi-Fi network credentials, and a OneBusAway API key (use `TEST` if you don't have one) |
| [`desk_light`](desk_light/) | The board as a stand-in for the finished display. UP / DOWN pick any of the 39 stations (remembered after a restart), the LED shows the next train like above, and it shows up in **Apple Home** as a dimmable light called Link Board: on/off and brightness from the Home app, Siri or automations, or the BOOT button, kept in sync both ways. It stops asking for train times while it's off. It also serves a **virtual panel** at http://linkboard.local that draws what the 128x128 LED panels will show, live, with buttons to change station and turn it on or off | Same as `next_trains`, plus an Apple home hub*. Build with `PartitionScheme=matter_8MB` (below) |

Coming next: drawing the departures on the four 64x64 LED panels, the LED strip map, a settings page at `linkboard.local`, and Apple Home (Matter) control.

*Supported devices for use as a home hub include: Apple TV (4th gen or newer), HomePod, HomePod mini, and HomeView. As of September 2025, alongside the release of iPadOS 26, iPads are no longer supported as home hubs.

## Setup (Mac)

1. Install the Arduino command-line tools and the ESP32 board support (with [Homebrew](https://brew.sh/)):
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

For `desk_light`, add the bigger memory layout Apple Home needs: `--fqbn esp32:esp32:adafruit_matrixportal_esp32s3:PartitionScheme=matter_8MB`. To add it to Apple Home: Home app > + > Add Accessory > More options, or scan the QR code / type the setup code it prints to the Serial Monitor. It's not certified, so Home asks you to confirm; tap Add Anyway. Hold BOOT for 5 seconds to remove it from Home.

To watch a different station, change `STATION` and `STOP_IDS` at the top of `next_trains.ino`. Each station has two stop IDs, one per direction; they're all in the `STOPS` table near the top of [`index.html`](../index.html).

The virtual panel page is made from [`tools/panel_template.html`](tools/panel_template.html), filled in with the LED font and glyphs into `desk_light/panel_html.h`.

## Hardware prep

The 64x64 panels need the **Address E** jumper on the back of the Matrix Portal bridged with a small blob of solder. It's easiest to do before anything else is attached.
