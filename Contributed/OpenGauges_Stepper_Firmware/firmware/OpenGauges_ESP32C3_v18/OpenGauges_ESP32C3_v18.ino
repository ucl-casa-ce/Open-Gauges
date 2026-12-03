/*
  Open Gauges — one firmware for every stepper gauge   (v18)
  v18: "Find LED 0" on the settings page (LEDs). Show LED 0 lights it red and points the pointer
      where the gauge thinks it is; nudge the pointer onto the lit LED, then Set LED 0 here.
      The page says where LED 0 should be (the start of the strip: on the standard case, the
      gap just right of 6 o'clock, about 148 degrees). Set the home offset first.
  v17: steadier homing. A hall sensor that flickers at the edge of the magnet could make the
      start-up measurement of one turn come out far too small (e.g. 256 steps, not ~4096);
      after that every re-home gave up after about 45 degrees and flashed red, and the pointer
      positions were off. Now: after stepping off the magnet the pointer rolls 30 degrees clear
      before looking again, the magnet must read for 4 steps in a row, a measured turn is only
      accepted between 3500 and 4700 steps, and the two-turn search always allows at least two
      real turns.
  v16: Home Assistant settings made simpler. The username and password typed under
      Home Assistant are always used, even with the broker left blank (= the weather feed's
      broker); before, a blank broker quietly used the weather feed's login instead. The topic
      prefix moves under "Advanced", and the page shows exactly where the gauge publishes and
      which discovery prefix to set in Home Assistant.
  v15: Home Assistant topic prefix (settings page, "Home Assistant"). On a shared broker where
      your login may only publish under your own area (e.g. personal/<you>/), set the prefix
      to that: the gauge then uses <prefix>opengauge/<id>/... for its state and commands and
      <prefix>homeassistant/... for discovery. In Home Assistant set the MQTT discovery prefix
      to <prefix>homeassistant (e.g. personal/<you>/homeassistant). Blank = as before
      (opengauge/<id>, homeassistant/), e.g. for the Mosquitto add-on.
  v14: double-tap (controller board): on the wind direction gauge the ring shows a wind rose
      for 10 seconds, even at night: where the wind has come from over the last 6 hours,
      blue for now and then, white for most of the time. On the other gauges a double-tap
      lights the backlight for a minute when it's off. Settings page: "Show wind rose".
  v13: Home Assistant: the gauge adds itself through MQTT discovery (reading, backlight as a
      light with brightness and colour, backlight mode, re-home button, firmware update).
      Settings page, "Home Assistant". Firmware updates from GitHub: the gauge checks once a
      day; Settings page, "Firmware": Check / Install (the ring fills green, then it restarts).
      Needs Partition Scheme "Minimal SPIFFS (1.9MB APP with OTA)" (as v10 on).
  (v12 was a trial build without the WiFiManager library; not used.)
  v11: backlight option "On between set times" (on at / off at, e.g. 07:00 to 23:00).
  v10: settings page always on by default (option: close 10 min after last use). One
      optional gauge password protects the settings page (user name "gauge") and
      wireless uploads. Saved passwords are never shown again: the setup page leaves
      them blank (blank = keep, "-" = remove) and no longer shows the Wi-Fi password.
      On the controller board, a double-tap on the gauge opens the settings page
      (LIS2DH12 accelerometer; skipped on a C3 Super Mini, which has none).
  v9: more than one of the same gauge on one Wi-Fi. An optional name for the gauge
      (setup page, or the settings page's "Gauge name") is added to its network name:
      opengauge-winddirection-kitchen.local. Blank = as before. If the name is already
      taken by another gauge when it starts (e.g. two wind direction gauges, no names
      set), it uses the next free one, -2, -3..., and the settings page shows which.
  v8: LED power limit. Before each update the firmware estimates the LED current
      (about 12 mA per colour channel at full) and, only if it would go over
      LED_LIMIT_MA (900 mA), dims that frame evenly to fit. Coloured light, a lit
      section of the ring and the trend/max LEDs are normally untouched; only near-white
      on the whole ring above about a third brightness gets held back. Keeps the LED
      ring PCB's 1 A JST SH socket (and a USB supply) within limits. Strip set-ups work
      exactly as before. Set LED_LIMIT_MA to 0 to switch the limit off.
  v7: works on the Open Gauges controller board as well as the C3 Super Mini. The board
      switches the LEDs' 5 V with a transistor on GPIO20; it is turned on at start-up
      (on a Super Mini GPIO20 is unused, so nothing changes there). Pins are otherwise
      the same on both.
  v6: the lit section can follow the pointer: centred on it and moving with it as it
      travels (soft edges, so it glides rather than jumps). Settings page, Backlight:
      "Lit section: follows the pointer", with the width slider (12 LEDs to start).
      Uses the LED 0 position, now shown for every gauge, to line up with the pointer.
  v5: LEDs past the 84 that make up the ring (strips are cut a few LEDs long, and
      the spare ones overlap LED 0) are now sent "off" every time, so they no longer
      keep a stale colour (e.g. green) once part of the ring is dark.
  v4: slimmer: Open-Meteo is fetched with a plain HTTP request instead of the
      HTTPClient library, so the sketch fits the default partition scheme again.
      No features removed.
  v3: backlight range on the settings page: light the full ring, or just a section of
      it (centre + width sliders, live preview) for a pool of ambient light and shadow
      across a front-lit dial. Trend, day's-max and warning LEDs still light anywhere.
  v2: backlight colour sliders on the settings page (live preview), to take the
      green tint out of a PCB dial lit through its FR-4 core; gauge name and IP shown
      on the settings page.
  Board: ESP32-C3 Super Mini or the Open Gauges controller board (ESP32-C3-MINI-1)
         (Arduino core for ESP32 v3.x)
  Motor: 28BYJ-48 + ULN2003 driver   Homing: KY-003 hall sensor + 5 mm magnet
  LEDs:  WS2812 / NeoPixel strip around the rim

  Gauges: wind direction, wind speed, air pressure, temperature, daily rainfall.
  Same wiring for all of them. Which gauge it is gets chosen from your phone.

  NOTHING TO EDIT IN THIS FILE.
  - First power-up: the ring turns CYAN and the gauge makes its own Wi-Fi network
    "OpenGauge-xxxx" (password: opengauge). Join it on your phone and the setup page
    opens (if it doesn't, browse to 192.168.4.1). Choose the gauge type and your Wi-Fi,
    check the weather feed, and press Save.
  - Settings page: with your phone on the same Wi-Fi, browse to
    http://opengauge-<type>.local (or the gauge's IP, shown in the Serial Monitor), where
    <type> is winddirection, windspeed, pressure, temperature or rainfall.
    Two or more of the same gauge? Give each a name (e.g. kitchen) on the setup page:
    http://opengauge-<type>-<name>.local. Keep it short: the whole name can be 32 characters
    at most, so up to 8 letters for a wind direction gauge, 10 for temperature.
    The setup page shows the address before you save.
    Backlight, weather feed (with a live check that data is arriving), pointer tuning
    and gauge type. The page is always on (or, if you choose, closes 10 minutes after start-up or after it was
    last used; restart the gauge or press its BOOT button to open it again.
  - Rejoins the Wi-Fi and the feed by itself after a drop-out (restarts after 10 min without Wi-Fi).
  - No weather station? Choose Open-Meteo as the data source (setup or settings page):
    modelled data for the gauge's location, free, no key. Checked every 15 minutes.
  - Back to the full setup page (e.g. a new Wi-Fi network): hold BOOT while the ring is
    RED at power-up. If the saved Wi-Fi can't be found at start-up, the setup page opens
    for 3 minutes by itself, then the gauge keeps trying the saved network.
  - Wireless updates: once on your Wi-Fi the gauge shows up in the Arduino IDE under
    Tools > Port as a network port. Upload as normal; the ring fills green.
    (The IDE asks for a password even if you didn't set one: type anything.)
  - Homing failure: if the magnet isn't found within two turns the ring flashes red,
    the gauge carries on, LED 0 stays red as a warning, and it retries every hour.

  Start-up colours: RED started, CYAN setup page, BLUE Wi-Fi, YELLOW homing,
  PURPLE self-test, then the backlight (or dark) when ready.

  Libraries (Library Manager): AccelStepper, PubSubClient, ArduinoJson (v7),
                               Adafruit NeoPixel, WiFiManager (by tzapu, 2.0.17+)
  Tools menu: Board "ESP32C3 Dev Module", USB CDC On Boot "Enabled",
              Partition Scheme: one "with OTA" — default 1.2MB APP works, but
              "Minimal SPIFFS (1.9MB APP with OTA)" leaves room for future versions.
              (Change the scheme over USB once; wireless updates work after that.)
*/

#include <WiFi.h>
#include <WiFiManager.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <AccelStepper.h>
#include <Adafruit_NeoPixel.h>
#include <time.h>
#include <initializer_list>
#include <Wire.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include "github_ca.h"

#define FW_VERSION 18        // bump for each release; the GitHub update check compares this

// ===========================================================================
// HARDWARE (the same for every gauge)
// ===========================================================================
#define IN1_PIN   4     // ULN2003 IN1
#define IN2_PIN   3     // ULN2003 IN2
#define IN3_PIN   1     // ULN2003 IN3
#define IN4_PIN   0     // ULN2003 IN4
#define HALL_PIN  7     // KY-003 S
#define HALL_PWR  5     // optional: KY-003 + here to power it only while homing
#define LED_PIN   10    // LED strip DIN
#define SETUP_BTN_PIN  9     // on-board BOOT button
#define I2C_SDA_PIN    8     // controller board: Qwiic, accelerometer, light sensor
#define I2C_SCL_PIN    2
#define ACC_ADDR       0x19  // LIS2DH12 on the controller board (SA0 high)
#define LED_PWR_PIN    20    // controller board: HIGH switches the LEDs' 5 V on (unused on a Super Mini)

#define NUM_LEDS          84      // LEDs that make up the ring (the backlight range, LED finder etc.)
#define STRIP_LEDS        100     // LEDs the firmware sends data for: covers strips cut a few LEDs
                                  // long; the spares past NUM_LEDS are always kept off
#define WARN_LED          0       // lit red while homing has failed
#define HIGHLIGHT_BRIGHT  255     // trend / day's-max LEDs
#define TREND_FADE_MIN    30      // lowest point of the pulse for a rapid change
#define LED_LIMIT_MA      900     // LED current limit (mA); 0 = no limit. LED ring PCB socket is rated 1 A
#define LED_MA_PER_CH     12      // WS2812B-type LEDs: ~12 mA per colour channel at full
#define LED_IDLE_MA       1       // per LED with everything off
const uint8_t backlightRGB[3] = {255, 255, 255};
const float   pulsePeriodS    = 2.0;

// Where the LEDs sit (used to light the LED beside a value, e.g. the day's max).
// LED 0 is at the gap just right of 6 o'clock and the strip runs anticlockwise.
const float led0BearingDefault = 148; // bearing of LED 0, degrees clockwise from 12 o'clock (set per gauge on the settings page)
const float ledsPerMetre   = 144.0;
const float stripRadiusMm  = 95.0;
const int   ledDirection   = -1;      // -1 = anticlockwise from LED 0
const float degPerLed      = 360.0 / (2.0 * PI * stripRadiusMm / 1000.0 * ledsPerMetre);

long  stepsPerRevolution = 4096;      // measured at start-up
float stepsPerDegree     = stepsPerRevolution / 360.0;
const float homingSpeed  = 300.0;
const float runSpeed     = 400.0;
const float runAccel     = 150.0;
const unsigned long rehomeIntervalMs = 6UL * 60UL * 60UL * 1000UL;  // every 6 h
const unsigned long rehomeRetryMs    = 60UL * 60UL * 1000UL;        // hourly after a failure
const float duskSunAngle = -0.833;    // -0.833 = sunset, -6 = civil dusk

#define SETUP_AP_PASSWORD "opengauge"
#define DEMO_FEED "personal/ucfnaps/downhamweather/"   // Andy's station, as a working demo

// ===========================================================================
// GAUGE TYPES
// ===========================================================================
enum GaugeType { G_NONE = -1, G_WINDDIR = 0, G_WINDSPEED, G_PRESSURE, G_TEMP, G_RAIN, G_COUNT };
enum Extra { EX_NONE, EX_TREND, EX_DAYMAX };

struct KeyDef { const char* key; const char* unit; };   // unit nullptr = "bare" key

// JSON keys to look for, best first
const KeyDef dirKeys[]   = {{"winddir1min","deg"},{"windDir1min","deg"},{"windDir","deg"},{"wind_dir","deg"},{"windDir_degree_compass","deg"},{"winddir","deg"}};
const KeyDef speedKeys[] = {{"windgust1min",nullptr},{"windGust1min",nullptr},{"windGust_mph","mph"},
                            {"windGust_kph","kph"},{"windGust_mps","mps"},{"windGust_knot","knot"},
                            {"windGust",nullptr},{"value",nullptr}};
const KeyDef presKeys[]  = {{"barometer_mbar","hPa"},{"barometer_hPa","hPa"},{"barometer_inHg","inHg"},
                            {"barometer",nullptr},{"pressure_mbar","hPa"},{"pressure_hPa","hPa"},
                            {"pressure_inHg","inHg"},{"pressure",nullptr}};
const KeyDef tempKeys[]  = {{"outTemp_C","C"},{"outTemp_degree_C","C"},{"outTemp_F","F"},
                            {"outTemp_degree_F","F"},{"outTemp",nullptr},{"temperature_C","C"},
                            {"temperature_F","F"},{"temperature",nullptr}};
const KeyDef rainKeys[]  = {{"dayRain_mm","mm"},{"dayRain_cm","cm"},{"dayRain_in","in"},
                            {"dayRain",nullptr},{"day_rain",nullptr}};

// Plain-number topics: these name endings give the units (e.g. ".../dayRain_cm")
const char* const speedSuffixes[] = {"_kph", "_mps", "_knot"};
const char* const tempSuffixes[]  = {"_F"};
const char* const rainSuffixes[]  = {"_cm", "_in"};

const int presRising[]  = {79, 80, 82, 83, 1, 2};
const int presFalling[] = {70, 71, 72, 73, 74};
const int tempRising[]  = {83, 1, 2, 3};
const int tempFalling[] = {68, 69, 70, 71, 72, 73, 74};

struct Profile {
  const char* name;          // short name: hostnames, setup network
  const char* title;
  const char* unit;          // shown on the settings page
  bool  full360;             // wind direction: whole circle, shortest way round
  int   nPoints;             // scale breakpoints: value -> bearing (deg clockwise from 12)
  float val[4];
  float deg[4];
  float minValid, maxValid;  // readings outside this are ignored
  float deadband;            // don't move for smaller changes
  float smoothing;           // 1 = none, 0.2 = light smoothing
  const char* topic;         // default topic
  float homeOffset, backlash;// defaults
  const char* unitChoices;   // units of a bare JSON key: "value:label,value:label"
  const char* defaultUnits;
  const char* plainUnits;    // units of a plain-number topic with no unit ending
  const KeyDef* keys; int nKeys;
  const char* const* suffixes; int nSuffixes;
  Extra extra;
  float trendOn, trendOff, trendFast;      // 3-hour change thresholds
  const int* risingLeds; int nRising;
  const int* fallingLeds; int nFalling;
  uint8_t risingRGB[3], fallingRGB[3];
};

#define COUNT_OF(a) (int)(sizeof(a) / sizeof(a[0]))
const Profile profiles[G_COUNT] = {
  { "Wind", "Wind direction", "°", true, 2, {0, 360}, {0, 360}, -360, 720, 2.0, 1.0,
    DEMO_FEED "winddir1min", 6.0, 4.0, "deg:degrees", "deg", "deg",
    dirKeys, COUNT_OF(dirKeys), nullptr, 0, EX_NONE, 0, 0, 0, nullptr, 0, nullptr, 0, {0,0,0}, {0,0,0} },
  { "Speed", "Wind speed", "mph", false, 2, {0, 40}, {-135, 135}, 0, 200, 0.2, 1.0,
    DEMO_FEED "windgust1min", 17.0, 2.0, "mph:mph,kph:km/h,mps:m/s,knot:knots", "mph", "mph",
    speedKeys, COUNT_OF(speedKeys), speedSuffixes, COUNT_OF(speedSuffixes), EX_DAYMAX, 0, 0, 0,
    nullptr, 0, nullptr, 0, {0,0,0}, {0,0,0} },
  { "Pressure", "Air pressure", "hPa", false, 2, {950, 1050}, {-135, 135}, 870, 1090, 0.1, 0.2,
    DEMO_FEED "loop", 14.0, 4.0, "hPa:hPa (inHg is spotted automatically)", "hPa", "hPa",
    presKeys, COUNT_OF(presKeys), nullptr, 0, EX_TREND, 0.5, 0.3, 3.6,
    presRising, COUNT_OF(presRising), presFalling, COUNT_OF(presFalling), {0, 200, 60}, {255, 70, 0} },
  { "Temp", "Temperature", "°C", false, 2, {-10, 40}, {-135, 135}, -40, 60, 0.1, 0.2,
    DEMO_FEED "loop", 19.0, 4.0, "F:°F (weeWX US units),C:°C", "F", "C",
    tempKeys, COUNT_OF(tempKeys), tempSuffixes, COUNT_OF(tempSuffixes), EX_TREND, 1.0, 0.5, 4.0,
    tempRising, COUNT_OF(tempRising), tempFalling, COUNT_OF(tempFalling), {255, 70, 0}, {0, 120, 255} },
  { "Rain", "Daily rainfall", "mm", false, 4, {0, 2, 10, 50}, {-135, -94.0909, -28.6364, 135},
    0, 1000, 0.1, 1.0,
    DEMO_FEED "loop", 13.0, 4.0, "mm:mm (METRICWX),cm:cm (METRIC),in:inches (US)", "mm", "mm",
    rainKeys, COUNT_OF(rainKeys), rainSuffixes, COUNT_OF(rainSuffixes), EX_NONE, 0, 0, 0,
    nullptr, 0, nullptr, 0, {0,0,0}, {0,0,0} },
};

// ===========================================================================
// SETTINGS (saved in flash; set from the phone)
// ===========================================================================
enum LightsMode { LIGHTS_ON = 0, LIGHTS_OFF = 1, LIGHTS_DUSK = 2, LIGHTS_TIMES = 3 };
enum Source { SRC_MQTT = 0, SRC_OPENMETEO = 1 };   // weather station, or modelled data for the location

