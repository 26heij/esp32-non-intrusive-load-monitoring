%   // your code here
%   \end{lstlisting}
% ---------------------------------------------------------------

\begin{lstlisting}[caption={NILM Firmware}]

#include <math.h>
#include <Wire.h>
#include <U8g2lib.h>

// OLED Setup

U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// Hardware Constants

const int PIN_CURRENT = 32;
const int PIN_VOLTAGE = 35;
const int SAMPLES = 100;
const float BURDEN = 370.0;
const float CT_RATIO = 2000.0;
const float ZMPT_CALIB = 888.0;
const float I_CAL = 2.5;

// Load Signatures 

struct Signature {
  const char* name;
  float P_nominal;
  float P_tolerance;
  float PF_expected;
  float Q_ratio;
  float crest_I;
  float crest_V;
  float asymmetry;
  float conductance;
  bool isOn;
};

Signature loads[] = {
  {"LED", 8.7, 1.3, 0.73, -0.89, 2.06, 1.41, 0.046, 0.000163, false},
  {"CHARGER", 14.1, 2.1, 0.64, -0.91, 2.47, 1.41, -0.043, 0.000273, false},
  {"INCAN", 63.7, 9.6, 0.79, -0.88, 1.51, 1.41, -0.004, 0.001218, false},
  {"IRON", 1605.6, 240.8, 0.75, -0.90, 1.58, 1.41, -0.240, 0.033128, false},
};
const int NUM_LOADS = 4;

// State 

int zeroCurrent = 2048;
int zeroVoltage = 2048;
float baselineP = 0;
bool inTransition = false;
unsigned long transitionStart = 0;
const unsigned long SETTLING_MS = 400;
bool calibrationMode = false;

struct WaveformData {
  float i_samples[SAMPLES];
  float v_samples[SAMPLES];
  float P, Q, S, PF, Vrms, Irms, Ipeak, Vpeak;
  float crestI, crestV, asymmetry, conductanceG;
  float rawP;
  bool isValid;
};

void setup() {
  Serial.begin(115200);
  delay(100);
  
  Wire.begin(21, 22);
  u8g2.begin();
  
  // Splash
  
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_8x13B_tf);
  u8g2.drawStr(20, 30, "NILM Ready");
  u8g2.sendBuffer();
  
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  
  delay(500);
  calibrateOffsets();
  
  WaveformData w = captureAndAnalyze();
  baselineP = w.P;
  
  Serial.println("\n=== NILM Monitor ===");
  Serial.println("Format: P(W) V(V) I(A) | Active loads only on OLED");
}

void calibrateOffsets() {
  long sumI = 0, sumV = 0;
  for (int i = 0; i < 2000; i++) {
    sumI += analogRead(PIN_CURRENT);
    sumV += analogRead(PIN_VOLTAGE);
    delayMicroseconds(100);
  }
  zeroCurrent = sumI / 2000;
  zeroVoltage = sumV / 2000;
}

int readCurrentOversampled() {
  long acc = 0;
  for (int j = 0; j < 64; j++) {
    acc += analogRead(PIN_CURRENT);
    delayMicroseconds(2);
  }
  return acc / 64;
}

