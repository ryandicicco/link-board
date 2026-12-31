// Step 3: the "desk light" version of the board. Before the LED panels arrive, the little RGB LED stands in for them:
//  - UP / DOWN pick the station (all 39 Link stations, remembered after a restart), and its next trains print to the
//    Serial Monitor every 30 seconds
//  - the LED shows the next train's line color, and blinks amber when it's 2 min out
//  - the board shows up in Apple Home as a dimmable light called "Link Board": on/off and brightness work from the
//    Home app, Siri and automations, and from the board itself (BOOT button), and both sides stay in sync
//  - while it's off, the board stops asking for train times
//  - a "virtual panel" page at http://linkboard.local draws what the LED panels will show, from the board's live state,
//    with buttons to change station and turn it on/off
// BOOT button: click to turn on/off. Hold for 5+ seconds to remove it from Apple Home (then it can be added again).
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_NeoPixel.h>
#include <Matter.h>
#include <Preferences.h>
#include "secrets.h"
#include "stations.h"
#include <WebServer.h>
#include <ESPmDNS.h>
#include "panel_html.h"

const uint32_t REFRESH_MS = 30000;
Adafruit_NeoPixel px(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);
MatterDimmableLight light;   // what Apple Home sees
MatterButton bootButton;
Preferences prefs;           // keeps the station, on/off and brightness across restarts
int st = 0;                  // current station
bool lightOn = true;
uint8_t level = 128;         // brightness, 0-255 like Matter
uint32_t lastFetch = 0;
WebServer server(80);       // the virtual panel page and its data

struct Train { char line; char head[40]; long mins; bool live; };
Train trains[40];
int nTrains = 0;
struct Row { char line; const char *head; long t[2]; int n; bool live; };  // one line and direction, next two trains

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
  if (code != 200) { char tlsErr[100] = ""; tls.lastError(tlsErr, sizeof(tlsErr));
    Serial.printf("  %s: HTTP %d (%s; %s), free memory %u\n", stop, code, http.errorToString(code).c_str(), tlsErr, ESP.getFreeHeap()); http.end(); return false; }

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

// One row per line and direction, with its next two trains (like the board)
int groupRows(Row *rows, int maxRows) {
  int n = 0;
  bool shown[40] = {false};
  for (int i = 0; i < nTrains && n < maxRows; i++) {
    if (shown[i]) continue;
    Row &r = rows[n++];
    r.line = trains[i].line; r.head = trains[i].head; r.t[0] = trains[i].mins; r.n = 1; r.live = trains[i].live;
    for (int j = i + 1; j < nTrains; j++)
      if (trains[j].line == trains[i].line && strcmp(trains[j].head, trains[i].head) == 0) {
        if (r.n < 2) r.t[r.n++] = trains[j].mins;
        shown[j] = true;
      }
  }
  return n;
}

void refresh() {
  if (!lightOn) return;  // off: no need for train times
  if (WiFi.status() != WL_CONNECTED) { Serial.println("No Wi-Fi yet"); return; }
  nTrains = 0;
  for (const char *s : STATIONS[st].stops) fetchStop(s);
  std::sort(trains, trains + nTrains, [](const Train &a, const Train &b) { return a.mins < b.mins; });
  Serial.printf("\n%s, next trains:\n", STATIONS[st].name);
  Row rows[12];
  int n = groupRows(rows, 12);
  for (int i = 0; i < n; i++) {
    Serial.printf("%c Line to %s: ", rows[i].line, rows[i].head);
    if (rows[i].t[0] == 0) Serial.print("now"); else Serial.print(rows[i].t[0]);
    if (rows[i].n > 1) Serial.printf(", %ld", rows[i].t[1]);
    Serial.println(rows[i].live ? " min (live)" : " min (scheduled)");
  }
  if (!nTrains) Serial.println("No trains in the next 75 minutes.");
}

void pickStation(int i) {
  st = (i + N_STATIONS) % N_STATIONS;
  prefs.putInt("station", st);
  Serial.printf("\nStation: %s\n", STATIONS[st].name);
  nTrains = 0;
  refresh();
  lastFetch = millis();
}

// Apple Home (or the BOOT button) changed the light
bool onLightChange(bool on, uint8_t lvl) {
  bool turnedOn = on && !lightOn;
  lightOn = on; level = lvl;
  prefs.putBool("on", on);
  prefs.putUChar("level", lvl);
  Serial.printf("Light is now %s, brightness %d%%\n", on ? "ON" : "OFF", (lvl * 100 + 127) / 255);
  if (turnedOn) { refresh(); lastFetch = millis(); }
  return true;
}

void printPairing() {
  Serial.println("\nNot in Apple Home yet. In the Home app: + > Add Accessory > More options, pick Link Board,");
  Serial.printf("or enter this setup code: %s\n", Matter.getManualPairingCode().c_str());
  Serial.printf("QR code: %s\n", Matter.getOnboardingQRCodeUrl().c_str());
}