struct Config {
  int   gaugeType      = G_NONE;
  int   source         = SRC_MQTT;
  char  mqttServer[64] = "mqtt.cetools.org";
  int   mqttPort       = 1883;
  char  mqttUser[32]   = "";
  char  mqttPass[32]   = "";
  int   lightsMode     = LIGHTS_DUSK;
  int   offHour        = 0;
  int   offMinute      = 0;
  int   onHour         = 7;                 // for "On between set times"
  int   onMinute       = 0;
  float latitude       = 0.0;
  float longitude      = 0.0;
  char  tz[48]         = "GMT0BST,M3.5.0/1,M10.5.0";   // UK
  int   brightness     = 120;
  int   tint[3]        = {255, 255, 255};   // backlight colour: turn green down to offset a PCB dial's tint
  int   bandCentre     = 0;                 // backlight range: LED at the middle of the lit section
  int   bandWidth      = NUM_LEDS;          // how many LEDs are lit (NUM_LEDS = full ring)
  int   bandFollow     = 0;                 // 1 = the lit section follows the pointer
  char  otaPass[32]    = "";
  char  location[21]   = "";                // optional gauge name, added to the network name
  int   webAlways      = 1;                 // 1 = settings page always on; 0 = closes 10 min after last use
  int   haOn           = 0;                 // Home Assistant discovery on/off
  char  haServer[64]   = "";                // blank = use the weather feed's MQTT server
  int   haPort         = 1883;
  char  haUser[32]     = "";
  char  haPass[32]     = "";
  char  haPrefix[48]   = "";                // v15: topic prefix, e.g. "personal/ucfnaps/" (blank = none)
} cfg;

// Kept separately for each gauge type, so switching type doesn't lose them
struct TypeSettings {
  char  topic[128];
  char  units[6];
  float homeOffsetDeg;
  float backlashDeg;
  float trimLowDeg;          // nudge at the bottom-left end, fading to nothing at the top
  float trimHighDeg;         // nudge at the bottom-right end
  char  risingLeds[48];      // LED numbers beside RISING, e.g. "79,80,82,83,1,2"
  char  fallingLeds[48];     // LED numbers beside FALLING
  float led0Bearing;         // where LED 0 sits, for the LED beside a value (day's max)
} ts;

Preferences prefs;

const Profile& P() { return profiles[cfg.gaugeType < 0 ? G_RAIN : cfg.gaugeType]; }

void getStr(const char* key, char* buf, size_t len) {
  if (prefs.isKey(key)) prefs.getString(key, buf, len);
}
float getF(const char* key, float def) { return prefs.isKey(key) ? prefs.getFloat(key, def) : def; }
int   getI(const char* key, int def)   { return prefs.isKey(key) ? prefs.getInt(key, def)   : def; }

bool unitAllowed(int t, const char* u) {
  String list = String(",") + profiles[t].unitChoices;
  return list.indexOf(String(",") + u + ":") >= 0;
}

void loadTypeSettings(int t, TypeSettings& s) {
  const Profile& p = profiles[t];
  strlcpy(s.topic, p.topic, sizeof(s.topic));
  strlcpy(s.units, p.defaultUnits, sizeof(s.units));
  s.homeOffsetDeg = p.homeOffset;
  s.backlashDeg   = p.backlash;
  s.trimLowDeg = s.trimHighDeg = 0;
  s.led0Bearing = led0BearingDefault;
  s.risingLeds[0] = s.fallingLeds[0] = 0;
  for (int i = 0; i < p.nRising; i++)
    snprintf(s.risingLeds + strlen(s.risingLeds), sizeof(s.risingLeds) - strlen(s.risingLeds), "%s%d", i ? "," : "", p.risingLeds[i]);
  for (int i = 0; i < p.nFalling; i++)
    snprintf(s.fallingLeds + strlen(s.fallingLeds), sizeof(s.fallingLeds) - strlen(s.fallingLeds), "%s%d", i ? "," : "", p.fallingLeds[i]);
  char k[12];
  prefs.begin("ogauge", true);
  if (t == G_RAIN) {                           // settings from the rain-gauge trial sketch
    getStr("topic", s.topic, sizeof(s.topic));
    getStr("units", s.units, sizeof(s.units));
    s.homeOffsetDeg = getF("homeOff", s.homeOffsetDeg);
    s.backlashDeg   = getF("backlash", s.backlashDeg);
    s.trimLowDeg    = getF("trim0", 0);
    s.trimHighDeg   = getF("trimF", 0);
  }
  snprintf(k, sizeof(k), "topic%d", t); getStr(k, s.topic, sizeof(s.topic));
  snprintf(k, sizeof(k), "units%d", t); getStr(k, s.units, sizeof(s.units));
  snprintf(k, sizeof(k), "home%d", t);  s.homeOffsetDeg = getF(k, s.homeOffsetDeg);
  snprintf(k, sizeof(k), "back%d", t);  s.backlashDeg   = getF(k, s.backlashDeg);
  snprintf(k, sizeof(k), "tlo%d", t);   s.trimLowDeg    = getF(k, s.trimLowDeg);
  snprintf(k, sizeof(k), "thi%d", t);   s.trimHighDeg   = getF(k, s.trimHighDeg);
  snprintf(k, sizeof(k), "rise%d", t);  getStr(k, s.risingLeds, sizeof(s.risingLeds));
  snprintf(k, sizeof(k), "fall%d", t);  getStr(k, s.fallingLeds, sizeof(s.fallingLeds));
  snprintf(k, sizeof(k), "led0%d", t);  s.led0Bearing   = getF(k, s.led0Bearing);
  prefs.end();
  if (!unitAllowed(t, s.units)) strlcpy(s.units, p.defaultUnits, sizeof(s.units));
}

void saveTypeSettings(int t, const TypeSettings& s) {
  char k[12];
  prefs.begin("ogauge", false);
  snprintf(k, sizeof(k), "topic%d", t); prefs.putString(k, s.topic);
  snprintf(k, sizeof(k), "units%d", t); prefs.putString(k, s.units);
  snprintf(k, sizeof(k), "home%d", t);  prefs.putFloat(k, s.homeOffsetDeg);
  snprintf(k, sizeof(k), "back%d", t);  prefs.putFloat(k, s.backlashDeg);
  snprintf(k, sizeof(k), "tlo%d", t);   prefs.putFloat(k, s.trimLowDeg);
  snprintf(k, sizeof(k), "thi%d", t);   prefs.putFloat(k, s.trimHighDeg);
  snprintf(k, sizeof(k), "rise%d", t);  prefs.putString(k, s.risingLeds);
  snprintf(k, sizeof(k), "fall%d", t);  prefs.putString(k, s.fallingLeds);
  snprintf(k, sizeof(k), "led0%d", t);  prefs.putFloat(k, s.led0Bearing);
  prefs.end();
}

void loadConfig() {
  prefs.begin("ogauge", true);
  cfg.gaugeType = getI("gtype", G_NONE);
  if (cfg.gaugeType < G_NONE || cfg.gaugeType >= G_COUNT) cfg.gaugeType = G_NONE;
  cfg.source = getI("src", cfg.source) == SRC_OPENMETEO ? SRC_OPENMETEO : SRC_MQTT;
  getStr("server", cfg.mqttServer, sizeof(cfg.mqttServer));
  cfg.mqttPort   = getI("port", cfg.mqttPort);
  getStr("user", cfg.mqttUser, sizeof(cfg.mqttUser));
  getStr("pass", cfg.mqttPass, sizeof(cfg.mqttPass));
  cfg.lightsMode = getI("lights", cfg.lightsMode);
  cfg.offHour    = getI("offH", cfg.offHour);
  cfg.offMinute  = getI("offM", cfg.offMinute);
  cfg.onHour     = getI("onH", cfg.onHour);
  cfg.onMinute   = getI("onM", cfg.onMinute);
  cfg.latitude   = getF("lat", cfg.latitude);
  cfg.longitude  = getF("lon", cfg.longitude);
  getStr("tz", cfg.tz, sizeof(cfg.tz));
  cfg.brightness = getI("bright", cfg.brightness);
  cfg.tint[0] = constrain(getI("tintR", 255), 0, 255);
  cfg.tint[1] = constrain(getI("tintG", 255), 0, 255);
  cfg.tint[2] = constrain(getI("tintB", 255), 0, 255);
  cfg.bandCentre = constrain(getI("bandC", 0), 0, NUM_LEDS - 1);
  cfg.bandWidth  = constrain(getI("bandW", NUM_LEDS), 1, NUM_LEDS);
  cfg.bandFollow = getI("bandF", 0) ? 1 : 0;
  getStr("otaPass", cfg.otaPass, sizeof(cfg.otaPass));
  getStr("loc", cfg.location, sizeof(cfg.location));
  cfg.webAlways = getI("webA", 1) ? 1 : 0;
  cfg.haOn   = getI("haOn", 0) ? 1 : 0;
  getStr("haSrv",  cfg.haServer, sizeof(cfg.haServer));
  cfg.haPort = getI("haPort", 1883);
  getStr("haUser", cfg.haUser, sizeof(cfg.haUser));
  getStr("haPass", cfg.haPass, sizeof(cfg.haPass));
  getStr("haPfx",  cfg.haPrefix, sizeof(cfg.haPrefix));
  prefs.end();
  if (cfg.gaugeType >= 0) loadTypeSettings(cfg.gaugeType, ts);
}

void saveConfig() {
  prefs.begin("ogauge", false);
  prefs.putInt("gtype",     cfg.gaugeType);
  prefs.putInt("src",       cfg.source);
  prefs.putString("server", cfg.mqttServer);
  prefs.putInt("port",      cfg.mqttPort);
  prefs.putString("user",   cfg.mqttUser);
  prefs.putString("pass",   cfg.mqttPass);
  prefs.putInt("lights",    cfg.lightsMode);
  prefs.putInt("offH",      cfg.offHour);
  prefs.putInt("offM",      cfg.offMinute);
  prefs.putInt("onH",       cfg.onHour);
  prefs.putInt("onM",       cfg.onMinute);
  prefs.putFloat("lat",     cfg.latitude);
  prefs.putFloat("lon",     cfg.longitude);
  prefs.putString("tz",     cfg.tz);
  prefs.putInt("bright",    cfg.brightness);
  prefs.putInt("tintR",     cfg.tint[0]);
  prefs.putInt("tintG",     cfg.tint[1]);
  prefs.putInt("tintB",     cfg.tint[2]);
  prefs.putInt("bandC",     cfg.bandCentre);
  prefs.putInt("bandW",     cfg.bandWidth);
  prefs.putInt("bandF",     cfg.bandFollow);
  prefs.putString("otaPass", cfg.otaPass);
  prefs.putString("loc",     cfg.location);
  prefs.putInt("webA",       cfg.webAlways);
  prefs.putInt("haOn",       cfg.haOn);
  prefs.putString("haSrv",   cfg.haServer);
  prefs.putInt("haPort",     cfg.haPort);
  prefs.putString("haUser",  cfg.haUser);
  prefs.putString("haPass",  cfg.haPass);
  prefs.putString("haPfx",   cfg.haPrefix);
  prefs.end();
}