WaveformData captureAndAnalyze() {
  WaveformData w;
  w.isValid = true;
  unsigned long t0 = micros();
  
  for (int n = 0; n < SAMPLES; n++) {
    int rawI = readCurrentOversampled();
    int rawV = analogRead(PIN_VOLTAGE);
    w.i_samples[n] = (rawI - zeroCurrent) * (3.3 / 4095.0);
    w.v_samples[n] = (rawV - zeroVoltage) * (3.3 / 4095.0);
    while (micros() - t0 < (unsigned long)(n + 1) * 200UL);
  }
  
  float sumP = 0, sumI2 = 0, sumV2 = 0, sumPosI = 0, sumNegI = 0;
  w.Ipeak = 0; w.Vpeak = 0;
  
  for (int n = 0; n < SAMPLES; n++) {
    float i_amp = w.i_samples[n] / BURDEN * CT_RATIO * I_CAL;
    float v_volt = w.v_samples[n] * ZMPT_CALIB;
    w.i_samples[n] = i_amp;
    w.v_samples[n] = v_volt;
    sumP += v_volt * i_amp;
    sumI2 += i_amp * i_amp;
    sumV2 += v_volt * v_volt;
    if (fabs(i_amp) > w.Ipeak) w.Ipeak = fabs(i_amp);
    if (fabs(v_volt) > w.Vpeak) w.Vpeak = fabs(v_volt);
    if (i_amp > 0) sumPosI += i_amp;
    else sumNegI += fabs(i_amp);
  }
  
  w.P = sumP / SAMPLES;
  w.Irms = sqrt(sumI2 / SAMPLES);
  w.Vrms = sqrt(sumV2 / SAMPLES);
  w.S = w.Vrms * w.Irms;
  
  float sumQ = 0;
  int shift90 = SAMPLES / 4;
  for (int n = 0; n < SAMPLES; n++) {
    int idx = (n + shift90) % SAMPLES;
    sumQ += w.v_samples[idx] * w.i_samples[n];
  }
  w.Q = sumQ / SAMPLES;
  w.PF = (w.S > 0.5) ? fabs(w.P) / w.S : 0;

  float rawP = w.P;

  w.crestI = (w.Irms > 0.01) ? w.Ipeak / w.Irms : 0;
  w.crestV = (w.Vrms > 10) ? w.Vpeak / w.Vrms : 0;
  float totalI = sumPosI + sumNegI;
  w.asymmetry = (totalI > 0) ? (sumPosI - sumNegI) / totalI : 0;
  w.conductanceG = (w.Vrms > 10) ? w.P / (w.Vrms * w.Vrms) : 0;
  
  // Noise gate
  
  if (w.PF < 0.30 && w.P < 15.0) {
    w.isValid = false;
    w.P = 0; w.Q = 0; w.S = 0; w.Irms = 0;
    w.crestI = 0; w.conductanceG = 0;
  }
  w.rawP = rawP;
  return w;
}

void updateDisplay(const WaveformData &w) {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  
  char buf[32];
  
  snprintf(buf, sizeof(buf), "%.1fW %.0fV %.3fA", w.P, w.Vrms, w.Irms);
  u8g2.drawStr(0, 10, buf);
  
  // Count active loads
  
  int activeCount = 0;
  for (int i = 0; i < NUM_LOADS; i++) {
    if (loads[i].isOn) activeCount++;
  }
  
  // Display active loads starting from line 3
  int y = 25;  // Start below top line
  int displayed = 0;
  
  for (int i = 0; i < NUM_LOADS && displayed < 4; i++) {
    if (loads[i].isOn) {
      snprintf(buf, sizeof(buf), "> %-6s %.0fW", loads[i].name, loads[i].P_nominal);
      u8g2.drawStr(0, y, buf);
      y += 12;  // Next line
      displayed++;
    }
  }
  
  // If no loads active, show message
  
  if (activeCount == 0) {
    u8g2.drawStr(0, 25, "No loads active");
  }
  
  // Small indicator for noise gate
  
  if (!w.isValid && w.P == 0) {
    u8g2.drawStr(110, 10, "N");
  }
  
  u8g2.sendBuffer();
}


// SERIAL DEBUG

void printSerialDebug(const WaveformData &w) {
  Serial.printf("%.1fW %.0fV %.3fA PF%.2f | ", w.P, w.Vrms, w.Irms, w.PF);
  for (int i = 0; i < NUM_LOADS; i++) {
    Serial.print(loads[i].isOn ? loads[i].name : "-");
    Serial.print(" ");
  }
  Serial.println(w.isValid ? "" : "[NOISE]");
}


// CALIBRATION & IDENTIFICATION

void calibrationModeLoop() {
  Serial.println("\n>>> CALIBRATION <<<");
  Serial.println("0=LED 1=CHARGER 2=INCAN 3=IRON x=exit");
  
  while (calibrationMode) {
    WaveformData w = captureAndAnalyze();
    
    // Show on OLED
    
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tf);
    char buf[32];
    snprintf(buf, sizeof(buf), "CAL: %.1fW", w.P);
    u8g2.drawStr(0, 10, buf);
    snprintf(buf, sizeof(buf), "Crest:%.2f", w.crestI);
    u8g2.drawStr(0, 25, buf);
    snprintf(buf, sizeof(buf), "G:%.5f", w.conductanceG);
    u8g2.drawStr(0, 40, buf);
    u8g2.drawStr(0, 55, "0=L 1=C 2=I 3=R x=X");
    u8g2.sendBuffer();
    
    Serial.printf("P=%.1f I=%.3f Crest=%.2f G=%.5f\n", w.P, w.Irms, w.crestI, w.conductanceG);
    
    if (Serial.available()) {
      char cmd = Serial.read();
      if (cmd == 'x' || cmd == 'X') { calibrationMode = false; break; }
      
      int idx = -1;
      if (cmd >= '0' && cmd <= '3') idx = cmd - '0';
      
      if (idx >= 0) {
        float avgP = 0, avgQ = 0, avgPF = 0, avgCrest = 0, avgG = 0;
        for (int i = 0; i < 10; i++) {
          WaveformData s = captureAndAnalyze();
          avgP += s.P; avgQ += s.Q; avgPF += s.PF;
          avgCrest += s.crestI; avgG += s.conductanceG;
          delay(50);
        }
        avgP /= 10; avgQ /= 10; avgPF /= 10; avgCrest /= 10; avgG /= 10;
        
        loads[idx].P_nominal = avgP;
        loads[idx].PF_expected = avgPF;
        loads[idx].Q_ratio = (avgP > 1) ? avgQ / avgP : 0;
        loads[idx].crest_I = avgCrest;
        loads[idx].conductance = avgG;
        
        Serial.printf("Saved %s: P=%.2f Crest=%.3f G=%.6f\n", 
                     loads[idx].name, avgP, avgCrest, avgG);
      }
    }
    delay(100);
  }
}

