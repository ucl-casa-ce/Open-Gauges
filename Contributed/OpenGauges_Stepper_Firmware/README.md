# Open Gauges: one firmware for every stepper gauge (beta)

*Part of the **Open Gauges** project: open, 3D-printable dials for live environmental data.*

One sketch runs all five stepper gauges: [wind direction](../OpenGauges_WindGauge_Stepper/), [wind speed](../OpenGauges_WindSpeedGauge_Stepper/), [air pressure](../OpenGauges_PressureGauge_Stepper/), [temperature](../OpenGauges_TemperatureGauge_Stepper/) and [daily rainfall](../OpenGauges_RainGauge_Stepper/). You choose which gauge it is from your phone, and set everything else there too. **There's nothing to edit in the code.**

> **Beta.** The per-gauge sketches in each gauge's `firmware/` folder still work and stay in place until this one has been tested on every gauge.

- **Set up from your phone:** Wi-Fi, gauge type, weather feed and location, on a setup page the gauge serves itself. No Wi-Fi passwords in the sketch.
- **Settings page while it runs:** backlight (on at dusk, on between set times, always on or always off; colour; full ring or just a section of it), weather feed with a live check that data is arriving, pointer tuning you can watch as you adjust, LED positions with an LED finder, and gauge type.
- **Install from your browser (experimental):** a [web installer](https://ucl-casa-ce.github.io/Open-Gauges/stepper/) puts the firmware on a gauge from Chrome or Edge, with no Arduino IDE. (From v13.)
- **Updates from GitHub:** the gauge checks for new versions once a day. Install one from its settings page or from Home Assistant, with no cable or IDE. (From v13.)
- **Double-tap (controller board):** on the wind direction gauge, the ring shows a **wind rose** for 10 seconds, even at night: where the wind has come from over the last 6 hours, blue for now and then and white for most of the time. On the other gauges, a double-tap lights the backlight for a minute when it's off. (From v14.)
- **Home Assistant:** the gauge adds itself through MQTT discovery, with its reading, backlight (on/off, brightness, colour), backlight mode, a re-home button and firmware updates. (From v13.) Simpler settings and a topic prefix for shared brokers. (From v16.)
- **Wireless updates (OTA):** after the first USB upload, upload over Wi-Fi from the Arduino IDE.
- **Optional gauge password:** one password protects the settings page and wireless uploads, and saved passwords are never shown on any page. (From v10.)
- **Never hangs on homing:** if the magnet isn't found the gauge carries on, shows a red warning LED and retries every hour. From v17 a hall sensor that flickers at the edge of the magnet can't upset it.
- **Rides out Wi-Fi drop-outs:** if the Wi-Fi goes (a router restart, say), the gauge keeps asking to rejoin, then reconnects to its feed by itself. If a feed goes quiet for 15 minutes it reconnects to that too. After 10 minutes with no Wi-Fi at all it restarts.
- **Works straight away:** the feed is filled in with a live demo station, so a new gauge moves as soon as it's online. Swap in your own feed when you're ready.
- **No weather station? Use Open-Meteo:** free modelled weather data for your location, with no account or key. See [No weather station: Open-Meteo](#no-weather-station-open-meteo).

## Hardware

Exactly the same as the individual gauges: ESP32-C3 Super Mini, 28BYJ-48 stepper on a ULN2003 driver, KY-003 hall sensor with a 5 mm magnet, and a WS2812B strip. See the [wiring diagram](../OpenGauges_WindGauge_Stepper/docs/Wiring_ESP32C3.png).

| ESP32-C3 Super Mini | Connects to |
|---|---|
| GPIO4 / GPIO3 / GPIO1 / GPIO0 | ULN2003 IN1 / IN2 / IN3 / IN4 |
| GPIO7 | KY-003 S |
| GPIO5 (optional) | KY-003 + (powers the sensor only while homing; or use 5V) |
| GPIO10 | WS2812B DIN |
| 5V | ULN2003 +, KY-003 +, LED 5V |
| GND | all grounds |
| BOOT button (GPIO9, on the board) | opens the setup and settings pages |

## Web installer (experimental)

The quickest way to get the firmware onto a gauge: open **[the web installer](https://ucl-casa-ce.github.io/Open-Gauges/stepper/)** in Chrome or Edge on a computer, plug the gauge in by USB, press **Connect**, then **Install**. You don't need the Arduino IDE, libraries or any settings, and later versions install from the gauge's settings page.

> **Experimental.** The web installer is new and hasn't been tested on every computer and board. If it doesn't work for you, use the Arduino IDE as below.

## Uploading (first time, by USB)

1. **Libraries** (Library Manager): AccelStepper, PubSubClient, ArduinoJson (v7), Adafruit NeoPixel, and **WiFiManager by tzapu** (2.0.17 or later). Several libraries have similar names: it must be the one by tzapu.
2. **Tools menu:** Board "ESP32C3 Dev Module", USB CDC On Boot "Enabled".
3. **Partition Scheme:** **"Minimal SPIFFS (1.9MB APP with OTA)"**. From v10 the sketch no longer fits the default scheme (the IDE stops with *Sketch too big* / *text section exceeds available space*), so this setting is needed. Your saved settings are kept when you change it. If you change the scheme on a gauge that is already running, upload over USB that once; wireless updates work as before afterwards. Don't use "Huge APP": it has no room for wireless updates.
4. Open [`firmware/OpenGauges_ESP32C3/OpenGauges_ESP32C3.ino`](firmware/OpenGauges_ESP32C3/OpenGauges_ESP32C3.ino) and upload.
   From v13 the sketch folder also holds `github_ca.h` (the certificates for the GitHub update check). It opens as a second tab: keep the folder together.

## First start: the setup page

The ring turns **cyan** and the gauge makes its own Wi-Fi network, **`OpenGauge-xxxx`** (password `opengauge`). Join it on your phone and the setup page should pop up by itself. Tap **Configure WiFi**, then follow the steps below.

> **If the setup page doesn't pop up** (common on iPhones): stay joined to `OpenGauge-xxxx`, open Safari or Chrome and go to **`http://192.168.4.1`**. Type the `http://` in full, as the page won't load over https.
>
> - **Still nothing?** Turn off **mobile data** for a moment. The gauge's network has no internet, so the phone quietly sends the browser over 4G/5G instead.
> - **On Android**, if it asks whether to stay on a network with no internet, tap **Keep** / **Use network as is**.
> - **If the gauge opened setup because it couldn't find its saved Wi-Fi**, the page only stays up for **3 minutes**. If the network disappears, restart the gauge and join again.


1. Pick your Wi-Fi network and type its password.
2. **Which gauge is this?** Choosing the type fills in that gauge's feed topic and units, and shows the address of the gauge's settings page (e.g. `http://opengauge-winddirection.local`). Note it down.
   - **Name for this gauge** (optional): only needed if you have two or more of the same gauge on one Wi-Fi. A short name such as `kitchen` is added to the address: `http://opengauge-winddirection-kitchen.local`. The whole name can be 32 characters at most, so keep it to about 8 letters on a wind direction gauge.
3. **Weather data:** where the readings come from: *A weather station (MQTT)* or *No station: Open-Meteo*.
   - For a station: MQTT server, port, optional username and password, topic, and the units of a key with no units in its name. Leave the demo values in to start with if you like.
   - For Open-Meteo there's nothing else to fill in apart from the location.
4. **Location:** latitude and longitude, for Open-Meteo and for switching the backlight on at dusk.
   - **Gauge password** (optional, from v10): protects the settings page (sign in with user name `gauge`) and wireless uploads. Leave it blank for none.
5. **Save.** The gauge joins your Wi-Fi, restarts once under its new name, homes, runs its self-test and starts showing live data.

<!-- Setup page screenshots to add (from a phone): images/setup_menu.png (the opening menu),
     images/setup_wifi.png (Configure WiFi with the gauge type and feed fields), images/setup_saved.png -->

The gauge won't run until a type is chosen, so a gauge with no type always opens the setup page.

## The settings page

With your phone on the same Wi-Fi, browse to **`http://opengauge-<type>.local`**, for example `http://opengauge-winddirection.local`. If `.local` addresses don't work on your phone (some Android phones), use the gauge's IP address, which the Serial Monitor shows at start-up, or find it in your router's device list.

### Finding your gauge on the network

Each gauge's network name is set by its type:

| Gauge | Settings page | Router / LAN scan / Arduino IDE port | Bonjour name | Setup network (BOOT held) |
|---|---|---|---|---|
| Wind direction | `http://opengauge-winddirection.local` | `opengauge-winddirection` | Open Gauge Wind direction xxxx | `OpenGauge-Wind-xxxx` |
| Wind speed | `http://opengauge-windspeed.local` | `opengauge-windspeed` | Open Gauge Wind speed xxxx | `OpenGauge-Speed-xxxx` |
| Air pressure | `http://opengauge-pressure.local` | `opengauge-pressure` | Open Gauge Air pressure xxxx | `OpenGauge-Pressure-xxxx` |
| Temperature | `http://opengauge-temperature.local` | `opengauge-temperature` | Open Gauge Temperature xxxx | `OpenGauge-Temp-xxxx` |
| Daily rainfall | `http://opengauge-rainfall.local` | `opengauge-rainfall` | Open Gauge Daily rainfall xxxx | `OpenGauge-Rain-xxxx` |

`xxxx` is a four-character code from the gauge's chip (e.g. `a3f0`). It's only in the setup network's name, so you can tell gauges apart in your phone's Wi-Fi list. A new gauge with no type chosen yet makes `OpenGauge-xxxx`. Changing the type changes the name, so a gauge switched from wind speed to temperature becomes `opengauge-temperature`.

**Two or more gauges of the same type** on one network: give each a name (setup page, or **Gauge name** on the settings page). The name goes on the end of the address, the router name and the Arduino IDE port: `opengauge-winddirection-kitchen`, `opengauge-winddirection-office`. If a gauge starts up and finds another gauge already using its name, it takes the next free one (`-2`, `-3`...) and its settings page says so. That fallback depends on which gauge starts first, so it can swap after a power cut: a name is the reliable fix. (From v9.)

If the address doesn't open:

- **Router or LAN scanner** (e.g. Fing, LanScan): look for `opengauge-…`. Scanners and routers can keep the name a device had when it first joined, so a gauge that joined before it had a type may still show unnamed for a while. Bonjour-aware scanners list it as *Open Gauge Wind direction xxxx*.
- **Mac:** `dns-sd -B _http._tcp local.` in Terminal lists every gauge on the network.
- **Serial Monitor** (115200 baud): the last line at start-up gives the address and IP.
- **Settings page closed?** From v10 the page is always on, unless you chose *Closes 10 minutes after last use* on it. In that case, double-tap the gauge (controller board) or press its BOOT button, and the ring flashes cyan. Before v10 the page only ran for 10 minutes after start-up.
- **Asked to sign in?** A gauge password is set: the user name is `gauge`.

<p>
<img src="images/settings_backlight.png" width="300" alt="Settings page: backlight">
<img src="images/settings_feed.png" width="300" alt="Settings page: weather feed with the live data check">
</p>

| Section | What it does |
|---|---|
| Backlight | on at dusk (until an off time), on between set times (from v11: pick an *On at* and *Off at* time, e.g. 07:00 to 23:00; times past midnight work too), always on or always off; location; brightness. Applies and saves straight away, and shows today's dusk time. From v2, colour sliders (live preview); from v5, which part of the ring is lit: the full ring or a section of it (centre and width sliders, live preview), for a pool of light and shadow across a front-lit dial. |
| Weather data | where the readings come from: a weather station (MQTT: server, port, username, password, topic and units) or Open-Meteo. Applies and saves straight away. The status line shows whether data is arriving: for a station, *not connected*, *connected but no messages on this topic*, *messages arriving but no reading found in them*, or *✓ data arriving*; for Open-Meteo, *✓ modelled data arriving* and how long ago it updated. |
| Pointer tuning | see below |
| LEDs | (from v18) **Find LED 0**: *Show LED 0* lights it red and points the pointer where the gauge thinks it is; nudge the pointer onto it and *Set LED 0 here*. Set the home offset first. (wind direction, from v14) **Show wind rose**, as for a double-tap; it uses the LED 0 position, so set that first. **LED finder** lights one LED red for 5 seconds. On pressure and temperature, set the **LED numbers beside RISING and FALLING**; *Apply & show* lights both sets so you can check them. On wind speed, set **where LED 0 sits** for the day's-max LED; *Apply & test* moves the pointer and lights the LED that should sit beside it. Saved straight away. |
| Gauge type | changes the type and restarts. Each type keeps its own feed and tuning. |
| Home Assistant | (from v13) on/off, and Home Assistant's MQTT broker. See [Home Assistant](#home-assistant). |
| Firmware | (from v13) the version this gauge runs, and whether a newer one is on GitHub. **Check for update**, and **Install** when there is one. See [Updates from GitHub](#updates-from-github). |
| Settings page & password | (from v10) keep the page **always on** (the default) or have it **close 10 minutes after last use**. Set, change or remove the **gauge password** (restarts the gauge). |

**Always on, by default (from v10).** The page runs over the home Wi-Fi connection the gauge already uses for its weather data, so leaving it on adds no radio signal. Only the setup network (`OpenGauge-xxxx`) broadcasts, and that only appears during setup. If you'd rather the page closed, choose *Closes 10 minutes after last use*. To open it again, double-tap the gauge (controller board, which has an accelerometer), press its **BOOT** button, or restart it: the ring flashes cyan. Before v10 the page always closed after 10 minutes.

**Who can open it.** Only devices on the same Wi-Fi as the gauge, not the internet. With no password, anyone on your Wi-Fi can change the gauge's settings, so set a **gauge password** if guests or other people use your network. The password also protects wireless uploads. Pages are plain `http` on your home network, so the password keeps people out but isn't encryption: don't reuse an important password. Saved passwords (Wi-Fi, MQTT, gauge) are never shown on any page: a password box left blank keeps the saved one, and `-` removes it.

### Pointer tuning

<img src="images/settings_tuning.png" width="300" align="right" alt="Settings page: pointer tuning">

1. **Home offset:** how far the pointer turns on from the magnet to reach the top of the dial (12 o'clock). Type a value and press **Apply & home**: the gauge finds the magnet and turns on by that amount. If it stops left of the top, increase the offset. If it goes past, decrease it.
2. **Backlash:** the gearbox has a little play. **Apply & test** brings the pointer to the top from the left, pauses, then brings it from the right. If the second stop is to the right of the first, increase the backlash until they match. Too much does no harm.
3. **Ends of the scale** (not on the wind direction gauge): if the top is right but one end sits a degree or two off its mark, trim that end. The correction is full at that end and fades to nothing at the top.
4. The dial-check buttons and **Sweep** move the pointer to the marks, so you can check the whole scale.
5. Press **Save tuning**.

While you're tuning, the gauge ignores the feed. It goes back to live readings by itself after 10 minutes, or when you press **Back to live readings**.

<br clear="right">

### LEDs and gauge type

<p>
<img src="images/settings_leds.png" width="300" alt="Settings page: LED finder and the LEDs beside RISING and FALLING (pressure gauge)">
<img src="images/settings_type.png" width="300" alt="Settings page: gauge type">
</p>

## Wireless updates

Once the gauge is on your Wi-Fi it shows up in the Arduino IDE under **Tools → Port** as a network port, `opengauge-<type>` (see [Finding your gauge on the network](#finding-your-gauge-on-the-network)). Choose it and upload as normal; the ring fills green as the update goes in. The IDE asks for a password even if you didn't set one: type anything. If you set a gauge password (a "password for wireless uploads" before v10), use that.

An update goes into a spare slot in the flash and only takes over once it's complete and checked, so an interrupted upload leaves the old firmware running. Your settings aren't touched.

## Updates from GitHub

From v13 a gauge checks GitHub for a newer version once a day. You can also press **Check for update** on its settings page, under **Firmware**. When there is one, press **Install**. The ring fills green and the gauge restarts on the new version after about a minute. Your settings are kept. If the download fails, the old firmware carries on, so an update can't leave a gauge unusable.

- **Over https, checked:** the gauge downloads only from GitHub over https and checks GitHub's certificate. The firmware is the one published in this repository's [`docs/stepper`](../../docs/stepper/) folder.
- **The partition scheme matters:** updates need the "Minimal SPIFFS" partition scheme that v10 onwards already uses. A gauge first set up with the default scheme says so on the settings page. Install it once by USB or with the web installer and it updates normally from then on.
- **Home Assistant** shows the same update as a firmware entity, which you can install from there too.

### Publishing a new version (maintainers)

The web installer and the update check both read `docs/stepper/` in this repository (served by GitHub Pages from `main` / `docs`). To release a version:

1. Raise `FW_VERSION` at the top of the sketch.
2. In the Arduino IDE, with Partition Scheme **Minimal SPIFFS (1.9MB APP with OTA)**, choose **Sketch → Export Compiled Binary**. The sketch folder gets a `build/esp32.esp32.esp32c3/` folder.
3. Copy the build into `docs/stepper` with the script there, giving the build folder, the new version number and a one-line note:
   `sh docs/stepper/publish.sh Contributed/OpenGauges_Stepper_Firmware/firmware/OpenGauges_ESP32C3_v18/build/esp32.esp32.esp32c3 18 "What's new"`
   It copies the four parts (bootloader, partition table, boot_app0 and the app), and updates `ota.json` (version, size, notes) and `manifest.json`. It refuses a build that isn't Minimal SPIFFS. The installer writes the four parts separately rather than one merged image, so a gauge's saved Wi-Fi and settings survive unless you choose to erase.
4. The `build/` folder itself stays out of git (it's in `firmware/.gitignore`).
5. Commit and push. Gauges pick the new version up within a day, or straight away with **Check for update**. GitHub can take a few minutes to serve the new files.

## Home Assistant

From v13 a gauge can add itself to [Home Assistant](https://www.home-assistant.io/) through MQTT discovery. On the settings page, under **Home Assistant**:

1. Choose **On**.
2. **MQTT broker:** if you use Home Assistant's **Mosquitto broker** add-on (the usual set-up), enter the Home Assistant machine's IP address, port 1883, and the username and password of a Home Assistant user. Leave the broker blank only if the gauge's weather feed already comes from the broker Home Assistant uses.
3. Press **Save Home Assistant**. The status line shows **✓ Connected** once it's in, and the line under it shows where the gauge publishes and which discovery prefix Home Assistant needs (`homeassistant`, the default, unless you set a prefix below).

The username and password typed here are always used (from v16), even with the broker left blank. With no broker and no username, the gauge uses the weather feed's broker and login. A blank broker always uses the weather feed's port too: to use a different port, enter the broker.

**Advanced: a shared broker** (from v15). Some shared brokers, such as a university's, only let your login publish under your own area, e.g. `personal/yourname/`. The broker accepts the connection but quietly drops anything published elsewhere, so the gauge shows **✓ Connected** but never turns up in Home Assistant. Open **Advanced** under Home Assistant on the settings page and set the **topic prefix** to your area. The gauge then uses `<prefix>opengauge/<id>/…` for its state and commands and `<prefix>homeassistant/…` for discovery. In Home Assistant, open the MQTT integration's **Configure MQTT options** and set the **discovery prefix** to the one the settings page shows (e.g. `personal/yourname/homeassistant`). Set the birth and will message topics to that plus `/status` too, so the gauge re-announces itself when Home Assistant restarts. This also keeps other people's devices on the shared broker out of your Home Assistant.

The gauge appears under **Settings → Devices & services → MQTT** as *Open Gauge <type>*, with:

| Entity | What it does |
|---|---|
| Reading | the value the gauge is showing, in the gauge's units |
| Backlight | a light: on/off, brightness and colour. Turning it on or off sets the backlight to *Always on* or *Always off*. |
| Backlight mode | *On at dusk*, *On between set times*, *Always on* or *Always off*: use it to go back to a schedule |
| Re-home pointer | re-homes the pointer and runs the self-test |
| Firmware | shows when a newer version is on GitHub, and installs it |

Changes made in Home Assistant are saved on the gauge, just like changes on the settings page. If the gauge goes offline, its entities show as *unavailable*. MQTT discovery is on by default in Home Assistant's MQTT integration. If nothing appears, check it's on there.

## Changing settings that are only on the setup page

To change the Wi-Fi network, hold **BOOT** while the ring is **red** at power-up. The setup page opens with your current settings. From v10 the saved passwords are left blank rather than shown: retype the Wi-Fi password when you pick a network, and leave the MQTT and gauge password boxes blank to keep them. The gauge password can also be changed on the settings page.

If the saved Wi-Fi can't be found at start-up, the setup page opens by itself for 3 minutes. If no one uses it, the gauge goes back to trying the saved network and never reboots in a loop.

## No weather station: Open-Meteo

If you don't have a station, choose **No station: Open-Meteo** under *Weather data* on the setup or settings page, and make sure the gauge's location is set. The gauge then gets its readings from [Open-Meteo](https://open-meteo.com/), a free, open-source weather service. There's no account, key or sign-up.

**This is modelled data for your location, not measurements.** Open-Meteo works out the weather at your latitude and longitude from national weather models. Its current conditions come in 15-minute steps, and the models behind them are rerun regularly with fresh observations: in the UK and Ireland, the Met Office's 2 km UKV model is rerun every hour. It's a good picture of the weather where you are, but it can differ from what's happening outside, and short gusts and passing showers are smoothed out. The settings page shows *modelled (Open-Meteo)* next to the reading, so it's always clear.

| Gauge | Open-Meteo value |
|---|---|
| Wind direction | wind direction at 10 m |
| Wind speed | wind gusts at 10 m (the day's-max LED still works) |
| Air pressure | pressure at mean sea level (the 3-hour trend still works) |
| Temperature | temperature at 2 m (the 3-hour trend still works) |
| Daily rainfall | today's rain so far, added up from each hour since midnight. Forecast rain for later in the day isn't counted. |

**Staying within the free limits.** The gauge checks every 15 minutes, to match the 15-minute steps, which is about 100 requests a day. Open-Meteo's free service is for non-commercial use, up to 10,000 requests a day. A small random delay stops gauges all asking at the same moment. If a request fails, the gauge waits longer each time before trying again, and waits at least 30 minutes if Open-Meteo says it's being asked too often. The limit is counted per internet connection, so a house or classroom full of gauges is still well inside it.

Weather data by [Open-Meteo.com](https://open-meteo.com/), licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

## What each gauge does

With a weather station, the gauge reads these from its feed:

| Gauge | Scale | Feed (JSON keys tried, best first) | Extra |
|---|---|---|---|
| Wind direction | full 360°, shortest way round | `winddir1min` (1-minute average), `windDir`, `wind_dir`, or a plain number | ignores calm (no direction) |
| Wind speed | 0–40 mph, 20 at the top | `windgust1min`, `windGust_mph/_kph/_mps/_knot`, `windGust`, or a plain number | red LED beside today's highest gust, reset at midnight |
| Air pressure | 950–1050 hPa, 1000 at the top | `barometer_mbar/_hPa/_inHg`, `barometer`, `pressure…` (inHg is spotted automatically) | 3-hour trend lights RISING (green) or FALLING (amber); pulses for a rapid change |
| Temperature | −10 to 40 °C, 15 at the top | `outTemp_C`, `outTemp_F`, `outTemp`, `temperature…` | 3-hour trend lights RISING (amber) or FALLING (blue) |
| Daily rainfall | 0–50 mm, stretched at the low end, 17 at the top | `dayRain_mm/_cm/_in`, `dayRain` | the station resets it at midnight |

A topic carrying just a number also works. Its units come from how the topic name ends, e.g. `…/dayRain_cm`, `…/outTemp_F`, `…/gust_kph`.

## Start-up colours

| Ring | Stage |
|---|---|
| Red | started (hold BOOT now for the setup page) |
| Cyan | setup page open |
| Blue | connecting to Wi-Fi |
| Yellow | homing and measuring one turn |
| Purple | self-test sweep |
| White (or dark) | ready |
| Green, filling | wireless update |

LED 0 (at the gap at the bottom) stays dim red if homing failed.

## Licence

Firmware: [MIT](firmware/LICENSE).

## Credits

Designed and built by **Andy Hudson-Smith**, [digitalurban.org](https://www.digitalurban.org).