// ===========================================================================
// OBJECTS & STATE
// ===========================================================================
AccelStepper stepper(AccelStepper::HALF4WIRE, IN1_PIN, IN3_PIN, IN2_PIN, IN4_PIN);
Adafruit_NeoPixel strip(STRIP_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// Show the strip, dimming this frame evenly if it would draw more than LED_LIMIT_MA.
// The pixel buffer is restored afterwards, so the drawing code never sees the change.
uint8_t ledShadow[STRIP_LEDS * 3];
void showLimited() {
  uint8_t* px = strip.getPixels();
  const uint16_t nBytes = strip.numPixels() * 3;
  uint32_t sum = 0;
  for (uint16_t i = 0; i < nBytes; i++) sum += px[i];
  const uint32_t idle   = (uint32_t)strip.numPixels() * LED_IDLE_MA;
  const uint32_t budget = (LED_LIMIT_MA > idle) ? (uint32_t)LED_LIMIT_MA - idle : 0;
  const uint32_t est    = (sum * LED_MA_PER_CH) / 255;
  if (LED_LIMIT_MA == 0 || est <= budget) { strip.show(); return; }
  memcpy(ledShadow, px, nBytes);
  const uint32_t k = (budget * 65536UL) / est;           // < 1.0 in 16.16 fixed point
  for (uint16_t i = 0; i < nBytes; i++) px[i] = (uint8_t)(((uint32_t)px[i] * k) >> 16);
  strip.show();
  memcpy(px, ledShadow, nBytes);
}
WiFiClient   espClient;
PubSubClient client(espClient);
WebServer    web(80);
bool         accOK = false;          // controller board accelerometer found (double-tap)
unsigned long roseStartMs = 0, roseUntil = 0;   // wind rose on the ring (double-tap)
unsigned long tapLightUntil = 0;     // backlight lit by a double-tap (other gauges)
WiFiClient   haNet;                  // Home Assistant's MQTT broker (a second connection)
PubSubClient ha(haNet);
String       haBase;                 // <prefix>opengauge/<id>
String haDisc() { return String(cfg.haPrefix) + "homeassistant"; }   // discovery prefix
// Tidy a typed prefix: no leading slash, one trailing slash ("personal/me" -> "personal/me/")
void setHaPrefix(const char* in) {
  String s = in; s.trim();
  while (s.startsWith("/")) s.remove(0, 1);
  while (s.endsWith("//")) s.remove(s.length() - 1);
  if (s.length() && !s.endsWith("/")) s += "/";
  strlcpy(cfg.haPrefix, s.c_str(), sizeof(cfg.haPrefix));
}
unsigned long haLastTry = 0;
int      fwLatest = 0;               // newest version on GitHub (0 = not checked yet)
String   fwNotes, fwBin, fwMsg;
uint32_t fwSize = 0;
bool     fwInstallReq = false;
void haPublishState();
void haConfigure();
const char* haServerName();

String deviceId;            // last 4 hex digits of the chip ID
float currentVal = NAN;     // latest reading (smoothed for pressure / temperature)
float shownVal   = NAN;     // value the pointer was last sent to
bool  coilsOn    = true;
bool  backlightOn = true;
bool  ledsDirty   = true;
unsigned long tintPreviewUntil = 0;   // backlight forced on while the colour sliders move
bool  homed       = false;
unsigned long lastRehomeMs = 0;
bool  rehomeRequested = false;

// Feed check, shown on the settings page
unsigned long lastMsgMs = 0;      // 0 = nothing yet
bool  lastMsgHadValue = false;
unsigned long msgCount = 0;

// ===========================================================================
// HELPERS
// ===========================================================================
bool atMagnet() { return digitalRead(HALL_PIN) == LOW; }   // KY-003 pulls LOW on magnet

void hallPower(bool on) {
  if (on) {
    digitalWrite(HALL_PWR, HIGH);
    pinMode(HALL_PIN, INPUT_PULLUP);
    delay(20);
  } else {
    pinMode(HALL_PIN, INPUT);              // no leak back through the module's pull-up
    digitalWrite(HALL_PWR, LOW);
  }
}

// Network name, the same on every gauge of that type, so it's easy to find:
// opengauge-winddirection, -windspeed, -pressure, -temperature, -rainfall.
// Used for the .local address, the router's device list and the Arduino IDE network port.
// A gauge with no type yet is opengauge-xxxx (xxxx from the chip).
const char* const hostSlugs[G_COUNT] = { "winddirection", "windspeed", "pressure", "temperature", "rainfall" };
String hostNameFor(int type) {
  if (type >= 0 && type < G_COUNT) return String("opengauge-") + hostSlugs[type];
  String h = "opengauge-" + deviceId;
  h.toLowerCase();
  return h;
}

// Optional gauge name -> "kitchen", "back-door": lower case, letters, digits and dashes
String locationSlug(const char* s) {
  String out; bool dash = false;
  for (const char* p = s; *p && out.length() < 20; p++) {
    char c = tolower((unsigned char)*p);
    if (isalnum((unsigned char)c)) { out += c; dash = false; }
    else if (out.length() && !dash) { out += '-'; dash = true; }
  }
  while (out.endsWith("-")) out.remove(out.length() - 1);
  return out;
}

// opengauge-<type>, or opengauge-<type>-<name>. 32 characters at most (the Wi-Fi hostname limit).
String hostName() {
  String h = hostNameFor(cfg.gaugeType);
  if (cfg.gaugeType < 0) return h;
  String l = locationSlug(cfg.location);
  int room = 31 - (int)h.length();
  if (room <= 0) return h;
  if ((int)l.length() > room) l = l.substring(0, room);
  while (l.endsWith("-")) l.remove(l.length() - 1);
  return l.length() ? h + "-" + l : h;
}

String netName;   // the .local name actually in use: hostName(), or with -2, -3... if another gauge has it

float normDeg(float d) { d = fmodf(d, 360.0f); return d < 0 ? d + 360.0f : d; }
float angleDiff(float a, float b) { float d = normDeg(a - b); return d > 180.0f ? d - 360.0f : d; }

float minVal() { return P().val[0]; }
float maxVal() { return P().val[P().nPoints - 1]; }

// Bearing for a value on a partial dial, from the breakpoints (no trims)
float valueToDegRaw(float v) {
  const Profile& p = P();
  v = constrain(v, p.val[0], p.val[p.nPoints - 1]);
  for (int i = 1; i < p.nPoints; i++)
    if (v <= p.val[i]) {
      float f = (v - p.val[i - 1]) / (p.val[i] - p.val[i - 1]);
      return p.deg[i - 1] + f * (p.deg[i] - p.deg[i - 1]);
    }
  return p.deg[p.nPoints - 1];
}

// With the end trims: full at each end, none at the top (that's the home offset's job)
float valueToDeg(float v) {
  if (P().full360) return normDeg(v);
  float d = valueToDegRaw(v);
  if (d < 0) return d + ts.trimLowDeg  * (d / P().deg[0]);
  return d + ts.trimHighDeg * (d / P().deg[P().nPoints - 1]);
}

// Value at a bearing (partial dials; used to pick test points)
float degToValue(float d) {
  const Profile& p = P();
  if (p.full360) return normDeg(d);
  d = constrain(d, p.deg[0], p.deg[p.nPoints - 1]);
  for (int i = 1; i < p.nPoints; i++)
    if (d <= p.deg[i]) {
      float f = (d - p.deg[i - 1]) / (p.deg[i] - p.deg[i - 1]);
      return p.val[i - 1] + f * (p.val[i] - p.val[i - 1]);
    }
  return p.val[p.nPoints - 1];
}

float topValue() { return degToValue(0); }

long valueToSteps(float v) {
  if (!P().full360) return lround(valueToDeg(v) * stepsPerDegree);    // 0 = 12 o'clock
  // Whole circle: shortest way round from where we are
  long target = lround(normDeg(v) * stepsPerDegree);
  long cur    = stepper.currentPosition();
  long curMod = ((cur % stepsPerRevolution) + stepsPerRevolution) % stepsPerRevolution;
  long delta  = target - curMod;
  if (delta >  stepsPerRevolution / 2) delta -= stepsPerRevolution;
  if (delta < -stepsPerRevolution / 2) delta += stepsPerRevolution;
  return cur + delta;
}

void applyHomeOffset() {
  stepper.setCurrentPosition(-lround(ts.homeOffsetDeg * stepsPerDegree));
}

// Moves always finish travelling clockwise (takes up gear backlash)
long finalTarget = 0;
bool finalPending = false;

void moveToSteps(long target) {
  if (target < stepper.currentPosition()) {
    stepper.moveTo(target - lround(ts.backlashDeg * stepsPerDegree));
    finalTarget = target;
    finalPending = true;
  } else {
    stepper.moveTo(target);
    finalPending = false;
  }
}

bool continueMove() {
  if (!finalPending) return false;
  finalPending = false;
  stepper.moveTo(finalTarget);
  return true;
}

void runToPosition(long pos) {
  moveToSteps(pos);
  do {
    while (stepper.distanceToGo() != 0) stepper.run();
  } while (continueMove());
}

void powerCoils() {
  if (!coilsOn) { stepper.enableOutputs(); coilsOn = true; }
}

// ===========================================================================
// TREND (pressure, temperature): 3-hour tendency, worked out on the board
// ===========================================================================
const unsigned long slotMs = 10UL * 60UL * 1000UL;   // one average per 10 min
const int SLOTS = 18;                                // = 3 hours
float history[SLOTS];
int   histCount = 0, histHead = 0;
float slotSum = 0;  uint16_t slotN = 0;
unsigned long slotStartMs = 0;
enum Trend { TREND_STEADY, TREND_RISING, TREND_FALLING };
Trend trend = TREND_STEADY;
bool  trendFast = false;
float trendChange3h = 0;
const int minHistoryMins = 60;

void saveHistory() {
  time_t now = time(nullptr);
  if (now < 1700000000) return;
  prefs.begin("trend", false);
  prefs.putInt("type", cfg.gaugeType);
  prefs.putBytes("hist", history, sizeof(history));
  prefs.putInt("count", histCount);
  prefs.putInt("head", histHead);
  prefs.putULong("ts", (uint32_t)now);
  prefs.end();
}

void loadHistory() {
  time_t now = time(nullptr);
  prefs.begin("trend", true);
  bool ok = prefs.isKey("ts") && getI("type", -1) == cfg.gaugeType;
  uint32_t t = ok ? prefs.getULong("ts", 0) : 0;
  if (ok && now > 1700000000 && t && now - t < 20 * 60) {   // rebooted within 20 minutes
    prefs.getBytes("hist", history, sizeof(history));
    histCount = prefs.getInt("count", 0);
    histHead  = prefs.getInt("head", 0);
    Serial.printf("Restored %d trend samples (%d min).\n", histCount, histCount * 10);
  } else {
    Serial.println("Building the trend history from scratch.");
  }
  prefs.end();
}

void computeTrend() {
  const Profile& p = P();
  Trend old = trend; bool oldFast = trendFast;
  int spanMins = histCount * 10;
  if (isnan(currentVal) || spanMins < minHistoryMins) {
    trend = TREND_STEADY; trendFast = false;
  } else {
    float oldest = history[(histHead - histCount + SLOTS) % SLOTS];
    trendChange3h = (currentVal - oldest) * (180.0f / spanMins);
    float mag = fabsf(trendChange3h);
    if (trend == TREND_STEADY) {
      if (mag >= p.trendOn) trend = trendChange3h > 0 ? TREND_RISING : TREND_FALLING;
    } else {
      if (mag < p.trendOff) trend = TREND_STEADY;
      else trend = trendChange3h > 0 ? TREND_RISING : TREND_FALLING;
    }
    trendFast = (trend != TREND_STEADY) && mag >= p.trendFast;
  }
  if (trend != old || trendFast != oldFast) {
    ledsDirty = true;
    Serial.printf("Trend: %s%s (%.2f %s / 3 h)\n",
                  trend == TREND_RISING ? "RISING" : trend == TREND_FALLING ? "FALLING" : "STEADY",
                  trendFast ? " fast" : "", trendChange3h, p.unit);
  }
}

void updateHistorySlot() {
  if (millis() - slotStartMs < slotMs) return;
  slotStartMs += slotMs;
  float slotVal = slotN > 0 ? slotSum / slotN : NAN;
  if (slotN == 0 && cfg.source == SRC_OPENMETEO) slotVal = currentVal;   // updates are 15 min apart
  if (!isnan(slotVal)) {
    history[histHead] = slotVal;
    histHead = (histHead + 1) % SLOTS;
    if (histCount < SLOTS) histCount++;
    saveHistory();
  }
  slotSum = 0; slotN = 0;
  computeTrend();
}

// ===========================================================================
// DAY'S MAXIMUM (wind speed): LED beside today's highest gust
// ===========================================================================
float dayMax = NAN;
long  maxDay = -1;

long todayKey() {
  struct tm t;
  if (!getLocalTime(&t, 10)) return -1;
  return (t.tm_year + 1900) * 10000L + (t.tm_mon + 1) * 100L + t.tm_mday;
}

void checkNewDay() {
  long d = todayKey();
  if (d > 0 && d != maxDay) {
    maxDay = d; dayMax = NAN;
    prefs.begin("daymax", false);
    prefs.putLong("day", maxDay);
    prefs.putFloat("max", NAN);
    prefs.end();
    ledsDirty = true;
  }
}

int valueToLed(float v);

void updateDayMax(float v) {
  checkNewDay();
  if (maxDay < 0) return;
  if (isnan(dayMax) || v > dayMax) {
    if (isnan(dayMax) || valueToLed(v) != valueToLed(dayMax)) ledsDirty = true;
    dayMax = v;
    prefs.begin("daymax", false);
    prefs.putFloat("max", dayMax);
    prefs.end();
  }
}

void loadDayMax() {
  long d = todayKey();
  prefs.begin("daymax", true);
  if (d > 0 && prefs.isKey("day") && prefs.getLong("day", -1) == d) {
    maxDay = d;
    dayMax = prefs.getFloat("max", NAN);
  }
  prefs.end();
}

// ===========================================================================
// LEDS
// ===========================================================================
int markerLed = -1;                 // follows the pointer in the wind speed self-test
unsigned long markerUntil = 0;      // marker shown for a while by the settings page
unsigned long showWordsUntil = 0;   // light both RISING and FALLING LEDs to check them

// LED numbers from text like "79, 80, 82" (anything that isn't a digit separates them)
int parseLeds(const char* text, int* out, int maxN) {
  int n = 0;
  const char* c = text;
  while (*c && n < maxN) {
    if (isdigit(*c)) {
      int v = atoi(c);
      if (v >= 0 && v < NUM_LEDS) out[n++] = v;
      while (isdigit(*c)) c++;
    } else c++;
  }
  return n;
}
int finderLed = -1;                 // LED finder on the settings page
float led0Aim = NAN;                // v18 "Find LED 0": where the pointer is aimed (deg clockwise from 12)
unsigned long finderUntil = 0;

int valueToLed(float v) {
  float bearing = valueToDeg(v);
  float d = fmodf((bearing - ts.led0Bearing) * ledDirection, 360.0f);
  if (d < 0) d += 360.0f;
  int i = lround(d / degPerLed);
  int perTurn = lround(360.0f / degPerLed);
  return i >= perTurn ? i - perTurn : i;
}

void setRGB(int i, const uint8_t rgb[3], float k) {
  if (i < 0 || i >= NUM_LEDS) return;
  strip.setPixelColor(i, strip.Color(rgb[0] * k, rgb[1] * k, rgb[2] * k));
}

// Is LED i inside the lit section of the backlight? (wraps past LED 0)
bool inBand(int i) {
  if (cfg.bandWidth >= NUM_LEDS) return true;
  int start = cfg.bandCentre - (cfg.bandWidth - 1) / 2;
  int off = ((i - start) % NUM_LEDS + NUM_LEDS) % NUM_LEDS;
  return off < cfg.bandWidth;
}

// Where the pointer is right now (also mid-move): degrees clockwise from 12 o'clock
float pointerBearing() { return normDeg(stepper.currentPosition() / stepsPerDegree); }
float ledBearing(int i) { return normDeg(ts.led0Bearing + ledDirection * i * degPerLed); }

// How brightly LED i is lit as backlight: 0..1. Following the pointer, the section is
// centred on it and the two end LEDs fade in and out, so it glides rather than jumps.
float bandLevel(int i) {
  if (cfg.bandWidth >= NUM_LEDS) return 1.0f;
  if (!cfg.bandFollow) return inBand(i) ? 1.0f : 0.0f;
  float half = cfg.bandWidth * degPerLed / 2.0f;
  float dist = fabsf(angleDiff(ledBearing(i), pointerBearing()));
  return constrain((half + degPerLed / 2.0f - dist) / degPerLed, 0.0f, 1.0f);
}

// ===========================================================================
// WIND ROSE (v14) — double-tap the wind direction gauge
// ===========================================================================
// One sample a minute of where the wind is coming from, for the last 6 hours (kept in memory,
// so it starts again after a restart). Shown on the LEDs beside each direction on the dial:
// the more of the time the wind came from there, the brighter and whiter the LED.
const int     ROSE_SLOTS = 360;            // 6 hours of 1-minute samples
const unsigned long ROSE_SHOW_MS = 10000;
uint8_t roseHist[ROSE_SLOTS];              // direction, 0..255 for 0..360°
int     roseN = 0, roseHead = 0;

void roseSample() {
  static unsigned long last = 0;
  if (cfg.gaugeType != G_WINDDIR || millis() - last < 60000) return;
  last = millis();
  if (isnan(currentVal) || !lastMsgMs || millis() - lastMsgMs > 15UL * 60UL * 1000UL) return;   // stale feed
  roseHist[roseHead] = (uint8_t)(lroundf(normDeg(currentVal) * 256.0f / 360.0f) & 0xFF);
  roseHead = (roseHead + 1) % ROSE_SLOTS;
  if (roseN < ROSE_SLOTS) roseN++;
}

bool roseShowing() { return roseUntil && (long)(millis() - roseUntil) < 0; }

void startRose() {
  roseStartMs = millis(); roseUntil = millis() + ROSE_SHOW_MS; ledsDirty = true;
  Serial.printf("Wind rose: %d min of history\n", roseN);
}

void drawRose() {
  float w[NUM_LEDS];
  for (int i = 0; i < NUM_LEDS; i++) w[i] = 0;
  const int perTurn = lround(360.0f / degPerLed);
  const float spread[3] = {1.0f, 0.5f, 0.15f};          // soften each sample over its neighbours
  for (int k = 0; k < roseN; k++) {
    int c = valueToLed(roseHist[k] * 360.0f / 256.0f);
    for (int o = -2; o <= 2; o++) {
      int i = ((c + o) % perTurn + perTurn) % perTurn;
      if (i < NUM_LEDS) w[i] += spread[abs(o)];
    }
  }
  float wMax = 0;
  for (int i = 0; i < NUM_LEDS; i++) wMax = max(wMax, w[i]);
  // Fade in over half a second, out over the last second
  unsigned long t = millis() - roseStartMs, left = roseUntil - millis();
  float fade = min(1.0f, t / 500.0f) * min(1.0f, left / 1000.0f);
  float bright = max(cfg.brightness, 120) / 255.0f * fade;
  for (int i = 0; i < NUM_LEDS; i++) {
    if (wMax <= 0 || w[i] <= 0) { strip.setPixelColor(i, 0); continue; }
    float k = powf(w[i] / wMax, 0.6f);                  // lift the faint directions a little
    uint8_t rgb[3] = { (uint8_t)(255 * k), (uint8_t)(90 + 165 * k), 255 };   // blue -> white
    setRGB(i, rgb, bright * (0.15f + 0.85f * k));
  }
  if (roseN == 0) {                                      // no history yet: just the backlight
    const uint8_t back[3] = {(uint8_t)cfg.tint[0], (uint8_t)cfg.tint[1], (uint8_t)cfg.tint[2]};
    for (int i = 0; i < NUM_LEDS; i++) setRGB(i, back, bright * bandLevel(i));
  }
  showLimited();
}

void updateLeds() {
  if (roseShowing()) { drawRose(); return; }
  const Profile& p = P();
  const bool previewing = tintPreviewUntil && (long)(millis() - tintPreviewUntil) < 0;
  const bool tapLit = tapLightUntil && (long)(millis() - tapLightUntil) < 0;
  const float backK = (backlightOn || previewing || tapLit) ? constrain(cfg.brightness, 0, 255) / 255.0f : 0.0f;
  const uint8_t backRGB[3] = {(uint8_t)cfg.tint[0], (uint8_t)cfg.tint[1], (uint8_t)cfg.tint[2]};
  for (int i = 0; i < NUM_LEDS; i++) setRGB(i, backRGB, backK * bandLevel(i));

  bool showWords = showWordsUntil && (long)(millis() - showWordsUntil) < 0;
  if (p.extra == EX_TREND && (trend != TREND_STEADY || showWords)) {
    int rise[16], fall[16];
    int nRise = parseLeds(ts.risingLeds, rise, 16), nFall = parseLeds(ts.fallingLeds, fall, 16);
    float level = HIGHLIGHT_BRIGHT;
    if (trendFast) {
      float wave = 0.5f + 0.5f * sinf(millis() / 1000.0f * TWO_PI / pulsePeriodS);
      level = TREND_FADE_MIN + (HIGHLIGHT_BRIGHT - TREND_FADE_MIN) * wave;
    }
    if (showWords) { level = HIGHLIGHT_BRIGHT; }
    if (trend == TREND_RISING  || showWords) for (int i = 0; i < nRise; i++) setRGB(rise[i], p.risingRGB,  level / 255.0f);
    if (trend == TREND_FALLING || showWords) for (int i = 0; i < nFall; i++) setRGB(fall[i], p.fallingRGB, level / 255.0f);
  }
  const uint8_t red[3] = {255, 0, 0};
  int m = markerLed >= 0 ? markerLed : (p.extra == EX_DAYMAX && !isnan(dayMax) ? valueToLed(dayMax) : -1);
  if (m >= 0) setRGB(m, red, HIGHLIGHT_BRIGHT / 255.0f);
  if (!homed) strip.setPixelColor(WARN_LED, strip.Color(60, 0, 0));
  if (finderLed >= 0) setRGB(finderLed, red, 1.0f);
  showLimited();
}

void showStatus(uint8_t r, uint8_t g, uint8_t b) { strip.clear(); strip.fill(strip.Color(r, g, b), 0, NUM_LEDS); showLimited(); }
#define STATUS_STARTED   showStatus(80, 0, 0)
#define STATUS_SETUP     showStatus(0, 70, 70)
#define STATUS_WIFI      showStatus(0, 0, 80)
#define STATUS_HOMING    showStatus(80, 60, 0)
#define STATUS_SELFTEST  showStatus(60, 0, 80)

void flashRed(int times) {
  for (int i = 0; i < times; i++) { showStatus(120, 0, 0); delay(250); showStatus(0, 0, 0); delay(250); }
}

// ===========================================================================
// HOMING — never hangs: gives up after two turns
// ===========================================================================
// v17: an edge that flickers is never taken for the magnet. Starting on the magnet, the pointer
// steps off it and rolls 30 degrees clear before looking again; the magnet then has to read
// for MAGNET_STEPS steps in a row.
const int  MAGNET_STEPS   = 4;
const long CLEAR_STEPS    = 4096L * 30 / 360;          // 30 degrees (nominal 4096 steps a turn)
const long MIN_STEPS_REV  = 3500, MAX_STEPS_REV = 4700; // a believable measured turn

bool stepToMagnet(long maxSteps) {
  long limit = stepper.currentPosition() + maxSteps;
  if (atMagnet()) {
    while (atMagnet() && stepper.currentPosition() < limit) stepper.runSpeed();   // step off
    long clearTo = stepper.currentPosition() + CLEAR_STEPS;
    while (stepper.currentPosition() < clearTo && stepper.currentPosition() < limit) stepper.runSpeed();
  }
  int seen = 0;                                                                   // roll on
  while (stepper.currentPosition() < limit) {
    if (stepper.runSpeed()) {
      seen = atMagnet() ? seen + 1 : 0;
      if (seen >= MAGNET_STEPS) return true;
    }
  }
  return false;
}

bool seekMagnetAndZero() {
  hallPower(true);
  powerCoils();
  stepper.setMaxSpeed(homingSpeed);
  stepper.setSpeed(homingSpeed);
  Serial.printf("Homing... hall sensor reads %s\n", atMagnet() ? "MAGNET" : "no magnet");
  bool ok = stepToMagnet(2L * max(stepsPerRevolution, (long)MAX_STEPS_REV));   // always two real turns
  applyHomeOffset();
  if (!ok) Serial.println("Homing FAILED: magnet not found in 2 turns (flip the magnet? check the KY-003 wiring)");
  return ok;
}

void calibrateStepsPerRevolution() {
  stepper.setCurrentPosition(0);
  stepper.setSpeed(homingSpeed);
  bool ok = stepToMagnet(2L * MAX_STEPS_REV);
  long measured = labs(stepper.currentPosition());
  if (ok && measured >= MIN_STEPS_REV && measured <= MAX_STEPS_REV) {
    stepsPerRevolution = measured;
    stepsPerDegree = stepsPerRevolution / 360.0;
  } else {
    Serial.printf("Calibration looked wrong (%ld steps); keeping %ld.\n", measured, stepsPerRevolution);
  }
  applyHomeOffset();
  Serial.printf("Steps/rev: %ld  steps/deg: %.4f\n", stepsPerRevolution, stepsPerDegree);
}

void homeGauge(bool calibrate, bool retry) {
  bool ok = seekMagnetAndZero();
  if (!ok && retry) { flashRed(3); Serial.println("Retrying homing..."); ok = seekMagnetAndZero(); }
  if (ok && calibrate) { delay(1000); calibrateStepsPerRevolution(); }
  hallPower(false);
  if (!ok) {
    flashRed(3);
    stepper.setCurrentPosition(0);         // best guess: treat here as 12 o'clock
    Serial.println("Carrying on without homing; will retry in an hour.");
  }
  homed = ok;
  stepper.setMaxSpeed(runSpeed);
  stepper.setAcceleration(runAccel);
  runToPosition(0);                        // park at 12 o'clock
}

void rehome() {
  Serial.println("Re-homing...");
  homeGauge(false, false);
  shownVal = NAN;
  ledsDirty = true;
}

// ===========================================================================
// READING THE FEED
// ===========================================================================
float readNumber(JsonVariant v) {
  if (v.is<const char*>()) return atof(v.as<const char*>());
  if (v.is<float>() || v.is<long>()) return v.as<float>();
  return NAN;
}

// Convert to the gauge's own units (mm, °C, mph, hPa, degrees)
float toGaugeUnits(float v, const char* u) {
  if (!strcmp(u, "cm"))   return v * 10.0f;
  if (!strcmp(u, "in"))   return v * 25.4f;
  if (!strcmp(u, "F"))    return (v - 32.0f) * 5.0f / 9.0f;
  if (!strcmp(u, "kph"))  return v * 0.621371f;
  if (!strcmp(u, "mps"))  return v * 2.236936f;
  if (!strcmp(u, "knot")) return v * 1.150779f;
  if (!strcmp(u, "inHg")) return v * 33.8639f;
  return v;
}

bool endsWith(const char* s, const char* suffix) {
  size_t ls = strlen(s), lf = strlen(suffix);
  return ls >= lf && strcmp(s + ls - lf, suffix) == 0;
}

float extractValue(const char* topic, byte* payload, unsigned int length) {
  const Profile& p = P();
  unsigned int i = 0;
  while (i < length && isspace(payload[i])) i++;
  if (i >= length) return NAN;
  float v = NAN;

  if (payload[i] != '{') {                                 // plain number
    char buf[24]; unsigned int n = min(length - i, (unsigned int)sizeof(buf) - 1);
    memcpy(buf, payload + i, n); buf[n] = 0;
    if (!isdigit(buf[0]) && buf[0] != '-' && buf[0] != '.') return NAN;   // "None", "null"
    const char* u = p.plainUnits;
    for (int s = 0; s < p.nSuffixes; s++)
      if (endsWith(topic, p.suffixes[s])) u = p.suffixes[s] + 1;
    v = toGaugeUnits(atof(buf), u);
  } else {                                                 // weeWX JSON loop packet
    JsonDocument doc;
    if (deserializeJson(doc, (const char*)payload, length)) return NAN;
    for (int k = 0; k < p.nKeys && isnan(v); k++) {
      JsonVariant jv = doc[p.keys[k].key];
      if (jv.isNull()) continue;                           // e.g. calm: no wind direction
      float raw = readNumber(jv);
      if (isnan(raw)) continue;
      v = toGaugeUnits(raw, p.keys[k].unit ? p.keys[k].unit : ts.units);
    }
  }
  if (cfg.gaugeType == G_PRESSURE && !isnan(v) && v < 40) v *= 33.8639f;   // inHg spotted
  return v;
}

// A new reading, from the station or from Open-Meteo
void handleReading(float v) {
  const Profile& p = P();
  lastMsgMs = millis(); msgCount++;
  lastMsgHadValue = !isnan(v) && v >= p.minValid && v <= p.maxValid;
  if (!lastMsgHadValue) return;
  if (p.full360) v = normDeg(v);

  bool smooth = p.smoothing < 1.0f && cfg.source == SRC_MQTT;    // model data is smooth already
  currentVal = (isnan(currentVal) || !smooth) ? v : currentVal + p.smoothing * (v - currentVal);
  if (p.extra == EX_TREND)  { slotSum += v; slotN++; computeTrend(); }
  if (p.extra == EX_DAYMAX) updateDayMax(v);

  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 60000) {
    lastPrint = millis();
    Serial.printf("%s %.1f %s\n", p.title, currentVal, p.unit);
  }
}

