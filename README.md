# ESP32_Smart_Home_Energy_Meter

ESP32-based smart home energy meter simulated in Wokwi with a 16x2 I2C LCD display, overload LED/buzzer alarm, cumulative kWh tracking, and 5-field ThingSpeak cloud telemetry.

## Overview

A potentiometer on `GPIO 34` (`ADC1`) simulates the analog output of a current sensor (such as an ACS712 or SCT-013) on a `230 V` AC line (`0.00 A` to `15.00 A`). The ESP32 calculates active power (`W`), integrates cumulative energy (`kWh`), estimates electricity cost (`Rs`), triggers an audible and visual alarm above `2500 W`, and sends telemetry to ThingSpeak every 16 seconds.

- **Live Simulation:** [Open in Wokwi](https://wokwi.com/projects/483893991383301121)
- **Hardware / Simulator:** ESP32 DevKit C v4, potentiometer, 16x2 I2C LCD (`0x27`), red LED, 220 Ω resistor, piezo buzzer
- **Cloud Platform:** ThingSpeak (5-field REST API logging)

## Features

- 20-sample averaged ADC current reading (`GPIO 34`) compatible with Wi-Fi
- Real-time calculation of active power (`W`), cumulative energy (`kWh`), and estimated cost (`Rs 6.50/kWh`)
- Rotating 16x2 I2C LCD pages for normal load and dedicated `!! OVERLOAD !!` alert view
- Visual red LED (`GPIO 2`) and piezo buzzer (`GPIO 15`) alarm above `2500 W`
- 5-field ThingSpeak cloud updates every 16 seconds (respecting the 15-second free-tier interval)
- API key placeholder kept in public source and simulation links

## Wiring

| Component Pin | ESP32 Pin | Purpose |
| :--- | :--- | :--- |
| Potentiometer `VCC` | `3V3` | `3.3 V` ADC reference |
| Potentiometer `GND` | `GND` | Common ground |
| Potentiometer `SIG` | `GPIO 34` (`D34`) | Simulated current sensor signal |
| 16x2 I2C LCD `VCC` | `5V` | Display power |
| 16x2 I2C LCD `GND` | `GND` | Common ground |
| 16x2 I2C LCD `SDA` | `GPIO 21` (`D21`) | I2C data |
| 16x2 I2C LCD `SCL` | `GPIO 22` (`D22`) | I2C clock |
| Red LED Anode (via `220 Ω` resistor) | `GPIO 2` (`D2`) | Overload visual indicator |
| Buzzer `+` (`2`) | `GPIO 15` (`D15`) | Overload audio alarm (`-` to `GND`) |

## ThingSpeak Channel Fields

- **Field 1:** Voltage (`V`)
- **Field 2:** Current (`A`)
- **Field 3:** Power (`W`)
- **Field 4:** Energy (`kWh`)
- **Field 5:** Overload Status (`0` = Normal, `1` = Overload)

## Repository Structure

```text
ESP32_Smart_Home_Energy_Meter/
├── sketch.ino      # ESP32 firmware (placeholder API key only)
├── diagram.json    # Wokwi circuit configuration
├── libraries.txt   # Wokwi library list (LiquidCrystal I2C)
├── docs/           # Wokwi and ThingSpeak dashboard screenshots
└── README.md
```

## Setup & Usage

1. Create a ThingSpeak channel with **Fields 1–5** enabled and copy your **Write API Key**.
2. Open `diagram.json`, `libraries.txt`, and `sketch.ino` in Wokwi (making sure **LiquidCrystal I2C** is installed in Library Manager).
3. Temporarily insert your Write API Key in `THINGSPEAK_API_KEY` and click **Start Simulation**.
4. Adjust the potentiometer to test both normal load and overload (`> 2500 W`), checking the LCD, buzzer, LED, Serial Monitor (`HTTP Status: 200`), and ThingSpeak **Private View** charts.

## Screenshots

![Wokwi Simulation](docs/wokwi-energy-meter.png)
![ThingSpeak Dashboard](docs/thingspeak-dashboard.png)

## Security Note

Live ThingSpeak Write API Keys are excluded from this repository. Replace `YOUR_THINGSPEAK_WRITE_API_KEY` locally while testing, and restore the placeholder before committing or saving public Wokwi links.
