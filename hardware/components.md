# Hardware Components

This document lists the principal hardware modules used in the ESP32-based
Non-Intrusive Load Monitoring (NILM) mini-project.

| Component | Description / role |
|---|---|
| ESP32-WROOM-32 development board | Main controller; performs signal acquisition, feature calculations, load identification and display updates. |
| SCT-013-000 current transformer | Measures load current without a direct electrical connection to the conductor. |
| ZMPT101B voltage sensor module | Provides the voltage-sensing signal used by the monitoring system. |
| 1.3-inch SH1106 OLED display | Displays measured electrical values and identified active loads. |
| 370 Ω burden resistor | Implemented using a 150 Ω resistor and a 220 Ω resistor connected in series. |

## Controller connections documented in the firmware

| Signal | ESP32 GPIO |
|---|---:|
| Current-sensor input | GPIO 32 |
| Voltage-sensor input | GPIO 35 |
| OLED SDA | GPIO 21 |
| OLED SCL | GPIO 22 |

## Notes

- The physical burden resistance used in the prototype was **370 Ω** (150 Ω + 220 Ω in series).
- The firmware constants `ZMPT_CALIB = 888.0` and `I_CAL = 2.5` are the calibration factors used during the original testing period.
- The prototype has since been dismantled and has not been freshly reassembled or retested.
- This is a list of the principal confirmed components, not a complete bill of materials. Additional wiring, connectors and supporting parts are not itemized here.
