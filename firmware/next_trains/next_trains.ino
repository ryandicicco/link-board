// Step 2: joins Wi-Fi, asks OneBusAway for the next trains at one station, and prints them to the Serial Monitor
// like the web board does. The little RGB LED shows the line of the very next train, and blinks amber when it's
// 2 minutes out or less. Press UP to refresh right away.
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_NeoPixel.h>
#include "secrets.h"

// The station to watch: its two platform stop IDs (one per direction). These are Westlake's; the full list is the
// STOPS table near the top of the board's index.html.
const char *STATION = "Westlake";
const char *STOP_IDS[] = {"40_1108", "40_1121"};
const uint32_t REFRESH_MS = 30000;

Adafruit_NeoPixel px(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);

struct Train { char line; char head[40]; long mins; bool live; };
Train trains[40];
int nTrains = 0;

char lineFor(const char *routeId) {
  if (strcmp(routeId, "40_100479") == 0) return '1';
  if (strcmp(routeId, "40_2LINE") == 0) return '2';
  return '?';
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.printf("Joining Wi-Fi \"%s\"", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) { delay(500); Serial.print("."); }
  Serial.println(WiFi.status() == WL_CONNECTED ? " connected" : " couldn't connect (check secrets.h)");
}

// Adds the trains leaving from one platform to trains[]
bool fetchStop(const char *stop) {
  WiFiClientSecure tls;
  tls.setInsecure();  // skip certificate checks for now; fine for public, read-only transit data
  HTTPClient http;
  http.useHTTP10(true);  // plain (not chunked) response, simpler for the board to read
  String url = String("https://api.pugetsound.onebusaway.org/api/where/arrivals-and-departures-for-stop/") + stop +
               ".json?minutesBefore=0&minutesAfter=75&key=" + OBA_KEY;
  if (!http.begin(tls, url)) return false;
  int code = http.GET();
  if (code != 200) { Serial.printf("  %s: HTTP %d\n", stop, code); http.end(); return false; }

  // Only keep the few fields we need; the full answer is tens of KB
  JsonDocument filter;
  filter["currentTime"] = true;
  JsonObject f = filter["data"]["entry"]["arrivalsAndDepartures"][0].to<JsonObject>();
  f["routeId"] = true; f["tripHeadsign"] = true; f["predictedDepartureTime"] = true; f["scheduledDepartureTime"] = true;
  JsonDocument doc;
  String body = http.getString();  // wait for the whole answer; reading it as it streams in can cut it short
  DeserializationError err = deserializeJson(doc, body, DeserializationOption::Filter(filter));
  http.end();
  if (err) { Serial.printf("  %s: couldn't read the answer (%s)\n", stop, err.c_str()); return false; }

  long long now = doc["currentTime"].as<long long>();
  for (JsonObject a : doc["data"]["entry"]["arrivalsAndDepartures"].as<JsonArray>()) {
    if (nTrains >= 40) break;
    long long pred = a["predictedDepartureTime"] | 0LL, sch = a["scheduledDepartureTime"] | 0LL;
    long long t = pred ? pred : sch;
    long mins = (long)((t - now) / 60000);
    if (mins < 0) continue;
    Train &tr = trains[nTrains++];
    tr.line = lineFor(a["routeId"] | "");
    strlcpy(tr.head, a["tripHeadsign"] | "?", sizeof(tr.head));
    tr.mins = mins; tr.live = pred != 0;
  }
  return true;
}

void refresh() {
  connectWiFi();
  if (WiFi.status() != WL_CONNECTED) return;
  nTrains = 0;
  for (const char *s : STOP_IDS) fetchStop(s);
  std::sort(trains, trains + nTrains, [](const Train &a, const Train &b) { return a.mins < b.mins; });

  // Like the board: one row per line and direction, with its next two trains
  Serial.printf("\n%s, next trains:\n", STATION);
  bool shown[40] = {false};
  for (int i = 0; i < nTrains; i++) {
    if (shown[i]) continue;
    String row = String(trains[i].line) + " Line to " + trains[i].head + ": " + (trains[i].mins == 0 ? "now" : String(trains[i].mins));
    shown[i] = true;
    for (int j = i + 1; j < nTrains; j++)
      if (!shown[j] && trains[j].line == trains[i].line && strcmp(trains[j].head, trains[i].head) == 0) {
        row += ", " + String(trains[j].mins); shown[j] = true; break;
      }
    for (int j = i + 1; j < nTrains; j++)  // later trains in this direction don't get rows of their own
      if (trains[j].line == trains[i].line && strcmp(trains[j].head, trains[i].head) == 0) shown[j] = true;
    row += trains[i].live ? " min (live)" : " min (scheduled)";
    Serial.println(row);
  }
  if (!nTrains) Serial.println("No trains in the next 75 minutes.");
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUTTON_UP, INPUT_PULLUP);
  px.begin();
  px.setBrightness(40);
  delay(1500);
  refresh();
}

void loop() {
  static uint32_t last = millis();
  if (millis() - last > REFRESH_MS || digitalRead(PIN_BUTTON_UP) == LOW) { last = millis(); refresh(); }

  // The LED: line color of the next train; blinks amber when it's 2 min out or less
  uint32_t color = 0x200000;  // dim red: no data
  if (nTrains) {
    color = trains[0].line == '1' ? 0x3DAE2B : trains[0].line == '2' ? 0x00A0DF : 0xFFFFFF;
    if (trains[0].mins <= 2 && (millis() / 500) % 2) color = 0xFFB23F;
  }
  px.setPixelColor(0, color);
  px.show();
  delay(20);
}
