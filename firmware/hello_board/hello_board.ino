// Step 1: proves the Matrix Portal S3, the cable and the Mac setup all work.
// The little RGB LED (NeoPixel) cycles Link green, Link blue and amber, and the
// UP/DOWN buttons print to the Serial Monitor.
#include <Adafruit_NeoPixel.h>

Adafruit_NeoPixel px(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);
const uint32_t COLORS[] = {0x3DAE2B, 0x00A0DF, 0xFFB23F};  // 1 Line, 2 Line, amber
const char *NAMES[] = {"1 Line green", "2 Line blue", "amber"};

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUTTON_UP, INPUT_PULLUP);
  pinMode(PIN_BUTTON_DOWN, INPUT_PULLUP);
  px.begin();
  px.setBrightness(40);  // it's bright; keep it easy on the eyes
}

void loop() {
  static int i = 0;
  static uint32_t last = 0;
  if (millis() - last > 1000) {
    last = millis();
    px.setPixelColor(0, COLORS[i]);
    px.show();
    Serial.printf("Link Board says hi: %s\n", NAMES[i]);
    i = (i + 1) % 3;
  }
  if (digitalRead(PIN_BUTTON_UP) == LOW) { Serial.println("UP pressed"); delay(250); }
  if (digitalRead(PIN_BUTTON_DOWN) == LOW) { Serial.println("DOWN pressed"); delay(250); }
}
