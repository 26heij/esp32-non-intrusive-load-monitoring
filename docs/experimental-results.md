
# Experimental Results

## Historical Test Results

The following results were recorded during the original testing of the ESP32-based Non-Intrusive Load Monitoring (NILM) prototype. The prototype has since been dismantled, and these measurements have not been independently reproduced or revalidated.

### Test Setup

The system was tested using a 230 V, 50 Hz AC supply. Four household appliances were connected individually and in combinations through an extension board:

- Iron box
- Incandescent bulb
- LED bulb
- Mobile charger

Measurements were recorded using the Arduino Serial Plotter after allowing the readings to settle.

### Recorded Measurements

| Parameter | Incandescent Bulb | Mobile Charger | Iron Box | LED Bulb |
|---|---:|---:|---:|---:|
| Real Power (W) | 57–58 | 11–13 | 1462–1528 | 6.7–7.7 |
| Reactive Power (VAR) | 44–45 | 17 | 1309–1334 | 7.9–8.8 |
| Apparent Power (VA) | 73 | 21 | 1965–2012 | 10.6–11.4 |
| Power Factor | 0.79 | 0.55–0.59 | 0.74–0.76 | 0.61–0.67 |
| RMS Current (A) | 0.32 | 0.0091–0.0094 | 8.9–9.14 | 0.047–0.051 |
| RMS Voltage (V) | 228–229 | 228–229 | 218–222 | 220–225 |
| Identified As | INCAN | CHARGER | IRON | LED |

### Detection Summary

According to the original test report:

- All four target appliances were successfully identified during the reported tests.
- The system detected the LED bulb at approximately 7 W, demonstrating operation with a low-current load.
- The iron box was measured at an average real power of approximately 1490 W.
- Simultaneous load detection was demonstrated for combinations such as `IRON + LED`.
- The reported operating range was approximately 7–1490 W.

### Reported Measurement Validation

The original report states that measurements were compared against multimeter readings and reports voltage accuracy within 0.5%. This figure is reproduced from the project report and has not been independently revalidated.

### Observed Limitations

The original testing and analysis identified the following limitations:

- **LED and charger ambiguity:** Their steady-state power and power-factor ranges overlap. Identification depends substantially on detecting switching events.
- **Single measurement point:** The system monitors one branch circuit and cannot distinguish appliances connected to separate circuits.
- **ADC nonlinearity:** ESP32 ADC nonlinearity introduces waveform distortion that calibration can reduce but not eliminate.
- **Phase measurement error:** Sequential voltage and current sampling introduces phase error, affecting power-factor measurements.

## Reproduction Status

The original prototype has been dismantled. The hardware is not currently assembled, and the firmware and experimental results have not been freshly tested.

This document preserves the results recorded during the original college project for reference and demonstration purposes.
