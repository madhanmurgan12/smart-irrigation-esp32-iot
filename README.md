# Smart Irrigation – ESP32 IoT Soil-Moisture Controller

**Full title:** IoT-Based Smart Irrigation System with Real-Time Voltage and Current Monitoring Using ESP32
**Course:** Internet of Things Laboratory (EC2601-1), Department of Electronics & Communication Engineering (Advanced Communication Technology), NMAM Institute of Technology, Nitte, November 2025.
**Team:** K. Shreyas Rao, Madhan V. Murgan, Madhava D. Kamath, Manjunatha P.

An ESP32-based automatic irrigation system. It reads soil moisture, supply voltage and pump current, switches a water pump through a relay, shows live data in the Blynk app and logs every reading to Google Sheets.

## Features
- **Automatic watering:** the pump turns ON when soil moisture is at or below 40 % and OFF above it (after a 5 s start-up delay).
- **Manual override:** a Blynk button on virtual pin V0 switches the pump from the phone.
- **Live dashboard (Blynk):** soil %, raw soil ADC, voltage, current, total pump run-time and pump status on V1–V6.
- **Cloud logging:** every 30 s the ESP32 POSTs a JSON record (soil raw/%, voltage, current, pump state, run-time) to a Google Apps Script web app that appends it to a Google Sheet.
- **Pump run-time counter:** total seconds the pump has been ON.

## Hardware
| Part | ESP32 pin |
|---|---|
| Soil moisture sensor (analog) | GPIO 35 |
| Voltage sensor | GPIO 34 |
| ACS712-5A current sensor | GPIO 32 |
| Relay module (active-low) | GPIO 25 |

Soil calibration in the code: dry = 3050, wet = 2150 (raw ADC). Re-calibrate for your sensor.

## Setup
1. Install the Arduino IDE with ESP32 board support and the **Blynk** library.
2. In `firmware/smart_irrigation/`, copy `secrets.h.example` to `secrets.h` and fill in your Blynk template ID and auth token, Wi-Fi name and password, and your Google Apps Script URL.
3. Open `smart_irrigation.ino`, select your ESP32 board and upload.
4. Create the Blynk template with a button on V0 and widgets on V1–V6.

`secrets.h` is git-ignored, so your credentials are never committed.

## Documentation
The full project report (methodology, block and circuit diagrams, Blynk virtual-pin table, results and discussion) is in [`docs/IoT_Smart_Irrigation_Report.pdf`](docs/IoT_Smart_Irrigation_Report.pdf).

## Repository layout
```
firmware/smart_irrigation/   ESP32 sketch (+ secrets.h.example)
docs/                        project report (PDF)
```

## Notes
- As noted in the report, the voltage reading in the code is the sensor's scaled output; multiply by 5 for the actual supply voltage with a 5:1 divider module, and the voltage sensor still needs better calibration.
- The Google Apps Script that receives the POST is not included in this repo.
- The ACS712 conversion assumes the sensor output is divided down to the ESP32's 3.3 V ADC range; check your wiring before trusting the current value.