// What the virtual panel page draws
void sendState() {
  JsonDocument d;
  d["station"] = STATIONS[st].name;
  d["on"] = lightOn;
  d["level"] = level;
  d["inHome"] = Matter.isDeviceCommissioned();
  d["age"] = (millis() - lastFetch) / 1000;
  JsonArray arr = d["rows"].to<JsonArray>();
  Row rows[8];
  int n = groupRows(rows, 8);
  for (int i = 0; i < n; i++) {
    JsonObject o = arr.add<JsonObject>();
    o["line"] = String(rows[i].line); o["head"] = rows[i].head; o["live"] = rows[i].live;
    JsonArray t = o["t"].to<JsonArray>();
    for (int k = 0; k < rows[i].n; k++) t.add(rows[i].t[k]);
  }
  String out;
  serializeJson(d, out);
  server.send(200, "application/json", out);
}

void startWebServer() {
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html", PANEL_HTML); });
  server.on("/state.json", HTTP_GET, sendState);
  server.on("/station", HTTP_POST, [] { pickStation(st + (server.arg("d").toInt() < 0 ? -1 : 1)); sendState(); });
  server.on("/power", HTTP_POST, [] { light.toggle(); sendState(); });  // Apple Home sees this too
  server.begin();
  if (MDNS.begin("linkboard")) MDNS.addService("http", "tcp", 80);
  Serial.printf("Virtual panel: http://linkboard.local or http://%s\n", WiFi.localIP().toString().c_str());
}

void setup() {
  // Apple Home support takes most of the fast internal memory. Send anything bigger than 256 bytes (like the HTTPS
  // connection's buffers) to the board's 2 MB of PSRAM instead, so train lookups still have room.
  heap_caps_malloc_extmem_enable(256);
  Serial.begin(115200);
  pinMode(PIN_BUTTON_UP, INPUT_PULLUP);
  pinMode(PIN_BUTTON_DOWN, INPUT_PULLUP);
  bootButton.begin(0);  // the BOOT button
  prefs.begin("linkboard", false);
  st = prefs.getInt("station", 10) % N_STATIONS;  // Westlake until you pick one
  lightOn = prefs.getBool("on", true);
  level = prefs.getUChar("level", 128);
  px.begin();
  delay(1500);

  Serial.printf("Joining Wi-Fi \"%s\"", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) { delay(500); Serial.print("."); }
  Serial.println(WiFi.status() == WL_CONNECTED ? " connected" : " couldn't connect (check secrets.h)");

  startWebServer();

  light.begin(lightOn, level);
  light.onChange(onLightChange);
  Matter.setVendorName("Link Board");
  Matter.setProductName("Link Board");
  Matter.begin();
  if (!Matter.isDeviceCommissioned()) printPairing();
  else Serial.println("In Apple Home.");

  Serial.printf("\nStation: %s (UP / DOWN to change)\n", STATIONS[st].name);
  refresh();
  lastFetch = millis();
}

void loop() {
  server.handleClient();
  // Removed from Apple Home (in the Home app)? Restart so it's ready to be added again. Only once it had been added,
  // or it would keep restarting while it waits to be set up.
  static bool wasInHome = false;
  if (Matter.isDeviceCommissioned()) wasInHome = true;
  else if (wasInHome) { Serial.println("Removed from Apple Home. Restarting."); delay(500); ESP.restart(); }

  // UP / DOWN: previous / next station (on the board's order: 1 Line north to south, then the 2 Line east)
  static bool upWas = false, downWas = false;
  bool up = digitalRead(PIN_BUTTON_UP) == LOW, down = digitalRead(PIN_BUTTON_DOWN) == LOW;
  if (up && !upWas) pickStation(st - 1);
  if (down && !downWas) pickStation(st + 1);
  upWas = up; downWas = down;

  matterButtonEvent_t ev;
  while ((ev = bootButton.poll()) != MATTER_BUTTON_NONE) {
    if (ev == MATTER_BUTTON_CLICK) light.toggle();  // Apple Home sees this too
    else if (ev == MATTER_BUTTON_LONG_HOLD) { Serial.println("Removing from Apple Home..."); Matter.decommission(); }
  }

  if (millis() - lastFetch > REFRESH_MS) { lastFetch = millis(); refresh(); }

  static uint32_t lastPair = 0;
  if (!Matter.isDeviceCommissioned() && millis() - lastPair > 60000) { lastPair = millis(); printPairing(); }

  // The LED: off when the light is off; otherwise the next train's line color, blinking amber 2 min out
  uint32_t color = 0x200000;  // dim red: no train data
  if (!lightOn) color = 0;
  else if (nTrains) {
    color = trains[0].line == '1' ? 0x3DAE2B : trains[0].line == '2' ? 0x00A0DF : 0xFFFFFF;
    if (trains[0].mins <= 2 && (millis() / 500) % 2) color = 0xFFB23F;
  }
  px.setBrightness(max(2, level * 80 / 255));  // Home's 100% = a comfortable max for a bare LED
  px.setPixelColor(0, color);
  px.show();
  delay(20);
}