unsigned long mqttLastTry = 0;
unsigned long mqttQuietSince = 0;       // last message (or connection): spots a feed that's gone silent
const unsigned long mqttQuietMs = 15UL * 60UL * 1000UL;
volatile bool netChanged = false;       // Wi-Fi dropped or rejoined: the old MQTT connection is dead

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  mqttQuietSince = millis();
  handleReading(extractValue(topic, payload, length));
}

void connectMqtt() {
  client.disconnect();
  client.setServer(cfg.mqttServer, cfg.mqttPort);
  mqttLastTry = 0;                      // try straight away
}

void serviceMqtt() {
  if (cfg.source != SRC_MQTT) { if (client.connected()) client.disconnect(); return; }
  if (WiFi.status() != WL_CONNECTED) return;
  if (netChanged) {                     // after a Wi-Fi drop the old connection can look alive but never deliver
    netChanged = false;
    if (client.connected()) { Serial.println("Network changed: reconnecting to MQTT"); client.disconnect(); }
    mqttLastTry = 0;
  }
  if (client.connected() && millis() - mqttQuietSince > mqttQuietMs) {
    Serial.println("No MQTT messages for 15 minutes: reconnecting");
    client.disconnect();
    mqttLastTry = 0;
  }
  if (!client.connected()) {
    if (mqttLastTry && millis() - mqttLastTry < 5000) return;   // retry every 5 s
    mqttLastTry = millis();
    String id = "OpenGauge-" + String(P().name) + "-" + deviceId;
    Serial.print("Connecting to MQTT... ");
    bool ok = strlen(cfg.mqttUser) ? client.connect(id.c_str(), cfg.mqttUser, cfg.mqttPass)
                                   : client.connect(id.c_str());
    if (ok) { Serial.printf("connected, topic %s\n", ts.topic); client.subscribe(ts.topic); mqttQuietSince = millis(); }
    else    Serial.printf("failed rc=%d\n", client.state());
    return;
  }
  client.loop();
}

// ===========================================================================
// OPEN-METEO — modelled data for the gauge's location, for anyone without a station
// ===========================================================================
// Free for non-commercial use, no key, up to 10,000 calls a day: a gauge makes about 100.
// The values come from weather models in 15-minute steps, not from measurements.
// Weather data by Open-Meteo.com, CC BY 4.0.
const unsigned long omIntervalMs = 15UL * 60UL * 1000UL;        // the models' 15-minute steps
const unsigned long omBackoffMaxMs = 60UL * 60UL * 1000UL;
const char* const omVars[G_COUNT] = { "wind_direction_10m", "wind_gusts_10m", "pressure_msl",
                                      "temperature_2m", "precipitation" };
WiFiClient    omClient;
unsigned long omNextMs = 0;          // when to ask next
unsigned long omBackoffMs = 0;       // grows after failures
int           omLastCode = 0;
String        omError = "";

bool locationSet() { return cfg.latitude != 0.0f || cfg.longitude != 0.0f; }
unsigned long omJitterMs() { return (unsigned long)random(60000); }   // gauges don't all ask at once

bool fetchOpenMeteo() {
  const char* var = omVars[cfg.gaugeType];
  const char* host = "api.open-meteo.com";
  char path[224];
  if (cfg.gaugeType == G_RAIN)       // today's hours, to add up the rain so far
    snprintf(path, sizeof(path), "/v1/forecast?latitude=%.4f&longitude=%.4f"
             "&current=precipitation&hourly=precipitation&forecast_days=1&timezone=auto",
             cfg.latitude, cfg.longitude);
  else
    snprintf(path, sizeof(path), "/v1/forecast?latitude=%.4f&longitude=%.4f"
             "&current=%s&wind_speed_unit=mph&timezone=auto", cfg.latitude, cfg.longitude, var);

  // A plain HTTP/1.0 GET (no chunked replies), read until the server closes.
  // Done by hand: the HTTPClient library costs more flash than the whole feature.
  omClient.stop();
  if (!omClient.connect(host, 80, 5000)) { omLastCode = -1; omError = "no connection to Open-Meteo"; return false; }
  omClient.printf("GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: OpenGauges\r\nConnection: close\r\n\r\n", path, host);
  String resp;
  resp.reserve(3072);
  const unsigned long until = millis() + 8000;
  while ((omClient.connected() || omClient.available()) && (long)(millis() - until) < 0) {
    if (omClient.available()) resp += (char)omClient.read();
    else delay(5);
  }
  omClient.stop();
  omLastCode = resp.startsWith("HTTP/") ? resp.substring(resp.indexOf(' ') + 1).toInt() : -2;
  if (omLastCode != 200) {
    if (omLastCode == 429)    omError = "asked too often, waiting";
    else if (omLastCode > 0)  omError = "HTTP " + String(omLastCode);
    else                      omError = resp.length() ? "garbled answer" : "no answer from Open-Meteo";
    return false;
  }
  int bodyAt = resp.indexOf("\r\n\r\n");
  JsonDocument doc;
  if (bodyAt < 0 || deserializeJson(doc, resp.c_str() + bodyAt + 4)) { omError = "unreadable answer"; return false; }
  JsonVariant cur = doc["current"];
  const char* curTime = cur["time"] | "";
  float v;
  if (cfg.gaugeType == G_RAIN) {
    // Each hourly value is the rain in the hour before its time: add 01:00 ... now,
    // plus the current 15 minutes if we're part-way through an hour
    JsonArray times = doc["hourly"]["time"].as<JsonArray>();
    JsonArray rain  = doc["hourly"]["precipitation"].as<JsonArray>();
    if (times.isNull() || rain.isNull() || strlen(curTime) < 16) { omError = "no rainfall in the answer"; return false; }
    v = 0;
    for (size_t i = 0; i < times.size() && i < rain.size(); i++) {
      const char* t = times[i] | "";
      if (strlen(t) < 16 || !strcmp(t + 11, "00:00") || strcmp(t, curTime) > 0) continue;
      JsonVariant r = rain[i];
      float mm = readNumber(r);
      if (!isnan(mm)) v += mm;
    }
    if (strcmp(curTime + 14, "00")) {
      JsonVariant r = cur["precipitation"];
      float mm = readNumber(r);
      if (!isnan(mm)) v += mm;
    }
  } else {
    JsonVariant r = cur[var];
    v = readNumber(r);
  }
  if (isnan(v)) { omError = "no reading in the answer"; return false; }
  Serial.printf("Open-Meteo %s: %.1f %s\n", curTime, v, P().unit);
  handleReading(v);
  return true;
}

void serviceOpenMeteo() {
  if (cfg.source != SRC_OPENMETEO || cfg.gaugeType < 0 || WiFi.status() != WL_CONNECTED) return;
  if (!locationSet()) { omError = "set the gauge's location first"; return; }
  if ((long)(millis() - omNextMs) < 0) return;
  if (fetchOpenMeteo()) {
    omError = ""; omBackoffMs = 0;
    omNextMs = millis() + omIntervalMs + omJitterMs();
  } else {
    omBackoffMs = omBackoffMs ? omBackoffMs * 2 : 2UL * 60UL * 1000UL;
    if (omLastCode == 429 && omBackoffMs < 30UL * 60UL * 1000UL) omBackoffMs = 30UL * 60UL * 1000UL;
    if (omBackoffMs > omBackoffMaxMs) omBackoffMs = omBackoffMaxMs;
    omNextMs = millis() + omBackoffMs + omJitterMs();
    Serial.printf("Open-Meteo: %s. Next try in %lu min\n", omError.c_str(), omBackoffMs / 60000);
  }
}

void askOpenMeteoSoon() { omNextMs = millis() + 1000; omBackoffMs = 0; }

// ===========================================================================
// WI-FI WATCHDOG — the ESP32 doesn't always rejoin by itself (e.g. after a router restart)
// ===========================================================================
const unsigned long wifiRetryMs   = 30UL * 1000UL;          // ask to rejoin every 30 s
const unsigned long wifiRestartMs = 10UL * 60UL * 1000UL;   // still nothing after 10 min: restart

void serviceWiFi() {
  static unsigned long downSince = 0, lastKick = 0;
  if (WiFi.status() == WL_CONNECTED) {
    if (downSince) {
      Serial.printf("Wi-Fi back after %lu s, IP %s\n", (millis() - downSince) / 1000, WiFi.localIP().toString().c_str());
      downSince = 0;
      netChanged = true;
      if (cfg.source == SRC_OPENMETEO) askOpenMeteoSoon();
    }
    return;
  }
  if (!downSince) {
    downSince = millis() | 1; lastKick = millis();
    netChanged = true;
    Serial.println("Wi-Fi lost: reconnecting");
    return;
  }
  if (millis() - downSince > wifiRestartMs) {
    Serial.println("No Wi-Fi for 10 minutes: restarting");
    delay(200);
    ESP.restart();
  }
  if (millis() - lastKick > wifiRetryMs) {
    lastKick = millis();
    Serial.println("Still no Wi-Fi: trying again");
    WiFi.disconnect();
    WiFi.begin();
  }
}

// ===========================================================================
// SETUP PAGE (first start, or BOOT held at power-up)
// ===========================================================================
String apName() {
  return cfg.gaugeType >= 0 ? "OpenGauge-" + String(P().name) + "-" + deviceId : "OpenGauge-" + deviceId;
}

String unitOptions(int t, const char* selected) {
  String out, list = profiles[t].unitChoices;
  int start = 0;
  while (start < (int)list.length()) {
    int comma = list.indexOf(',', start); if (comma < 0) comma = list.length();
    String item = list.substring(start, comma);
    int colon = item.indexOf(':');
    String v = item.substring(0, colon), l = item.substring(colon + 1);
    out += "<option value='" + v + "'" + (v == selected ? " selected" : "") + ">" + l + "</option>";
    start = comma + 1;
  }
  return out;
}

bool runSetupPortal(unsigned long timeoutS, bool onlyIfNoWiFi, bool showWiFiPassword) {
  WiFiManager wm;                          // fresh each time, so parameters never pile up
  wm.setHostname(hostName().c_str());
  (void)showWiFiPassword;
  wm.setShowPassword(false);               // v10: the saved Wi-Fi password is never shown
  // Each type's own topic and units, so changing the type fills in the right ones
  TypeSettings all[G_COUNT];
  for (int t = 0; t < G_COUNT; t++) loadTypeSettings(t, all[t]);
  int curType = cfg.gaugeType;

  String typeHtml = "<h3>Gauge</h3><label for='gtype'>Which gauge is this?</label><select name='gtype' id='gtype'>";
  if (curType < 0) typeHtml += "<option value='-1' selected>— choose —</option>";
  for (int t = 0; t < G_COUNT; t++)
    typeHtml += "<option value='" + String(t) + "'" + (t == curType ? " selected" : "") + ">" + profiles[t].title + "</option>";
  typeHtml += "</select>";
  typeHtml += "<p><small>Once saved, this gauge's settings page is at <b id='addr'>http://" + hostName() +
              ".local</b>. Note it down.</small></p>";

  int ut = curType < 0 ? G_RAIN : curType;
  String unitsHtml = "<label for='units'>Units of a key with no units in its name</label><select name='units' id='units'>" +
                     unitOptions(ut, all[ut].units) + "</select>";

  String js = "<script>var T=[";
  for (int t = 0; t < G_COUNT; t++) {
    String tp = all[t].topic; tp.replace("\\", "\\\\"); tp.replace("\"", "\\\"");
    String uo = unitOptions(t, all[t].units); uo.replace("\"", "\\\"");
    js += String(t ? "," : "") + "{t:\"" + tp + "\",u:\"" + uo + "\"}";
  }
  js += "],H=[";
  for (int t = 0; t < G_COUNT; t++) js += String(t ? "," : "") + "\"" + hostNameFor(t) + "\"";
  js += "];var G=document.getElementById('gtype'),L=document.getElementById('loc');"
        "function A(){var h=H[G.value];if(!h)return;"
        "var l=L.value.toLowerCase().replace(/[^a-z0-9]+/g,'-').replace(/^-+/,'').substring(0,20).replace(/-+$/,'');"
        "l=l.substring(0,Math.max(0,31-h.length)).replace(/-+$/,'');"
        "document.getElementById('addr').textContent='http://'+h+(l?'-'+l:'')+'.local';}"
        "G.onchange=function(){var d=T[this.value];if(!d)return;"
        "document.getElementById('topic').value=d.t;document.getElementById('units').innerHTML=d.u;A();};"
        "L.oninput=A;A();</script>";

  char portBuf[8], latBuf[16], lonBuf[16];
  snprintf(portBuf, sizeof(portBuf), "%d", cfg.mqttPort);
  snprintf(latBuf, sizeof(latBuf), "%.4f", cfg.latitude);
  snprintf(lonBuf, sizeof(lonBuf), "%.4f", cfg.longitude);

  WiFiManagerParameter pType(typeHtml.c_str());
  WiFiManagerParameter pName("loc", "Name for this gauge (optional, e.g. kitchen). Only needed with two of the same gauge on one Wi-Fi",
                             cfg.location, sizeof(cfg.location) - 1);
  String srcHtml = String("<h3>Weather data</h3><label for='src'>Where does the gauge get its readings?</label>"
                   "<select name='src' id='src'><option value='0'") + (cfg.source == SRC_MQTT ? " selected" : "") +
                   ">A weather station (MQTT)</option><option value='1'" + (cfg.source == SRC_OPENMETEO ? " selected" : "") +
                   ">No station: Open-Meteo</option></select><p><small><b>Open-Meteo</b> gives modelled data for the "
                   "location below, not measurements, updated every 15 minutes. Free, no account. The MQTT settings "
                   "are then ignored.</small></p>";
  WiFiManagerParameter pSrc(srcHtml.c_str());
  WiFiManagerParameter hFeed("<h3>Weather station (MQTT)</h3><p><small>Filled in with a live demo station, "
                             "so the gauge works straight away. Change it to your own feed.</small></p>");
  WiFiManagerParameter pServer("server", "MQTT server", cfg.mqttServer, sizeof(cfg.mqttServer) - 1);
  WiFiManagerParameter pPort("port", "Port", portBuf, 6, "type='number'");
  WiFiManagerParameter pUser("user", "Username (blank if none)", cfg.mqttUser, sizeof(cfg.mqttUser) - 1);
  WiFiManagerParameter pPass("pass", "Password (blank = keep the saved one, - = remove)", "", sizeof(cfg.mqttPass) - 1, "type='password' autocomplete='new-password'");
  WiFiManagerParameter pTopic("topic", "Topic", all[ut].topic, sizeof(ts.topic) - 1);
  WiFiManagerParameter pUnits(unitsHtml.c_str());
  WiFiManagerParameter pJs(js.c_str());
  WiFiManagerParameter hLoc("<h3>Location</h3><p><small>For Open-Meteo, and for switching the backlight on at dusk. Decimal degrees, "
                            "west negative (London 51.51, -0.13). In Google Maps, long-press a spot to see them. "
                            "Backlight mode and pointer tuning are on the settings page once the gauge is running.</small></p>");
  WiFiManagerParameter pLat("lat", "Latitude", latBuf, 12, "type='number' step='any'");
  WiFiManagerParameter pLon("lon", "Longitude", lonBuf, 12, "type='number' step='any'");
  WiFiManagerParameter pOta("ota", "Gauge password: settings page (user name gauge) and wireless uploads. Blank = keep the saved one (none if not set), - = remove", "", sizeof(cfg.otaPass) - 1,
                            "type='password' autocomplete='new-password'");

  WiFiManagerParameter* params[] = { &pType, &pName, &pSrc, &hFeed, &pServer, &pPort, &pUser, &pPass, &pTopic, &pUnits, &pJs,
                                     &hLoc, &pLat, &pLon, &pOta };
  for (auto* p : params) wm.addParameter(p);

  wm.setSaveParamsCallback([&]() {
    if (wm.server->hasArg("gtype")) {
      int t = wm.server->arg("gtype").toInt();
      if (t >= 0 && t < G_COUNT) cfg.gaugeType = t;
    }
    if (wm.server->hasArg("src")) cfg.source = wm.server->arg("src").toInt() == SRC_OPENMETEO ? SRC_OPENMETEO : SRC_MQTT;
    strlcpy(cfg.mqttServer, pServer.getValue(), sizeof(cfg.mqttServer));
    cfg.mqttPort = atoi(pPort.getValue()); if (cfg.mqttPort <= 0) cfg.mqttPort = 1883;
    strlcpy(cfg.mqttUser, pUser.getValue(), sizeof(cfg.mqttUser));
    if (!strcmp(pPass.getValue(), "-")) cfg.mqttPass[0] = 0;
    else if (strlen(pPass.getValue())) strlcpy(cfg.mqttPass, pPass.getValue(), sizeof(cfg.mqttPass));
    cfg.latitude  = constrain(atof(pLat.getValue()), -90.0, 90.0);
    cfg.longitude = constrain(atof(pLon.getValue()), -180.0, 180.0);
    if (!strcmp(pOta.getValue(), "-")) cfg.otaPass[0] = 0;
    else if (strlen(pOta.getValue())) strlcpy(cfg.otaPass, pOta.getValue(), sizeof(cfg.otaPass));
    strlcpy(cfg.location, locationSlug(pName.getValue()).c_str(), sizeof(cfg.location));
    saveConfig();
    if (cfg.gaugeType >= 0) {
      TypeSettings s = all[cfg.gaugeType];
      strlcpy(s.topic, pTopic.getValue(), sizeof(s.topic));
      if (wm.server->hasArg("units")) strlcpy(s.units, wm.server->arg("units").c_str(), sizeof(s.units));
      if (!unitAllowed(cfg.gaugeType, s.units)) strlcpy(s.units, profiles[cfg.gaugeType].defaultUnits, sizeof(s.units));
      saveTypeSettings(cfg.gaugeType, s);
      ts = s;
    }
    Serial.println("Settings saved.");
  });

  wm.setTitle("Open Gauges");
  wm.setBreakAfterConfig(true);            // come back after Save even if the Wi-Fi fails
  wm.setConfigPortalTimeout(timeoutS);
  wm.setConnectTimeout(20);
  wm.setConnectRetries(3);
  wm.setAPCallback([](WiFiManager*) {
    STATUS_SETUP;
    Serial.printf("Setup page: join Wi-Fi \"%s\" (password %s), then browse to 192.168.4.1\n",
                  apName().c_str(), SETUP_AP_PASSWORD);
  });

  String ap = apName();
  bool connected = onlyIfNoWiFi ? wm.autoConnect(ap.c_str(), SETUP_AP_PASSWORD)
                                : wm.startConfigPortal(ap.c_str(), SETUP_AP_PASSWORD);
  return connected;
}

