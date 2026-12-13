
# ESP32-Based Non-Intrusive Load Monitoring System

An embedded **Non-Intrusive Load Monitoring (NILM)** system that identifies individual electrical appliances from aggregate measurements at a single mains measurement point.

## Team

This project was developed as a four-member college mini-project. All team members contributed equally to the design, implementation, hardware integration, firmware development and testing.

- Anagha Peter — [@AnaghaPeter](https://github.com/AnaghaPeter)
- Krishnaveni V A — [@venikrishna-10](https://github.com/venikrishna-10)
- Reghuram S M — [@reghu21](https://github.com/reghu21)
- Viswajith K S — [@26heij](https://github.com/26heij)

## Overview

Conventional energy meters measure the total electricity consumption but do not identify which appliances are operating. This project explores NILM using an ESP32 microcontroller to analyse voltage and current measurements and identify selected household appliances without installing individual sensors on each appliance.

The system extracts electrical features and applies event-based detection and rule-based classification to recognise appliance operation. Live power readings and detected appliance status are displayed on an OLED screen.

## Target Appliances

The prototype was developed and experimentally tested with four appliances:

- Iron box
- Incandescent bulb
- LED bulb
- Mobile charger

## Hardware Components

| Component | Purpose |
|---|---|
| ESP32-WROOM-32 | Main controller and signal processing |
| SCT-013-000 | Current measurement |
| ZMPT101B | Voltage measurement |
| 1.3-inch SH1106 OLED | Display of readings and appliance status |

## Working Principle

1. Voltage and current signals are measured using the sensor modules.
2. The ESP32 samples the signals through its ADC.
3. Electrical features are calculated, including:
   - RMS voltage and current
   - Real power
   - Reactive power
   - Apparent power
   - Power factor
   - Crest factor
   - Conductance
4. Changes in measured power are used for event detection.
5. A rule-based classifier identifies the operating appliance.
6. The detected appliance status and power readings are displayed on the OLED.

## Project Status

The prototype was built and tested as part of an academic mini project. The experimental results and implementation details will be documented in this repository.

**Note:** The hardware prototype has since been dismantled. The results documented here are from the original project testing and have not been independently revalidated.

## Repository Contents

Documentation, ESP32 firmware, hardware information, and the original project report will be added after review.

## Limitations

- The system is designed for a single-phase, single-point measurement setup.
- Appliance identification is limited to the appliances considered during development.
- Appliances with similar electrical characteristics can be difficult to distinguish.
- Measurement accuracy depends on sensor calibration and signal sampling.

## License

License information will be added after the project team agrees on the terms of publication.
