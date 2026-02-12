# ESP8266 Cyber Clock

## Overview
ESP8266 cyber-style OLED dashboard with multiple display modes:
- digital time (NTP)
- binary/hex clock views
- system information
- matrix animation
- network scanner
- weather widget (OpenWeather)
- optional PC telemetry panel via Serial input

## Hardware
- ESP8266 board (NodeMCU/Wemos D1 mini class)
- SSD1306 OLED 128x64 over I2C (`0x3C`)
- 4 buttons (active low, `INPUT_PULLUP`)

## Button Mapping
- `GPIO14` (`D5`): mode switch
- `GPIO12` (`D6`): glitch effect toggle
- `GPIO13` (`D7`): sleep/deep sleep
- `GPIO0` (`D3`): force sync (time + weather)

## Dependencies
- `ESP8266WiFi`
- `WiFiUdp`
- `NTPClient`
- `ESP8266HTTPClient`
- `WiFiClient`
- `ArduinoJson`
- `Wire`
- `Adafruit GFX Library`
- `Adafruit SSD1306`

## Required Configuration
Update credentials in `ESP8266cyberClock.ino` before flashing:
- `ssid`
- `password`
- `weatherAPI`
- `weatherCity`
- `weatherCountry`

## PC Telemetry Format (optional)
Send one line to Serial (115200) in this format:

```text
CPU:23%*58C GPU:46% Mem:7.8/15.9GB 49% Bat:87%
```

The sketch parses this line and renders values in `PC_INTERFACE` mode.

## Build and Flash
1. Open `ESP8266cyberClock.ino` in Arduino IDE.
2. Select ESP8266 board and serial port.
3. Install all dependencies.
4. Flash and monitor serial output at `115200`.

## Notes
- Weather updates are periodic (every 10 minutes by default).
- Wi-Fi scanner mode rescans regularly and shows top nearby SSIDs.
- Sleep button triggers deep sleep path in current implementation.

## License
MIT. See `LICENSE`.