bool setupButtonHeld() {                   // BOOT held for 0.7 s in the first 2 s
  pinMode(SETUP_BTN_PIN, INPUT_PULLUP);
  unsigned long start = millis(), heldSince = 0;
  while (millis() - start < 2000) {
    if (digitalRead(SETUP_BTN_PIN) == LOW) {
      if (!heldSince) heldSince = millis();
      if (millis() - heldSince > 700) return true;
    } else heldSince = 0;
    delay(10);
  }
  return false;
}

void connectWiFi(bool forceSetup) {
  String hostBefore = hostName();
  WiFi.setHostname(hostBefore.c_str());    // before mode(), or routers and LAN scanners don't see it
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  bool saved;
  String savedSsid;
  { WiFiManager probe; saved = probe.getWiFiIsSaved(); savedSsid = probe.getWiFiSSID(); }

  bool ok;
  if (forceSetup || !saved || cfg.gaugeType < 0) {
    Serial.println(forceSetup ? "BOOT held: opening the setup page" : "Opening the setup page");
    ok = runSetupPortal(0, false, forceSetup);
    while (cfg.gaugeType < 0) {            // can't run without knowing which gauge it is
      Serial.println("No gauge type chosen yet");
      flashRed(2);
      ok = runSetupPortal(0, false, false);
    }
  } else {
    STATUS_WIFI;
    Serial.printf("Connecting to Wi-Fi %s...\n", savedSsid.c_str());
    ok = runSetupPortal(180, true, false);        // setup page for 3 min only if the Wi-Fi fails
  }

  // Type or name just chosen: the Wi-Fi joined under the old name, so restart to join under the new one
  if (ok && hostName() != hostBefore) {
    Serial.printf("Gauge type or name set: restarting as %s\n", hostName().c_str());
    delay(500);
    ESP.restart();
  }

  STATUS_WIFI;
  if (!ok && WiFi.status() != WL_CONNECTED) { WiFi.mode(WIFI_STA); WiFi.begin(); }
  for (int t = 1; !ok && WiFi.status() != WL_CONNECTED; t++) {     // keep trying, never reboot
    delay(500); Serial.print(".");
    if (t % 40 == 0) { Serial.println("\nStill trying Wi-Fi..."); WiFi.disconnect(); WiFi.begin(); }
  }
  Serial.printf("\nWi-Fi connected, IP %s\n", WiFi.localIP().toString().c_str());
}

// ===========================================================================
// WIRELESS UPDATES
// ===========================================================================
// Another gauge already answering to this name (e.g. two wind direction gauges with no
// names set)? Take the next free one: -2, -3... Checked once, at start-up.
String pickNetName() {
  String base = hostName(), name = base;
  if (!MDNS.begin(("opengauge-" + deviceId + "-probe").c_str())) return base;
  for (int n = 2; n <= 9; n++) {
    IPAddress ip = MDNS.queryHost(name.c_str(), 1500);
    if (ip == IPAddress() || ip == WiFi.localIP()) break;          // free (or it's us)
    Serial.printf("%s.local is already in use by %s\n", name.c_str(), ip.toString().c_str());
    name = base + "-" + String(n);
  }
  MDNS.end();
  if (name != base) Serial.printf("Using %s.local instead. Give this gauge a name on its settings page to fix it.\n", name.c_str());
  return name;
}

void setupOTA() {
  netName = pickNetName();
  ArduinoOTA.setHostname(netName.c_str());
  if (strlen(cfg.otaPass)) ArduinoOTA.setPassword(cfg.otaPass);
  ArduinoOTA.onStart([]() {
    stepper.stop(); stepper.disableOutputs(); coilsOn = false;
    client.disconnect();
    showStatus(0, 0, 0);
  });
  ArduinoOTA.onProgress([](unsigned int done, unsigned int total) {
    int lit = (int)((uint64_t)done * NUM_LEDS / total);
    for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, i < lit ? strip.Color(0, 80, 0) : 0);
    showLimited();
  });
  ArduinoOTA.onError([](ota_error_t e) { Serial.printf("OTA error %u\n", e); flashRed(3); ledsDirty = true; });
  ArduinoOTA.begin();
}

// ===========================================================================
// BACKLIGHT SCHEDULE
// ===========================================================================
int duskMinutesLocal(const struct tm& local, const struct tm& utc) {
  const float D = PI / 180.0f;
  int   N       = local.tm_yday + 1;
  float lngHour = cfg.longitude / 15.0f;
  float t = N + ((18.0f - lngHour) / 24.0f);
  float M = 0.9856f * t - 3.289f;
  float L = fmodf(M + 1.916f * sinf(M * D) + 0.020f * sinf(2 * M * D) + 282.634f + 360.0f, 360.0f);
  float RA = fmodf(atanf(0.91764f * tanf(L * D)) / D + 360.0f, 360.0f);
  RA += floorf(L / 90.0f) * 90.0f - floorf(RA / 90.0f) * 90.0f;
  RA /= 15.0f;
  float sinDec = 0.39782f * sinf(L * D);
  float cosDec = cosf(asinf(sinDec));
  float zenith = 90.0f - duskSunAngle;
  float cosH = (cosf(zenith * D) - sinDec * sinf(cfg.latitude * D)) / (cosDec * cosf(cfg.latitude * D));
  if (cosH < -1) return -1;
  if (cosH >  1) return 0;
  float H  = acosf(cosH) / D / 15.0f;
  float UT = fmodf(H + RA - 0.06571f * t - 6.622f - lngHour + 48.0f, 24.0f);
  int offset = (local.tm_hour * 60 + local.tm_min) - (utc.tm_hour * 60 + utc.tm_min);
  if (offset >  720) offset -= 1440;
  if (offset < -720) offset += 1440;
  return ((int)lroundf(UT * 60.0f) + offset + 1440) % 1440;
}

int duskToday() {                          // -1 = clock not set yet, or no dusk today
  time_t now = time(nullptr);
  if (now < 1700000000) return -1;
  struct tm local, utc;
  localtime_r(&now, &local);
  gmtime_r(&now, &utc);
  return duskMinutesLocal(local, utc);
}

void updateBacklightState() {
  bool on = true;
  if (cfg.lightsMode == LIGHTS_OFF) on = false;
  else if (cfg.lightsMode == LIGHTS_DUSK) {
    time_t now = time(nullptr);
    if (now > 1700000000) {                // until the clock is set, stay on
      struct tm local;
      localtime_r(&now, &local);
      int nowMin  = local.tm_hour * 60 + local.tm_min;
      int offMin  = cfg.offHour * 60 + cfg.offMinute;
      int duskMin = duskToday();
      if (duskMin < 0)            on = false;
      else if (offMin <= duskMin) on = (nowMin >= duskMin) || (nowMin < offMin);
      else                        on = (nowMin >= duskMin) && (nowMin < offMin);
    }
  }
  else if (cfg.lightsMode == LIGHTS_TIMES) {
    time_t now = time(nullptr);
    if (now > 1700000000) {                // until the clock is set, stay on
      struct tm local;
      localtime_r(&now, &local);
      int nowMin = local.tm_hour * 60 + local.tm_min;
      int onMin  = cfg.onHour * 60 + cfg.onMinute;
      int offMin = cfg.offHour * 60 + cfg.offMinute;
      if (onMin == offMin)     on = true;  // same time twice: treat as always on
      else if (onMin < offMin) on = (nowMin >= onMin) && (nowMin < offMin);
      else                     on = (nowMin >= onMin) || (nowMin < offMin);  // e.g. 18:00 to 01:00
    }
  }
  if (on != backlightOn) {
    backlightOn = on;
    ledsDirty = true;
    Serial.printf("Backlight %s\n", on ? "on" : "off");
  }
}

// ===========================================================================
// SETTINGS PAGE — http://opengauge-<type>.local
// ===========================================================================
const unsigned long webOpenMs = 10UL * 60UL * 1000UL;
bool webOn = false;
unsigned long webOffAt = 0;

bool  testMode = false;              // pointer follows the settings page, not the feed
unsigned long testSinceMs = 0;
const unsigned long testTimeoutMs = 10UL * 60UL * 1000UL;
float testQueue[4];
int   testCount = 0;
unsigned long testDwellUntil = 0;
bool  tuneDirty = false;

void openWeb() {
  if (!webOn) { web.begin(); webOn = true; Serial.printf("Settings page: http://%s.local\n", netName.c_str()); }
  webOffAt = millis() + webOpenMs;
}

void queueTest(std::initializer_list<float> values) {
  testCount = 0;
  for (float v : values) if (testCount < 4) testQueue[testCount++] = v;
  testMode = true; testSinceMs = millis(); testDwellUntil = 0;
}

void endTest() {
  testMode = false; testCount = 0; shownVal = NAN;
  if (!isnan(led0Aim)) { led0Aim = NAN; finderLed = -1; ledsDirty = true; }   // left Find LED 0 without setting
}

void sendJson(JsonDocument& doc) {
  webOffAt = millis() + webOpenMs;         // in use: keep the page open
  String out;
  serializeJson(doc, out);
  web.send(200, "application/json; charset=utf-8", out);
}

void sendInfo() {
  const Profile& p = P();
  JsonDocument d;
  d["type"] = cfg.gaugeType;
  d["title"] = p.title;
  d["unit"] = p.unit;
  d["full360"] = p.full360;
  d["host"] = netName;
  d["loc"] = cfg.location;
  d["taken"] = netName != hostName();      // fell back to -2, -3...: another gauge has this name
  d["ip"] = WiFi.localIP().toString();
  JsonArray types = d["types"].to<JsonArray>();
  for (int t = 0; t < G_COUNT; t++) types.add(profiles[t].title);
  JsonArray marks = d["marks"].to<JsonArray>();
  if (p.full360) { marks.add(0); marks.add(90); marks.add(180); marks.add(270); }
  else if (p.nPoints == 2) { marks.add(minVal()); marks.add(topValue()); marks.add(maxVal()); }
  else for (int i = 0; i < p.nPoints; i++) marks.add(p.val[i]);
  d["units"] = unitOptions(cfg.gaugeType, ts.units);
  d["extra"] = p.extra == EX_TREND ? "trend" : p.extra == EX_DAYMAX ? "daymax" : "";
  sendJson(d);
}

void sendStatus() {
  const Profile& p = P();
  JsonDocument d;
  if (isnan(currentVal)) d["v"] = nullptr; else d["v"] = currentVal;
  d["test"] = testMode;
  d["homed"] = homed;
  d["dirty"] = tuneDirty;
  d["home"] = ts.homeOffsetDeg; d["back"] = ts.backlashDeg;
  d["tlo"] = ts.trimLowDeg;     d["thi"] = ts.trimHighDeg;
  d["rise"] = ts.risingLeds;    d["fall"] = ts.fallingLeds;   d["led0"] = ts.led0Bearing;
  d["lm"] = cfg.lightsMode;
  char off[6]; snprintf(off, sizeof(off), "%02d:%02d", cfg.offHour, cfg.offMinute); d["off"] = off;
  char onT[6]; snprintf(onT, sizeof(onT), "%02d:%02d", cfg.onHour, cfg.onMinute); d["on"] = onT;
  d["lat"] = cfg.latitude; d["lon"] = cfg.longitude;
  d["bright"] = cfg.brightness;
  d["tr"] = cfg.tint[0]; d["tg"] = cfg.tint[1]; d["tb"] = cfg.tint[2];
  d["bc"] = cfg.bandCentre; d["bw"] = cfg.bandWidth; d["bf"] = cfg.bandFollow; d["nl"] = NUM_LEDS;
  d["wa"] = cfg.webAlways; d["pw"] = strlen(cfg.otaPass) > 0; d["tap"] = accOK;
  d["haon"] = cfg.haOn; d["hasrv"] = cfg.haServer; d["haport"] = cfg.haPort; d["hauser"] = cfg.haUser;
  d["hapfx"] = cfg.haPrefix;
  d["habase"] = haBase; d["hadisc"] = haDisc();
  d["hac"] = ha.connected(); d["haname"] = haServerName();
  d["rose"] = roseN;
  if (isnan(led0Aim)) d["aim"] = nullptr; else d["aim"] = led0Aim;
  d["fw"] = FW_VERSION; d["fwl"] = fwLatest; d["fwm"] = fwMsg; d["fwn"] = fwNotes; d["fwi"] = fwInstallReq;
  d["lit"] = backlightOn;
  d["dusk"] = duskToday();
  d["server"] = cfg.mqttServer; d["port"] = cfg.mqttPort; d["user"] = cfg.mqttUser;
  d["topic"] = ts.topic; d["units"] = ts.units;
  d["src"] = cfg.source;
  d["loc"] = locationSet();
  d["err"] = omError;
  d["mqtt"] = client.connected();
  d["age"] = lastMsgMs ? (long)((millis() - lastMsgMs) / 1000) : -1;
  d["ok"] = lastMsgHadValue;
  d["msgs"] = msgCount;
  if (p.extra == EX_TREND)
    d["extra"] = histCount * 10 < minHistoryMins ? String("Trend: building history (") + histCount * 10 + " of 60 min)"
               : String("Trend: ") + (trend == TREND_RISING ? "rising" : trend == TREND_FALLING ? "falling" : "steady") +
                 (trendFast ? " fast" : "") + " (" + String(trendChange3h, 1) + " " + p.unit + " / 3 h)";
  if (p.extra == EX_DAYMAX)
    d["extra"] = isnan(dayMax) ? String("Today's max: none yet") : String("Today's max: ") + String(dayMax, 1) + " " + p.unit;
  sendJson(d);
}