int identifyLoad(const WaveformData &w, float deltaP) {
  if (fabs(deltaP) < 3.0) return -1;
  float absP = fabs(deltaP);
  int best = -1;
  float bestScore = 99999;
  
  for (int i = 0; i < NUM_LOADS; i++) {
    bool target = (deltaP > 0);
    if (target == loads[i].isOn) continue;
    
    float sPower = fabs(absP - loads[i].P_nominal) / loads[i].P_tolerance;
    float sCrest = fabs(w.crestI - loads[i].crest_I) / 0.15;
    float sG = fabs(w.conductanceG - loads[i].conductance) / (loads[i].conductance * 0.2 + 0.00001);
    float score = sPower * 0.5 + sCrest * 0.3 + sG * 0.2;
    
    if (score < bestScore && sPower < 2.0) {
      bestScore = score;
      best = i;
    }
  }
  return best;
}

void solveMultiLoad(const WaveformData &w) {
  int bestMask = 0;
  float minErr = 99999;
  
  for (int mask = 0; mask < (1 << NUM_LOADS); mask++) {
    float sumP = 0, sumG = 0, wCrest = 0;
    for (int i = 0; i < NUM_LOADS; i++) {
      if (mask & (1 << i)) {
        sumP += loads[i].P_nominal;
        sumG += loads[i].conductance;
        wCrest += loads[i].crest_I * loads[i].P_nominal;
      }
    }
    float avgCrest = (sumP > 0) ? wCrest / sumP : 0;
    float err = fabs(sumP - w.P) / 10.0 + fabs(sumG - w.conductanceG) / 0.001 * 0.5 + fabs(avgCrest - w.crestI) / 0.2 * 0.3;
    if (err < minErr) { minErr = err; bestMask = mask; }
  }
  
  for (int i = 0; i < NUM_LOADS; i++) {
    bool newState = (bestMask >> i) & 1;
    if (newState != loads[i].isOn) {
      loads[i].isOn = newState;
      Serial.printf(">>> %s %s\n", loads[i].name, newState ? "ON" : "OFF");
    }
  }
}


// MAIN LOOP

void loop() {
  if (Serial.available()) {
    char cmd = Serial.read();
    switch(cmd) {
      case 'c': case 'C': calibrationMode = true; calibrationModeLoop(); break;
      case 'p': for(int i=0;i<4;i++)Serial.printf("%s:%.1f ",loads[i].name,loads[i].P_nominal);Serial.println();break;
    }
  }
  if (calibrationMode) return;
  
  static unsigned long lastCap = 0, lastDisp = 0, lastSer = 0;
  unsigned long now = millis();
  
  if (now - lastCap < 25) return;
  lastCap = now;
  
  WaveformData w = captureAndAnalyze();
  
  // Event detection
  float dP = w.rawP - baselineP;

  if (!inTransition) {
    if (fabs(dP) > 5.0) { inTransition = true; transitionStart = now; }
    else baselineP += 0.02 * dP;
  } else {
    if (now - transitionStart > SETTLING_MS) {
      float finalD = w.P - baselineP;
      inTransition = false;
      if (fabs(finalD) > 5.0) {
        int m = identifyLoad(w, finalD);
        if (m >= 0) loads[m].isOn = (finalD > 0);
        else solveMultiLoad(w);
        baselineP = w.P;
      }
    }
  }
  
  // Update OLED
  
  if (now - lastDisp > 100) { lastDisp = now; updateDisplay(w); }
  
  // Serial debug
  
  if (now - lastSer > 300) { lastSer = now; printSerialDebug(w); }
}
