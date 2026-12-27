<div align="center">

# Porch Light Controller

**An ESP32-C3 board that switches my porch light on at sunset and off at dawn.**

![MCU](https://img.shields.io/badge/MCU-ESP32--C3-E7352C?logo=espressif&logoColor=white)
![Framework](https://img.shields.io/badge/framework-Arduino-00878F?logo=arduino&logoColor=white)
![Build](https://img.shields.io/badge/build-PlatformIO-F5822A?logo=platformio&logoColor=white)
![PCB](https://img.shields.io/badge/PCB-KiCad-314CB0?logo=kicad&logoColor=white)

<img src="docs/images/pcb.jpg" alt="Assembled porch light controller board with its override button" width="720">

</div>

My porch light drifts over time, getting out of sync. Probably because it's old. This is my attempt to IOT-ify it: a custom mains-powered board, plus firmware that gets the time from NTP and the sun times from the internet.

## Features

- **Follows the sun.** Sun times for your location are fetched daily from [sunrise-sunset.org](https://sunrise-sunset.org).
- **Custom times.** Either end of the schedule can be a fixed time instead.
- **Temporary override.** A physical button or the web page turns the light on for a set time (10 minutes by default). Trigger it again to cancel.
- **Web dashboard** at `http://porchlight.local`, with no app or cloud account.
- **Wireless firmware updates** with [ElegantOTA](https://github.com/ayushsharma82/ElegantOTA), from the browser or straight from PlatformIO.
- **Handles dropouts.** It reconnects to WiFi by itself, and reuses the last known sun times if a fetch fails.

## Dashboard

<div align="center">
<img src="docs/images/dashboard.png" alt="Web dashboard with manual control and schedule settings" width="320">
</div>

The light is on whenever the schedule **or** the override says so, which means the override can't turn it off during scheduled hours. "Sunrise" is actually first light, so the light goes off a bit before the sun is up.

Settings are kept in RAM: after a power cut or reboot, the schedule goes back to sunset/sunrise and the override to 10 minutes.

## Getting started

You'll need [PlatformIO](https://platformio.org/install/cli) and a 2.4 GHz WiFi network.

### 1. Add your secrets

The firmware expects two files that are ignored by git.

`fw/include/secrets.h`

```cpp
#ifndef SECRETS_H
#define SECRETS_H

extern const char *WIFI_SSID;
extern const char *WIFI_PASSWORD;
extern const char *LAT_LONG_API_PARAM;

#endif
```

`fw/src/secrets.cpp`

```cpp
#include "secrets.h"

const char *WIFI_SSID = "your-network";
const char *WIFI_PASSWORD = "your-password";
const char *LAT_LONG_API_PARAM = "&lat=0.000000&lng=0.000000"; // your coordinates
```

### 2. Set your timezone

It defaults to North American Eastern time. To change it, edit `tz_info` in [`fw/src/Schedule.cpp`](fw/src/Schedule.cpp) to your [POSIX timezone string](https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv).

### 3. Flash over USB

The first flash has to be over USB.

> [!WARNING]
> Disconnect mains and remove the **J3** jumper before plugging in USB. J3 ties the ESP32's 5V pin to the board's 3.3V rail, so leaving it on puts USB's 5V on that rail. Refit it to run from mains.

```sh
cd fw
pio run -e esp32-c3-devkitm-1 -t upload
pio device monitor
```

### 4. Update over WiFi

After that, `ota` is the default environment:

```sh
pio run -t upload

# if porchlight.local doesn't resolve
pio run -t upload --upload-port <device-ip>
```

You can also upload a `firmware.bin` at `http://porchlight.local/update`.

> [!NOTE]
> The dashboard and update page have no login, so anyone on your network can use them. Don't expose the device to the internet.

## Hardware

> [!CAUTION]
> This board carries **mains voltage**, which can kill you or start a fire. It is a hobby project with no safety certification. Only build or install it if you're qualified to work on mains wiring, and never touch it while it's connected.

![Schematic](docs/images/schematic.png)

The AC and DC sides are kept apart, with a design rule enforcing at least 4 mm of clearance between mains and everything else.

| Ref | Part | Purpose |
| --- | --- | --- |
| U1 | ESP32-C3 SuperMini | Microcontroller and WiFi |
| PS1 | Mean Well IRM-03-3.3 | Mains to 3.3V supply |
| K1 | PRY2-3V-450-1A-EF | Relay that switches the light |
| Q1, R1 | PN2222A, 270 Ω | Relay driver |
| D1 | 1N4007 | Flyback diode |
| F1 | 0HAAL1000-02, 1 A slow blow | Fuse for the power supply (not the light) |
| RV1 | V150LA5P | Surge protection |
| C1 | 47 µF electrolytic, 4 mm diameter, 1.5 mm pitch | Supply smoothing |
| C2 | 0.1 µF ceramic, 0603 (1608 metric) | ESP32 decoupling |
| J1 | TE 1-2834011-3 | Mains terminal block |
| J2 | 2-pin header | Override button |
| J3 | 2-pin header | Power jumper, removed for USB |

> [!TIP]
> If your house has stranded wiring rather than solid core, crimp ferrules onto the wires before putting them in the terminal block (J1). They keep loose strands from splaying out, which could cause a poor connection or a short. Use ferrules that match your wire gauge and fit the terminal.

<details>
<summary><b>Wiring and pins</b></summary>
<br>

| J1 pin | Connection |
| --- | --- |
| 1 | Neutral |
| 2 | Live in |
| 3 | Switched live to the light |

| GPIO | Function |
| --- | --- |
| 0 | Override button, active low |
| 8 | Onboard LED, on when the light is on |
| 10 | Relay |

</details>

## Project layout

```
fw/     PlatformIO firmware
pcb/    KiCad schematic and board
docs/   README images
```

## Built with

[ESPAsyncWebServer](https://github.com/ESP32Async/ESPAsyncWebServer) · [ElegantOTA](https://github.com/ayushsharma82/ElegantOTA) · [ArduinoJson](https://github.com/bblanchon/ArduinoJson) · [pioarduino](https://github.com/pioarduino/platform-espressif32) · [Sunrise-Sunset API](https://sunrise-sunset.org/api)

## License

[MIT](LICENSE)