const char SETTINGS_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Open Gauges</title>
<style>
body{font-family:-apple-system,system-ui,sans-serif;max-width:440px;margin:auto;padding:12px;background:#111;color:#eee}
h2{margin:.2em 0}h3{margin:1.4em 0 .4em;border-top:1px solid #333;padding-top:.8em}p{color:#aaa;font-size:.9em;margin:.35em 0}
button{font-size:1em;padding:.7em;margin:3px 0;border:0;border-radius:8px;background:#2a6;color:#fff;width:100%}
input,select{font-size:1.1em;width:100%;box-sizing:border-box;padding:.45em;margin:2px 0;border-radius:8px;border:1px solid #555;background:#222;color:#fff}
a{color:#8cf}label{font-size:.85em;color:#aaa}.row{display:flex;gap:6px;align-items:center}.row>*{flex:1}
.alt{background:#456}.warn{background:#a52}.st{font-size:.9em;color:#8c8}.bad{color:#e96}
</style></head><body>
<h2 id="title">Open Gauges</h2><p id="addr2"></p><div class="st" id="st">…</div>

<h3>Backlight</h3>
<select id="lm" onchange="lmShow()"><option value="2">On at dusk</option><option value="3">On between set times</option><option value="0">On all the time</option><option value="1">Off all the time</option></select>
<div class="row" id="lmtimes"><div id="onbox" style="flex:1"><label>On at</label><input id="on" type="time"></div><div style="flex:1"><label>Off at <small>(00:00 = midnight)</small></label><input id="off" type="time"></div></div>
<label>Location, for working out dusk (and for Open-Meteo): decimal degrees, west negative (London 51.51, −0.13). Long-press a spot in Google Maps to see them.</label>
<div class="row"><input id="lat" type="number" step="any" inputmode="decimal" placeholder="Latitude">
<input id="lon" type="number" step="any" inputmode="decimal" placeholder="Longitude"></div>
<label>Brightness (0–255)</label><input id="bright" type="number" min="0" max="255">
<button onclick="lights()">Apply &amp; save backlight</button>
<label>Backlight colour: move the sliders and the LEDs change as you go (they stay on for a minute so you can see them, even in daytime). For a PCB dial, turn green down a little to take out the green tint.</label>
<div class="row"><span style="flex:0 0 1.2em;color:#f66">R</span><input id="tr" type="range" min="0" max="255" oninput="tint()"><span id="trv" style="flex:0 0 2.2em"></span></div>
<div class="row"><span style="flex:0 0 1.2em;color:#6f6">G</span><input id="tg" type="range" min="0" max="255" oninput="tint()"><span id="tgv" style="flex:0 0 2.2em"></span></div>
<div class="row"><span style="flex:0 0 1.2em;color:#69f">B</span><input id="tb" type="range" min="0" max="255" oninput="tint()"><span id="tbv" style="flex:0 0 2.2em"></span></div>
<label>Which part of the ring is lit: the full ring, or a section of it for a pool of light and shadow across the dial. Centre moves the section round; width sets how many LEDs. Use the LED finder under Pointer tuning to see where an LED number sits.</label>
<label>Lit section</label><select id="bf" onchange="bfSet()"><option value="0">Stays where it is (set the centre)</option><option value="1">Follows the pointer</option></select>
<div class="row" id="bcrow"><span style="flex:0 0 3.6em">Centre</span><input id="bc" type="range" min="0" max="83" oninput="tint()"><span id="bcv" style="flex:0 0 2.2em"></span></div>
<div class="row"><span style="flex:0 0 3.6em">Width</span><input id="bw" type="range" min="1" max="84" oninput="tint()"><span id="bwv" style="flex:0 0 2.2em"></span></div>
<p id="bandtxt"></p>
<div class="row"><button onclick="tint(1)">Save colour &amp; range</button><button class="alt" onclick="['tr','tg','tb'].forEach(k=>$(k).value=255);tint()">Pure white</button><button class="alt" onclick="$('bw').value=$('bw').max;tint()">Full ring</button></div>
<p id="tst"></p>
<p id="lt"></p>

<h3>Weather data</h3>
<p id="feedst"></p>
<label>Where the readings come from</label>
<select id="src" onchange="srcShow()"><option value="0">A weather station (MQTT)</option>
<option value="1">No station: Open-Meteo (modelled)</option></select>
<div id="omnote"><p><b>Modelled, not measured.</b> Open-Meteo works out the weather at the location set under
Backlight from national weather models, in 15-minute steps. The models are rerun every hour or so, taking in
observations, but it can still differ from what's happening outside, and short gusts and showers are smoothed out.
The gauge checks every 15 minutes. Free, no account. Weather data by <a href="https://open-meteo.com/">Open-Meteo.com</a> (CC BY 4.0).</p></div>
<div id="mqttf"><label>MQTT server</label><input id="server">
<div class="row"><div><label>Port</label><input id="port" type="number"></div>
<div><label>Units of a bare key</label><select id="units"></select></div></div>
<div class="row"><div><label>Username</label><input id="user" autocomplete="off"></div>
<div><label>Password</label><input id="pass" type="password" placeholder="unchanged" autocomplete="new-password"></div></div>
<label>Topic</label><input id="topic"></div>
<button onclick="feed()">Apply &amp; save</button>

<h3>Pointer tuning</h3>
<p><b>Home offset</b>: how far the pointer turns on from the magnet to reach the top of the dial (12 o'clock).
<b>Apply &amp; home</b> finds the magnet, then turns on by this much. Stops left of the top: increase. Goes past: decrease.</p>
<div class="row"><input id="home" type="number" step="0.1" inputmode="decimal">
<button onclick="setv('home')">Apply &amp; home</button></div>
<p><b>Backlash</b>: the gears have a little play. <b>Apply &amp; test</b> brings the pointer to the top from the left,
pauses, then from the right. If the second stop is to the right of the first, increase it until they match. Too much does no harm.</p>
<div class="row"><input id="back" type="number" step="0.5" min="0" inputmode="decimal">
<button onclick="setv('back')">Apply &amp; test</button></div>
<div id="ends"><p><b>Ends of the scale</b>: if the top is right but an end still sits a degree or two off its mark,
trim it here. Full at that end, fading to nothing at the top. Positive turns clockwise (right).</p>
<div class="row"><input id="tlo" type="number" step="0.5" inputmode="decimal">
<button onclick="setv('tlo')" id="tlob">Apply &amp; go to start</button></div>
<div class="row"><input id="thi" type="number" step="0.5" inputmode="decimal">
<button onclick="setv('thi')" id="thib">Apply &amp; go to end</button></div></div>
<p>Check the dial:</p><div class="row" id="marks"></div>
<button class="alt" onclick="go('/sweep')">Sweep the whole scale</button>
<button onclick="go('/save')">Save tuning</button>
<div class="row"><button class="alt" onclick="go('/live')">Back to live readings</button>
<button class="warn" onclick="go('/rehome')">Re-home now</button></div>
<p>While tuning, the gauge ignores the feed; it goes back to live readings by itself after 10 minutes.</p>

<h3>LEDs</h3>
<p><b>LED finder</b>: lights one LED red for 5 seconds, so you can find the numbers beside the words on your dial.</p>
<div class="row"><input id="led" type="number" min="0" max="83" value="0"><button class="alt" onclick="go('/led?n='+led.value)">Light it</button></div>
<div id="words"><p><b>LEDs beside the words</b>: the numbers to light beside RISING and FALLING, separated by commas.
<b>Apply &amp; show</b> lights both sets for 8 seconds and saves them.</p>
<label>RISING</label><input id="rise" placeholder="e.g. 79,80,82,83,1,2">
<label>FALLING</label><input id="fall" placeholder="e.g. 70,71,72,73,74">
<button onclick="go('/leds?'+q({rise:$('rise').value,fall:$('fall').value}))">Apply &amp; show</button></div>
<div id="rosebox"><p><b>Wind rose</b>: for 10 seconds the ring shows where the wind has come from over the last 6 hours (blue: now and then; white: most of the time). Double-tapping the gauge does the same, on the controller board. It uses the LED position below, so set that first.</p>
<button class="alt" onclick="go('/rose')">Show wind rose</button><p id="rosetxt"></p></div>
<div id="maxled"><p><b>LED position</b> (for the day's-max LED, and for the light that follows the pointer): where LED 0 sits, in degrees clockwise from 12 o'clock.
<b>Apply &amp; test</b> moves the pointer and lights the LED that should sit beside it, for 8 seconds, and saves the value.
LED ahead of the pointer (clockwise): decrease. Behind it: increase. About 4° per LED.</p>
<div class="row"><input id="led0" type="number" step="1" inputmode="decimal">
<button onclick="go('/leds?led0='+encodeURIComponent($('led0').value))">Apply &amp; test</button></div>
<p><b>Find LED 0</b> (easier): LED 0 is the first LED of the strip. On the standard case it's at the gap just right of 6 o'clock, about 148°. Set the home offset first, so the pointer is right.
<b>Show LED 0</b> lights it red and points the pointer where the gauge thinks it is. If the pointer isn't beside the red LED, nudge it on, then <b>Set LED 0 here</b> (saved straight away).</p>
<button class="alt" onclick="go('/led0?show=1')">Show LED 0</button>
<div class="row"><button class="alt" onclick="go('/led0?d=-5')">◀ 5°</button><button class="alt" onclick="go('/led0?d=-1')">◀ 1°</button>
<button class="alt" onclick="go('/led0?d=1')">1° ▶</button><button class="alt" onclick="go('/led0?d=5')">5° ▶</button></div>
<button onclick="go('/led0?set=1')">Set LED 0 here</button><p id="aimtxt"></p></div>

<h3>Gauge type</h3>
<p>Each type keeps its own feed and tuning. Changing type restarts the gauge.</p>
<div class="row"><select id="gtype"></select><button class="warn" onclick="gtypeSet()">Change &amp; restart</button></div>
<h3>Gauge name</h3>
<p>Only needed with two or more of the same gauge on one Wi-Fi: the name is added to the address,
e.g. opengauge-winddirection-kitchen.local. Leave blank for none. Saving restarts the gauge.</p>
<p id="taken" class="bad" style="display:none"></p>
<div class="row"><input id="loc" maxlength="20" placeholder="e.g. kitchen"><button class="warn" onclick="locSet()">Save &amp; restart</button></div>
<h3>Home Assistant</h3>
<p>Adds this gauge to Home Assistant through its MQTT broker (e.g. the Mosquitto add-on, with MQTT discovery on, as it is by default): the reading, the backlight (on/off, brightness, colour), the backlight mode, a re-home button and firmware updates. Turning the backlight on or off there sets it to always on or off; choose the mode there (or here) to go back to dusk or set times.</p>
<select id="haon"><option value="0">Off</option><option value="1">On</option></select>
<label>MQTT broker: Home Assistant's IP address if you use its Mosquitto add-on (blank = the weather feed's broker)</label><input id="hasrv" placeholder="e.g. 192.168.1.20">
<div class="row"><input id="haport" type="number" placeholder="port 1883"><input id="hauser" placeholder="username (a Home Assistant user for Mosquitto)"></div>
<input id="hapass" type="password" autocomplete="new-password" placeholder="password (blank = keep the saved one, - = remove)">
<details id="haadv"><summary>Advanced: publish under a topic prefix</summary>
<p>Only for a shared broker where your login may publish just under your own area (e.g. personal/yourname/). Leave blank otherwise, e.g. with the Mosquitto add-on.</p>
<label>Topic prefix (blank = none)</label><input id="hapfx" placeholder="e.g. personal/yourname/"></details>
<button onclick="haSave()">Save Home Assistant</button><p id="hast"></p><p id="hawhere"></p>
<h3>Firmware</h3>
<p id="fwtxt">…</p>
<div class="row"><button class="alt" onclick="go('/fw?check=1')">Check for update</button><button id="fwbtn" class="warn" style="display:none" onclick="fwInst()">Install</button></div>
<h3>Settings page &amp; password</h3>
<label>This page</label><select id="wa" onchange="go('/web?a='+$('wa').value)"><option value="1">Always on</option><option value="0">Closes 10 minutes after last use</option></select>
<p>If it has closed: <span id="taptxt">press the gauge's BOOT button</span>, or restart the gauge.</p>
<p id="pwtxt">No password set: anyone on your Wi-Fi can open this page.</p>
<p>The password protects this page (user name <b>gauge</b>) and wireless uploads. Saved passwords are never shown.</p>
<div class="row"><input id="npw" type="password" autocomplete="new-password" placeholder="new password"><button class="warn" onclick="pwSet()">Set &amp; restart</button></div>
<div class="row" id="pwclr"><button class="alt" onclick="pwClear()">Remove password &amp; restart</button></div>

<script>
let I={},first=true;
const $=id=>document.getElementById(id);
const hm=m=>String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0');
const q=o=>Object.keys(o).map(k=>k+'='+encodeURIComponent(o[k])).join('&');
function info(j){I=j;$('loc').value=j.loc||'';if(j.taken){$('taken').style.display='';$('taken').textContent='Another gauge is already using this name, so this one is at '+j.host+'.local for now. Give it a name below.';}$('title').textContent='Open Gauges: '+j.title;$('addr2').textContent=j.host+'.local · IP '+j.ip+' (the IP is what the Arduino IDE port list shows)';$('units').innerHTML=j.units;
 $('gtype').innerHTML=j.types.map((t,i)=>'<option value="'+i+'"'+(i==j.type?' selected':'')+'>'+t+'</option>').join('');
 $('marks').innerHTML=j.marks.map(m=>'<button class="alt" onclick="go(\'/go?v='+m+'\')">'+m+(j.full360?'°':'')+'</button>').join('');
 $('ends').style.display=j.full360?'none':'';
 $('words').style.display=j.extra=='trend'?'':'none';if($('bf'))bfShow();}
function show(j){
 if(first){['home','back','tlo','thi','lm','on','off','lat','lon','bright','src','server','port','user','topic','units','rise','fall','led0'].forEach(k=>{if($(k))$(k).value=(typeof j[k]=='number'&&!['lm','port','bright','src'].includes(k))?j[k].toFixed(k=='lat'||k=='lon'?4:1):j[k];});['tr','tg','tb'].forEach(k=>$(k).value=j[k]);$('bc').max=j.nl-1;$('bw').max=j.nl;$('bc').value=j.bc;$('bw').value=j.bw;$('bf').value=j.bf;$('wa').value=j.wa;$('pwtxt').textContent=j.pw?'Password set.':'No password set: anyone on your Wi-Fi can open this page.';$('pwclr').style.display=j.pw?'':'none';if(j.tap)$('taptxt').textContent='double-tap the gauge or press its BOOT button';['haon','hasrv','haport','hauser','hapfx'].forEach(k=>$(k).value=j[k]);if(j.hapfx)$('haadv').open=true;bfShow();lmShow();tvals();srcShow();first=false;}
 $('hast').textContent=j.haon?(j.hac?'✓ Connected to '+j.haname:'Not connected to '+(j.haname||'a broker')+': check the address, username and password'):'Off';$('hast').className=j.haon&&!j.hac?'bad':'st';
 $('hawhere').textContent=j.haon?'Publishes to '+j.habase+'/… · Home Assistant\'s MQTT discovery prefix must be '+j.hadisc+(j.hadisc=='homeassistant'?' (the default)':' (set it under MQTT → Configure MQTT options)'):'';
 $('aimtxt').textContent=j.aim==null?'':'Pointer at '+j.aim.toFixed(0)+'° (◀ anticlockwise, ▶ clockwise) · LED 0 now set at '+j.led0.toFixed(0)+'°';
 $('rosetxt').textContent=j.rose?'History: '+(j.rose<60?j.rose+' min':(j.rose/60).toFixed(1)+' h')+' (it starts again after a restart)':'No history yet: it builds up a minute at a time.';
 $('fwtxt').textContent='This gauge: v'+j.fw+(j.fwi?' · installing…':j.fwl>j.fw?' · v'+j.fwl+' is available'+(j.fwn?': '+j.fwn:''):j.fwl?' · up to date':'')+(j.fwm?' · '+j.fwm:'');$('fwbtn').style.display=j.fwl>j.fw&&!j.fwi?'':'none';$('fwbtn').textContent='Install v'+j.fwl;
 $('st').textContent=(j.test?'Tuning':'Live')+' · '+(j.v==null?'no reading yet':j.v.toFixed(1)+' '+I.unit)+
  (j.src==1?' · modelled (Open-Meteo)':'')+(j.homed?'':' · ⚠ homing failed')+(j.dirty?' · tuning not saved':'')+(j.extra?' · '+j.extra:'');
 $('lt').textContent='Backlight is '+(j.lit?'on':'off')+(j.lm==2?(j.dusk>=0?' · dusk today '+hm(j.dusk)+', off at '+j.off:' · waiting for the clock'):j.lm==3?' · on '+j.on+' to '+j.off:'');
 let f,good;
 if(j.src==1){good=j.ok&&j.age>=0&&!j.err;
  f=!j.loc?'Set the location under Backlight, then Open-Meteo can find your weather':
   j.age<0?(j.err?'Open-Meteo: '+j.err:'Asking Open-Meteo…'):
   (j.ok?'✓ Modelled data arriving: updated '+Math.round(j.age/60)+' min ago':'Open-Meteo answered, but with no usable reading')+(j.err?' · last try: '+j.err:'');}
 else{good=j.mqtt&&j.ok;
  f=!j.mqtt?'Not connected to the MQTT server':j.age<0?'Connected, no messages yet on this topic':
  (j.ok?'✓ Data arriving: last message '+j.age+' s ago':'Messages arriving ('+j.age+' s ago) but no reading found in them: check the topic and units');}
 $('feedst').textContent=f;$('feedst').className=good?'st':'bad';}
function srcShow(){let o=$('src').value=='1';$('omnote').style.display=o?'':'none';$('mqttf').style.display=o?'none':'';}
function go(u){return fetch(u).then(r=>r.json()).then(show).catch(()=>{$('st').textContent='No answer: homing, restarting, or the page has closed (restart the gauge or press BOOT).';});}
function setv(k){go('/set?'+k+'='+encodeURIComponent($(k).value));}
let tT=0,tBusy=0,tNext=0;
function bfShow(){let f=$('bf').value=='1';$('bcrow').style.display=f?'none':'';$('maxled').style.display=(f||I.extra=='daymax'||I.type==0)?'':'none';$('rosebox').style.display=I.type==0?'':'none';}
function bfSet(){if($('bf').value=='1'&&+$('bw').value>=+$('bw').max)$('bw').value=12;bfShow();tint();}
function tvals(){['tr','tg','tb','bc','bw'].forEach(k=>$(k+'v').textContent=$(k).value);
 let n=+$('bw').max,w=+$('bw').value,c=+$('bc').value,a=((c-Math.floor((w-1)/2))%n+n)%n,b=(a+w-1)%n;
 $('bandtxt').textContent=w>=n?'Full ring: all '+n+' LEDs lit':$('bf').value=='1'?w+' LEDs lit, centred on the pointer':w==1?'LED '+c+' only':'LEDs '+a+' to '+b+' lit ('+w+' of '+n+')';}
function tsend(save){tBusy=1;fetch('/tint?'+q({r:$('tr').value,g:$('tg').value,b:$('tb').value,c:$('bc').value,w:$('bw').value,f:$('bf').value,save:save?1:0})).then(r=>r.json()).then(j=>{if(save)$('tst').textContent='✓ Colour and range saved';}).catch(()=>{}).finally(()=>{tBusy=0;if(tNext){tNext=0;tsend(0);}});}
function tint(save){tvals();$('tst').textContent=save?'Saving…':'Previewing (not saved yet)';if(save){tsend(1);return;}if(tBusy){tNext=1;return;}clearTimeout(tT);tT=setTimeout(()=>tsend(0),40);}
function lmShow(){let m=$('lm').value;$('lmtimes').style.display=(m=='2'||m=='3')?'':'none';$('onbox').style.display=m=='3'?'':'none';}
function lights(){go('/lights?'+q({mode:$('lm').value,on:$('on').value,off:$('off').value,lat:$('lat').value,lon:$('lon').value,bright:$('bright').value}));}
function feed(){let o={src:$('src').value,server:$('server').value,port:$('port').value,user:$('user').value,topic:$('topic').value,units:$('units').value};
 if($('pass').value)o.pass=$('pass').value;go('/feed?'+q(o));}
function haSave(){let o={on:$('haon').value,server:$('hasrv').value,port:$('haport').value,user:$('hauser').value,prefix:$('hapfx').value};if($('hapass').value)o.pass=$('hapass').value;$('hapass').value='';go('/ha?'+q(o));}
function fwInst(){if(confirm('Install the new firmware from GitHub? The ring fills green, then the gauge restarts (about a minute). Settings are kept.'))fetch('/fw?install=1').then(()=>{$('st').textContent='Updating… reload this page in a couple of minutes.';}).catch(()=>{});}
function locSet(){if(confirm('Save the name and restart?'))fetch('/name?n='+encodeURIComponent($('loc').value)).then(r=>r.json()).then(j=>{$('st').textContent='Restarting as '+j.host+'.local, open that address in a minute.';}).catch(()=>{});}
function pwSet(){let p=$('npw').value;if(!p){alert('Type a new password first.');return;}if(confirm('Set the password and restart? Sign in with user name gauge and this password; use it for wireless uploads too.'))fetch('/pass?n='+encodeURIComponent(p)).then(()=>{$('st').textContent='Restarting… reload in a minute and sign in as gauge.';}).catch(()=>{});}
function pwClear(){if(confirm('Remove the password and restart?'))fetch('/pass?clear=1').then(()=>{$('st').textContent='Restarting… reload in a minute.';}).catch(()=>{});}
function gtypeSet(){if(confirm('Change gauge type and restart?'))fetch('/type?t='+$('gtype').value).then(()=>{$('st').textContent='Restarting… reload this page in a minute (the address changes with the type).';});}
fetch('/info').then(r=>r.json()).then(j=>{info(j);go('/status');});
setInterval(()=>go('/status'),3000);
</script></body></html>)HTML";

// ===========================================================================
// FIRMWARE UPDATES FROM GITHUB (v13)
// ===========================================================================
// The gauge checks a small file on GitHub once a day (and when you press Check on the settings
// page). If a newer version is there, the settings page (and Home Assistant) offers to install it.
// Downloads are over https and checked against the root certificates in github_ca.h.
const char* FW_BASE = "https://raw.githubusercontent.com/ucl-casa-ce/Open-Gauges/main/docs/stepper/";
const char* FW_NOTES_URL = "https://github.com/ucl-casa-ce/Open-Gauges/tree/main/Contributed/OpenGauges_Stepper_Firmware";

bool fwCheck() {
  WiFiClientSecure sc;
  sc.setCACert(GITHUB_CA);
  HTTPClient h;
  h.setTimeout(10000);
  if (!h.begin(sc, String(FW_BASE) + "ota.json")) { fwMsg = "couldn't reach GitHub"; return false; }
  int code = h.GET();
  if (code != 200) { fwMsg = code < 0 ? "couldn't reach GitHub" : "GitHub answered " + String(code); h.end(); return false; }
  String body = h.getString();
  h.end();
  JsonDocument j;
  if (deserializeJson(j, body)) { fwMsg = "update info unreadable"; return false; }
  fwLatest = j["version"] | 0;
  fwNotes  = (const char*)(j["notes"] | "");
  fwBin    = (const char*)(j["bin"] | "");
  fwSize   = j["size"] | 0;
  fwMsg = "";
  Serial.printf("Firmware: this is v%d, latest on GitHub v%d\n", FW_VERSION, fwLatest);
  return true;
}

void fwInstall() {
  if (!fwCheck()) return;
  if (fwLatest <= FW_VERSION || !fwBin.length()) { fwMsg = "already up to date"; return; }
  if (fwSize && fwSize > ESP.getFreeSketchSpace()) {
    fwMsg = "this gauge's flash is set up for smaller firmware: install v" + String(fwLatest) +
            " once by USB (Partition Scheme: Minimal SPIFFS) or with the web installer";
    return;
  }
  Serial.printf("Installing v%d from GitHub\n", fwLatest);
  stepper.stop(); stepper.disableOutputs(); coilsOn = false;
  client.disconnect();
  if (ha.connected()) { ha.publish((haBase + "/status").c_str(), "offline", true); ha.disconnect(); }
  showStatus(0, 0, 0);
  WiFiClientSecure sc;
  sc.setCACert(GITHUB_CA);
  sc.setTimeout(30);
  httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  httpUpdate.rebootOnUpdate(true);
  httpUpdate.onProgress([](int done, int total) {       // the ring fills green, as for a wireless upload
    if (total <= 0) return;
    int lit = (int)((int64_t)done * NUM_LEDS / total);
    for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, i < lit ? strip.Color(0, 80, 0) : 0);
    showLimited();
  });
  t_httpUpdate_return r = httpUpdate.update(sc, String(FW_BASE) + fwBin);
  // Success restarts the gauge, so we only get here if it didn't work: the old firmware carries on
  fwMsg = r == HTTP_UPDATE_NO_UPDATES ? String("no update") : "update failed (" + httpUpdate.getLastErrorString() + "): the old firmware carries on";
  Serial.println(fwMsg);
  flashRed(3);
  ledsDirty = true;
  mqttLastTry = 0;
}

void serviceFirmware() {
  static unsigned long nextCheck = 90000;                // first check 1.5 min after start-up
  if (fwInstallReq) { fwInstallReq = false; fwInstall(); haPublishState(); return; }
  if (WiFi.status() != WL_CONNECTED || testMode || (long)(millis() - nextCheck) < 0) return;
  bool ok = fwCheck();
  nextCheck = millis() + (ok ? 24UL : 1UL) * 3600000UL + (unsigned long)random(600000);
  haPublishState();
}

// ===========================================================================
// HOME ASSISTANT (v13) — MQTT discovery: the gauge appears in Home Assistant by itself
// ===========================================================================
// Entities: the reading; the backlight as a light (on/off, brightness, colour); the backlight
// mode (dusk / set times / on / off); a re-home button; and a firmware update entity.
// Uses Home Assistant's MQTT broker (e.g. the Mosquitto add-on). Blank server = the weather feed's.
const char* const LM_NAMES[4] = { "Always on", "Always off", "On at dusk", "On between set times" };

const char* haServerName() { return strlen(cfg.haServer) ? cfg.haServer : cfg.mqttServer; }

void haConfigure() {
  ha.disconnect();
  if (strlen(cfg.haServer)) ha.setServer(cfg.haServer, cfg.haPort);
  else                      ha.setServer(cfg.mqttServer, cfg.mqttPort);
  haLastTry = 0;
}

void haDevice(JsonDocument& d) {
  JsonObject dev = d["dev"].to<JsonObject>();
  dev["ids"][0] = "opengauge_" + deviceId;
  dev["name"]   = String("Open Gauge ") + P().title + (strlen(cfg.location) ? String(" ") + cfg.location : String(""));
  dev["mf"]     = "Open Gauges";
  dev["mdl"]    = "Stepper gauge (ESP32-C3)";
  dev["sw"]     = String(FW_VERSION);
  dev["cu"]     = "http://" + netName + ".local";
  d["avty_t"]   = haBase + "/status";
}

void haAnnounce(const char* component, const char* obj, JsonDocument& d) {
  d["uniq_id"] = "opengauge_" + deviceId + "_" + obj;
  d["obj_id"]  = "opengauge_" + deviceId + "_" + obj;
  d["has_entity_name"] = true;
  haDevice(d);
  String out; serializeJson(d, out);
  String topic = haDisc() + "/" + component + "/opengauge_" + deviceId + "/" + obj + "/config";
  if (!ha.publish(topic.c_str(), out.c_str(), true)) Serial.printf("HA: %s too long to send\n", obj);
}

void haDiscovery() {
  if (cfg.gaugeType < 0) return;
  { JsonDocument d;
    d["name"] = "Reading"; d["stat_t"] = haBase + "/state"; d["val_tpl"] = "{{ value_json.value }}";
    d["unit_of_meas"] = P().unit; d["stat_cla"] = "measurement";
    haAnnounce("sensor", "reading", d); }
  { JsonDocument d;
    d["name"] = "Backlight"; d["schema"] = "json";
    d["stat_t"] = haBase + "/light"; d["cmd_t"] = haBase + "/light/set";
    d["brightness"] = true; d["sup_clrm"][0] = "rgb";
    haAnnounce("light", "backlight", d); }
  { JsonDocument d;
    d["name"] = "Backlight mode"; d["stat_t"] = haBase + "/state"; d["val_tpl"] = "{{ value_json.mode }}";
    d["cmd_t"] = haBase + "/mode/set";
    for (int i = 0; i < 4; i++) d["options"][i] = LM_NAMES[i];
    d["ic"] = "mdi:lightbulb-auto";
    haAnnounce("select", "mode", d); }
  { JsonDocument d;
    d["name"] = "Re-home pointer"; d["cmd_t"] = haBase + "/rehome"; d["ic"] = "mdi:target";
    haAnnounce("button", "rehome", d); }
  { JsonDocument d;
    d["name"] = "Firmware"; d["dev_cla"] = "firmware";
    d["stat_t"] = haBase + "/update"; d["cmd_t"] = haBase + "/update/install"; d["pl_inst"] = "install";
    d["rel_url"] = FW_NOTES_URL;
    haAnnounce("update", "firmware", d); }
}

void haPublishState() {
  if (!ha.connected()) return;
  { JsonDocument d;
    if (isnan(currentVal)) d["value"] = nullptr; else d["value"] = serialized(String(currentVal, 1));
    d["mode"] = LM_NAMES[constrain(cfg.lightsMode, 0, 3)];
    String out; serializeJson(d, out);
    ha.publish((haBase + "/state").c_str(), out.c_str(), true); }
  { JsonDocument d;
    d["state"] = backlightOn ? "ON" : "OFF";
    d["brightness"] = cfg.brightness;
    d["color_mode"] = "rgb";
    d["color"]["r"] = cfg.tint[0]; d["color"]["g"] = cfg.tint[1]; d["color"]["b"] = cfg.tint[2];
    String out; serializeJson(d, out);
    ha.publish((haBase + "/light").c_str(), out.c_str(), true); }
  { JsonDocument d;
    d["installed_version"] = String(FW_VERSION);
    d["latest_version"] = String(fwLatest > FW_VERSION ? fwLatest : FW_VERSION);
    if (fwNotes.length()) d["release_summary"] = fwNotes.substring(0, 250);
    String out; serializeJson(d, out);
    ha.publish((haBase + "/update").c_str(), out.c_str(), true); }
}

void haBacklightChanged() {
  saveConfig();
  backlightOn = !backlightOn;            // force a redraw
  updateBacklightState();
  ledsDirty = true;
  haPublishState();
}

void haCallback(char* topic, byte* payload, unsigned int length) {
  String t = topic;
  String msg; msg.reserve(length);
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  if (t == haDisc() + "/status") { if (msg == "online") { haDiscovery(); haPublishState(); } return; }
  if (t == haBase + "/light/set") {
    JsonDocument j;
    if (deserializeJson(j, msg)) return;
    if (j["state"].is<const char*>()) cfg.lightsMode = strcmp(j["state"].as<const char*>(), "ON") == 0 ? LIGHTS_ON : LIGHTS_OFF;
    if (j["brightness"].is<int>()) cfg.brightness = constrain(j["brightness"].as<int>(), 0, 255);
    if (j["color"].is<JsonObject>()) {
      cfg.tint[0] = constrain(j["color"]["r"] | cfg.tint[0], 0, 255);
      cfg.tint[1] = constrain(j["color"]["g"] | cfg.tint[1], 0, 255);
      cfg.tint[2] = constrain(j["color"]["b"] | cfg.tint[2], 0, 255);
    }
    haBacklightChanged();
  } else if (t == haBase + "/mode/set") {
    for (int i = 0; i < 4; i++) if (msg == LM_NAMES[i]) { cfg.lightsMode = i; haBacklightChanged(); }
  } else if (t == haBase + "/rehome") {
    rehomeRequested = true; testMode = true; testSinceMs = millis(); testCount = 0;
  } else if (t == haBase + "/update/install") {
    fwInstallReq = true;
  }
}

void serviceHA() {
  if (!cfg.haOn || cfg.gaugeType < 0) { if (ha.connected()) ha.disconnect(); return; }
  if (WiFi.status() != WL_CONNECTED) return;
  if (!ha.connected()) {
    if (haLastTry && millis() - haLastTry < 10000) return;   // retry every 10 s
    haLastTry = millis();
    String id = "OpenGauge-HA-" + deviceId;
    String will = haBase + "/status";
    // v16: a login typed under Home Assistant is always used. Only with no broker and no
    // login of its own does it borrow the weather feed's login (same broker, same account).
    const bool ownLogin = strlen(cfg.haUser) || strlen(cfg.haServer);
    const char* user = ownLogin ? cfg.haUser : cfg.mqttUser;
    const char* pass = ownLogin ? cfg.haPass : cfg.mqttPass;
    bool ok = ha.connect(id.c_str(), strlen(user) ? user : NULL, strlen(user) ? pass : NULL,
                         will.c_str(), 0, true, "offline");
    if (!ok) { Serial.printf("Home Assistant MQTT (%s) failed rc=%d\n", haServerName(), ha.state()); return; }
    Serial.printf("Home Assistant MQTT connected (%s)\n", haServerName());
    ha.publish(will.c_str(), "online", true);
    haDiscovery();
    ha.subscribe((haBase + "/light/set").c_str());
    ha.subscribe((haBase + "/mode/set").c_str());
    ha.subscribe((haBase + "/rehome").c_str());
    ha.subscribe((haBase + "/update/install").c_str());
    ha.subscribe((haDisc() + "/status").c_str());
    haPublishState();
    return;
  }
  ha.loop();
  // State: when the reading or the backlight changes, and every minute anyway
  static float lastVal = NAN; static bool lastLit = false; static unsigned long lastPub = 0;
  bool valChanged = isnan(lastVal) != isnan(currentVal) || (!isnan(currentVal) && fabsf(currentVal - lastVal) >= 0.1f);
  if (valChanged || lastLit != backlightOn || millis() - lastPub > 60000) {
    lastVal = currentVal; lastLit = backlightOn; lastPub = millis();
    haPublishState();
  }
}

// One optional gauge password (cfg.otaPass) guards the settings page and wireless uploads.
// Browser sign-in: user name "gauge". (Plain http on the home network: it keeps visitors out,
// it isn't encryption.)
const char* WEB_USER = "gauge";
bool webAuthOK() {
  if (!strlen(cfg.otaPass)) return true;
  if (web.authenticate(WEB_USER, cfg.otaPass)) return true;
  web.requestAuthentication(BASIC_AUTH, "Open Gauge", "Password needed");
  return false;
}
void onAuth(const char* path, std::function<void()> handler) {
  web.on(path, [handler]() { if (webAuthOK()) handler(); });
}

// Double-tap (controller board): opens the settings page if it has closed (accOK declared with the state)
bool accWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ACC_ADDR); Wire.write(reg); Wire.write(val);
  return Wire.endTransmission() == 0;
}
int accRead(uint8_t reg) {
  Wire.beginTransmission(ACC_ADDR); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom((uint8_t)ACC_ADDR, (uint8_t)1) != 1) return -1;
  return Wire.read();
}
void setupTap() {
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  accOK = accRead(0x0F) == 0x33;           // LIS2DH12 WHO_AM_I
  if (!accOK) { Wire.end(); Serial.println("No accelerometer (C3 Super Mini?): double-tap off"); return; }
  accWrite(0x20, 0x57);                    // 100 Hz, X/Y/Z on
  accWrite(0x23, 0x80);                    // block data update, +-2 g
  accWrite(0x38, 0x2A);                    // double-click on X, Y and Z
  accWrite(0x3A, 0xA8);                    // latch the event; threshold ~0.6 g
  accWrite(0x3B, 0x0A);                    // tap shorter than 100 ms
  accWrite(0x3C, 0x14);                    // 200 ms quiet after the first tap
  accWrite(0x3D, 0x32);                    // second tap within 500 ms
  accRead(0x39);                           // clear anything pending
  Serial.println("Accelerometer found: double-tap the gauge to open the settings page");
}
bool doubleTapped() {
  if (!accOK) return false;
  int src = accRead(0x39);                 // CLICK_SRC: reading clears the latch
  return src >= 0 && (src & 0x60) == 0x60; // IA + double click
}

void setupWeb() {
  onAuth("/", []() { webOffAt = millis() + webOpenMs; web.send(200, "text/html; charset=utf-8", SETTINGS_PAGE); });
  onAuth("/info", sendInfo);
  onAuth("/status", sendStatus);

  onAuth("/go", []() { queueTest({ web.arg("v").toFloat() }); sendStatus(); });
  onAuth("/sweep", []() {
    if (P().full360) queueTest({ 0, 180, 0 });
    else             queueTest({ minVal(), maxVal(), topValue() });
    sendStatus();
  });
  onAuth("/set", []() {
    if (web.hasArg("home")) {              // new offset: find the magnet again and park at the top
      ts.homeOffsetDeg = constrain(web.arg("home").toFloat(), -180.0f, 180.0f);
      testMode = true; testSinceMs = millis(); testCount = 0;
      rehomeRequested = true;
    }
    if (web.hasArg("back")) {              // top from the left, pause, then from the right
      ts.backlashDeg = constrain(web.arg("back").toFloat(), 0.0f, 20.0f);
      queueTest({ degToValue(-30), topValue(), degToValue(40), topValue() });
    }
    if (web.hasArg("tlo")) {
      ts.trimLowDeg = constrain(web.arg("tlo").toFloat(), -15.0f, 15.0f);
      queueTest({ degToValue(P().deg[0] + 25), minVal() });
    }
    if (web.hasArg("thi")) {
      ts.trimHighDeg = constrain(web.arg("thi").toFloat(), -15.0f, 15.0f);
      queueTest({ degToValue(P().deg[P().nPoints - 1] - 25), maxVal() });
    }
    tuneDirty = true;
    sendStatus();
  });
  onAuth("/save", []() { saveTypeSettings(cfg.gaugeType, ts); tuneDirty = false; sendStatus(); });
  onAuth("/live", []() { endTest(); sendStatus(); });
  onAuth("/rehome", []() { rehomeRequested = true; testMode = true; testSinceMs = millis(); testCount = 0; sendStatus(); });

  onAuth("/tint", []() {                   // live preview while sliding; saved with save=1
    if (web.hasArg("r")) cfg.tint[0] = constrain(web.arg("r").toInt(), 0, 255);
    if (web.hasArg("g")) cfg.tint[1] = constrain(web.arg("g").toInt(), 0, 255);
    if (web.hasArg("b")) cfg.tint[2] = constrain(web.arg("b").toInt(), 0, 255);
    if (web.hasArg("c")) cfg.bandCentre = constrain(web.arg("c").toInt(), 0, NUM_LEDS - 1);
    if (web.hasArg("w")) cfg.bandWidth  = constrain(web.arg("w").toInt(), 1, NUM_LEDS);
    if (web.hasArg("f")) cfg.bandFollow = web.arg("f").toInt() ? 1 : 0;
    tintPreviewUntil = millis() + 60000;
    if (web.arg("save") == "1") saveConfig();
    ledsDirty = true;
    sendStatus();
  });

  onAuth("/lights", []() {                 // takes effect and is saved straight away
    if (web.hasArg("mode")) cfg.lightsMode = constrain(web.arg("mode").toInt(), 0, 3);
    int h, m;
    if (web.hasArg("on") && sscanf(web.arg("on").c_str(), "%d:%d", &h, &m) == 2) {
      cfg.onHour = constrain(h, 0, 23); cfg.onMinute = constrain(m, 0, 59);
    }
    if (web.hasArg("off") && sscanf(web.arg("off").c_str(), "%d:%d", &h, &m) == 2) {
      cfg.offHour = constrain(h, 0, 23); cfg.offMinute = constrain(m, 0, 59);
    }
    if (web.hasArg("lat")) cfg.latitude  = constrain(web.arg("lat").toFloat(), -90.0f, 90.0f);
    if (web.hasArg("lon")) cfg.longitude = constrain(web.arg("lon").toFloat(), -180.0f, 180.0f);
    if (web.hasArg("bright")) cfg.brightness = constrain(web.arg("bright").toInt(), 0, 255);
    saveConfig();
    if (cfg.source == SRC_OPENMETEO && (web.hasArg("lat") || web.hasArg("lon"))) askOpenMeteoSoon();
    backlightOn = !backlightOn;            // force a redraw
    updateBacklightState();
    ledsDirty = true;
    sendStatus();
  });

  onAuth("/feed", []() {                   // saved straight away, then reconnects
    if (web.hasArg("src")) cfg.source = web.arg("src").toInt() == SRC_OPENMETEO ? SRC_OPENMETEO : SRC_MQTT;
    if (web.hasArg("server")) strlcpy(cfg.mqttServer, web.arg("server").c_str(), sizeof(cfg.mqttServer));
    if (web.hasArg("port"))   { int p = web.arg("port").toInt(); cfg.mqttPort = p > 0 ? p : 1883; }
    if (web.hasArg("user"))   strlcpy(cfg.mqttUser, web.arg("user").c_str(), sizeof(cfg.mqttUser));
    if (web.hasArg("pass"))   strlcpy(cfg.mqttPass, web.arg("pass").c_str(), sizeof(cfg.mqttPass));
    if (web.hasArg("topic"))  strlcpy(ts.topic, web.arg("topic").c_str(), sizeof(ts.topic));
    if (web.hasArg("units") && unitAllowed(cfg.gaugeType, web.arg("units").c_str()))
      strlcpy(ts.units, web.arg("units").c_str(), sizeof(ts.units));
    saveConfig();
    saveTypeSettings(cfg.gaugeType, ts);
    lastMsgMs = 0; lastMsgHadValue = false; msgCount = 0; omError = "";
    if (cfg.source == SRC_OPENMETEO) { client.disconnect(); askOpenMeteoSoon(); }
    else connectMqtt();
    sendStatus();
  });

  onAuth("/leds", []() {                  // saved straight away
    if (web.hasArg("rise")) strlcpy(ts.risingLeds,  web.arg("rise").c_str(), sizeof(ts.risingLeds));
    if (web.hasArg("fall")) strlcpy(ts.fallingLeds, web.arg("fall").c_str(), sizeof(ts.fallingLeds));
    if (web.hasArg("rise") || web.hasArg("fall")) showWordsUntil = millis() + 8000;
    if (web.hasArg("led0")) {
      ts.led0Bearing = normDeg(web.arg("led0").toFloat());
      float v = degToValue(90);              // 3 o'clock: pointer and LED side by side
      queueTest({ v });
      markerLed = valueToLed(v);
      markerUntil = millis() + 12000;        // covers the pause before the move, then 8 s
    }
    saveTypeSettings(cfg.gaugeType, ts);
    ledsDirty = true;
    sendStatus();
  });

  onAuth("/led0", []() {                  // v18 Find LED 0: show, nudge, set
    if (web.hasArg("set") && !isnan(led0Aim)) {
      ts.led0Bearing = normDeg(led0Aim);
      saveTypeSettings(cfg.gaugeType, ts);
      led0Aim = NAN; finderLed = -1; endTest();
      ledsDirty = true;
      sendStatus();
      return;
    }
    if (web.hasArg("show") || isnan(led0Aim)) led0Aim = ts.led0Bearing;
    if (web.hasArg("d")) led0Aim = normDeg(led0Aim + constrain(web.arg("d").toFloat(), -45.0f, 45.0f));
    testMode = true; testSinceMs = millis(); testCount = 0;   // hold the pointer here, not on the feed
    finderLed = 0; finderUntil = millis() + 120000;           // LED 0 red for 2 minutes
    powerCoils();
    if (P().full360) moveToSteps(valueToSteps(led0Aim));
    else { float b = led0Aim > 180 ? led0Aim - 360 : led0Aim; moveToSteps(lround(b * stepsPerDegree)); }
    ledsDirty = true;
    sendStatus();
  });

  onAuth("/led", []() {
    finderLed = constrain(web.arg("n").toInt(), 0, NUM_LEDS - 1);
    finderUntil = millis() + 5000;
    ledsDirty = true;
    sendStatus();
  });

  onAuth("/name", []() {                   // saved, then restarts under the new name
    strlcpy(cfg.location, locationSlug(web.arg("n").c_str()).c_str(), sizeof(cfg.location));
    saveConfig();
    JsonDocument d;
    d["host"] = hostName();
    String out; serializeJson(d, out);
    web.send(200, "application/json", out);
    delay(300);
    ESP.restart();
  });

  onAuth("/type", []() {
    int t = web.arg("t").toInt();
    web.send(200, "application/json", "{}");
    if (t >= 0 && t < G_COUNT && t != cfg.gaugeType) {
      cfg.gaugeType = t;
      saveConfig();
      delay(300);
      ESP.restart();
    }
  });

  onAuth("/web", []() {                   // settings page: always on, or closes 10 min after last use
    if (web.hasArg("a")) { cfg.webAlways = web.arg("a").toInt() ? 1 : 0; saveConfig(); }
    webOffAt = millis() + webOpenMs;
    sendStatus();
  });

  onAuth("/ha", []() {                    // Home Assistant: saved straight away, then reconnects
    if (web.hasArg("on")) cfg.haOn = web.arg("on").toInt() ? 1 : 0;
    if (web.hasArg("server")) strlcpy(cfg.haServer, web.arg("server").c_str(), sizeof(cfg.haServer));
    if (web.hasArg("port")) { cfg.haPort = web.arg("port").toInt(); if (cfg.haPort <= 0) cfg.haPort = 1883; }
    if (web.hasArg("user")) strlcpy(cfg.haUser, web.arg("user").c_str(), sizeof(cfg.haUser));
    if (web.hasArg("pass")) {
      if (web.arg("pass") == "-") cfg.haPass[0] = 0;
      else if (web.arg("pass").length()) strlcpy(cfg.haPass, web.arg("pass").c_str(), sizeof(cfg.haPass));
    }
    if (web.hasArg("prefix")) setHaPrefix(web.arg("prefix").c_str());
    saveConfig();
    if (ha.connected()) { ha.publish((haBase + "/status").c_str(), "offline", true); }
    haBase = String(cfg.haPrefix) + "opengauge/" + deviceId;   // new prefix takes effect on reconnect
    haConfigure();
    sendStatus();
  });

  onAuth("/rose", []() { startRose(); sendStatus(); });   // wind rose, as for a double-tap

  onAuth("/fw", []() {                    // firmware: check GitHub now, or install the newer version
    if (web.hasArg("install")) fwInstallReq = true;
    else fwCheck();
    sendStatus();
  });

  onAuth("/pass", []() {                  // gauge password: set or remove, then restart (OTA picks it up)
    if (web.hasArg("clear")) cfg.otaPass[0] = 0;
    else if (web.hasArg("n") && web.arg("n").length()) strlcpy(cfg.otaPass, web.arg("n").c_str(), sizeof(cfg.otaPass));
    else { web.send(400, "application/json", "{}"); return; }
    saveConfig();
    web.send(200, "application/json", "{}");
    delay(300);
    ESP.restart();
  });

  openWeb();
  // Bonjour / LAN scanners show "Open Gauge Wind direction xxxx" rather than a bare hostname
  MDNS.setInstanceName("Open Gauge " + String(P().title) + " " + deviceId);
  MDNS.addService("http", "tcp", 80);
  MDNS.addServiceTxt("http", "tcp", "gauge", P().name);
}

// Called from loop() when the pointer is idle: visit queued test points
void serviceTests() {
  if (!testMode) return;
  if (millis() - testSinceMs > testTimeoutMs) { endTest(); return; }
  if (testCount == 0) return;
  if (testDwellUntil == 0) { testDwellUntil = millis() + 1500; return; }   // pause to look
  if ((long)(millis() - testDwellUntil) < 0) return;
  float v = testQueue[0];
  for (int i = 1; i < testCount; i++) testQueue[i - 1] = testQueue[i];
  testCount--;
  testDwellUntil = 0;
  powerCoils();
  moveToSteps(valueToSteps(v));
}

// ===========================================================================
// SETUP
// ===========================================================================
void setup() {
  pinMode(LED_PWR_PIN, OUTPUT);
  digitalWrite(LED_PWR_PIN, HIGH);         // LED power on (controller board)
  delay(10);                               // let the LED supply settle before the first data
  Serial.begin(115200);
  strip.begin();
  strip.setBrightness(255);                // backlight is dimmed per LED instead
  STATUS_STARTED;
  Serial.println("\nOpen Gauges");

  char idBuf[5];
  snprintf(idBuf, sizeof(idBuf), "%04x", (uint16_t)(ESP.getEfuseMac() >> 32));
  deviceId = idBuf;

  pinMode(HALL_PWR, OUTPUT);
  hallPower(false);
  setupTap();
  loadConfig();

  // The C3 Super Mini's tiny antenna (and its power supply) cope better at low power
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t) { WiFi.setTxPower(WIFI_POWER_8_5dBm); }, ARDUINO_EVENT_WIFI_STA_START);
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t) { WiFi.setTxPower(WIFI_POWER_8_5dBm); }, ARDUINO_EVENT_WIFI_AP_START);
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t) { netChanged = true; }, ARDUINO_EVENT_WIFI_STA_GOT_IP);

  bool forceSetup = setupButtonHeld();     // red ring = the moment to hold BOOT
  connectWiFi(forceSetup);
  Serial.printf("Gauge: %s\n", P().title);
  setupOTA();
  setupWeb();
  haBase = String(cfg.haPrefix) + "opengauge/" + deviceId;
  ha.setBufferSize(1536);                  // discovery messages are longer than PubSubClient's 256
  ha.setCallback(haCallback);
  haConfigure();

  // Home, measure one turn, park at 12 o'clock
  STATUS_HOMING;
  homeGauge(true, true);
  lastRehomeMs = millis();

  // Self-test
  STATUS_SELFTEST;
  if (P().full360) {
    delay(2000);                           // at North: check it against the N mark
    runToPosition(valueToSteps(180)); delay(1000);
    runToPosition(valueToSteps(0));
  } else {
    const float pts[3] = { minVal(), maxVal(), topValue() };
    for (float v : pts) {
      if (P().extra == EX_DAYMAX) { markerLed = valueToLed(v); updateLeds(); }   // LED should sit beside the pointer
      runToPosition(valueToSteps(v));
      delay(P().extra == EX_DAYMAX ? 1500 : 1000);
    }
    markerLed = -1;
  }

  // Clock: dusk, trend history, day's maximum
  configTzTime(cfg.tz, "pool.ntp.org", "time.google.com");
  for (int t = 0; t < 20 && time(nullptr) < 1700000000; t++) delay(500);
  if (P().extra == EX_TREND)  { loadHistory(); slotStartMs = millis(); }
  if (P().extra == EX_DAYMAX) loadDayMax();

  client.setBufferSize(4096);              // weeWX loop packets are bigger than the default
  client.setSocketTimeout(5);              // a failed connect doesn't hold everything up for long
  client.setCallback(mqttCallback);
  connectMqtt();
  omNextMs = millis() + 2000 + random(20000);    // first Open-Meteo request soon after start-up
  if (cfg.source == SRC_OPENMETEO) Serial.println("Data: Open-Meteo (modelled, every 15 min)");

  backlightOn = !backlightOn;              // force the first update
  updateBacklightState();
  updateLeds();
  Serial.printf("Ready. Settings page: http://%s.local  or  http://%s\n",
                netName.c_str(), WiFi.localIP().toString().c_str());
}

// Light following the pointer: redraw when it has moved, at most every 50 ms
// (a redraw takes ~3 ms, short enough not to upset the stepping)
void followPointer() {
  static long lastPos = -2147483647L;
  static unsigned long lastMs = 0;
  if (!cfg.bandFollow || cfg.bandWidth >= NUM_LEDS) return;
  const bool previewing = tintPreviewUntil && (long)(millis() - tintPreviewUntil) < 0;
  if (!backlightOn && !previewing) return;
  long pos = stepper.currentPosition();
  if (pos == lastPos || millis() - lastMs < 50) return;
  lastPos = pos; lastMs = millis();
  stepper.run();
  updateLeds();
}

// ===========================================================================
// LOOP — while the pointer moves, do nothing but step (smooth motion)
// ===========================================================================
void loop() {
  if (stepper.distanceToGo() != 0) { stepper.run(); followPointer(); return; }
  if (continueMove()) return;
  followPointer();

  if (coilsOn) { stepper.disableOutputs(); coilsOn = false; }   // motor stays cool; gearbox holds

  static unsigned long lastNet = 0;
  if (millis() - lastNet >= 50) {
    lastNet = millis();
    serviceWiFi();
    if (WiFi.status() == WL_CONNECTED) ArduinoOTA.handle();
    serviceMqtt();
    serviceHA();
    serviceOpenMeteo();
    serviceFirmware();
    if (webOn) {
      web.handleClient();
      if (!cfg.webAlways && (long)(millis() - webOffAt) > 0 && !testMode) {
        web.stop(); webOn = false;
        Serial.println("Settings page closed (double-tap, press BOOT or restart to open it again)");
      }
    }
    static unsigned long lastTapMs = 0;
    if (accOK && millis() - lastTapMs >= 100) {
      lastTapMs = millis();
      if (doubleTapped()) {
        if (!webOn) { openWeb(); Serial.println("Double-tap: settings page open"); }
        if (cfg.gaugeType == G_WINDDIR) startRose();
        else if (!backlightOn) { tapLightUntil = millis() + 60000; ledsDirty = true; Serial.println("Double-tap: backlight on for a minute"); }
      }
    }
  }

  if (P().extra == EX_TREND) updateHistorySlot();

  static unsigned long lastMinute = 0;
  if (millis() - lastMinute > 30000) {
    lastMinute = millis();
    updateBacklightState();
    if (P().extra == EX_DAYMAX) checkNewDay();
  }

  if (finderLed >= 0 && (long)(millis() - finderUntil) > 0) { finderLed = -1; ledsDirty = true; }
  if (markerUntil && (long)(millis() - markerUntil) > 0) { markerUntil = 0; markerLed = -1; ledsDirty = true; }
  if (showWordsUntil && (long)(millis() - showWordsUntil) > 0) { showWordsUntil = 0; ledsDirty = true; }
  if (tintPreviewUntil && (long)(millis() - tintPreviewUntil) > 0) { tintPreviewUntil = 0; ledsDirty = true; }
  if (roseUntil && (long)(millis() - roseUntil) > 0) { roseUntil = 0; ledsDirty = true; }
  if (tapLightUntil && (long)(millis() - tapLightUntil) > 0) { tapLightUntil = 0; ledsDirty = true; }
  roseSample();

  static unsigned long lastLed = 0;
  if (ledsDirty || ((roseShowing() || (P().extra == EX_TREND && trendFast)) && millis() - lastLed > 30)) {
    lastLed = millis(); ledsDirty = false;
    updateLeds();
  }

  if (rehomeRequested || millis() - lastRehomeMs > (homed ? rehomeIntervalMs : rehomeRetryMs)) {
    rehomeRequested = false;
    rehome();
    lastRehomeMs = millis();
  }

  serviceTests();

  // BOOT pressed while running: open the settings page again (ring flashes cyan)
  static unsigned long bootDownMs = 0;
  if (digitalRead(SETUP_BTN_PIN) == LOW) {
    if (!bootDownMs) bootDownMs = millis();
    else if (bootDownMs != 1 && millis() - bootDownMs > 100) {
      bootDownMs = 1;
      openWeb();
      STATUS_SETUP; delay(600); ledsDirty = true;
    }
  } else bootDownMs = 0;

  // Follow the feed
  const Profile& p = P();
  if (!testMode && !isnan(currentVal)) {
    float change = p.full360 ? fabsf(angleDiff(currentVal, shownVal)) : fabsf(currentVal - shownVal);
    if (isnan(shownVal) || change >= p.deadband) {
      powerCoils();
      moveToSteps(valueToSteps(currentVal));
      shownVal = currentVal;
    }
  }

  stepper.run();
}
