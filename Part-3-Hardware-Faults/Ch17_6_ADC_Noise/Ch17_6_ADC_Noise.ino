/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 17 · Experiment 6 — Is it noise or a fault? Measure the spread
  (Part 3 · deck slide 12 · callback: Ch 9 ADC, Ch 12 analog sensors)

  Every 3 seconds the sketch measures GPIO 34 three ways and prints
  min, max, spread (max - min) and average:
    raw      64 single readings
    avg 16   32 values, each the average of 16 readings
    avg 64   32 values, each the average of 64 readings
  The spread tells you how much a reading jumps when nothing changes.

  Run it twice:
    1. Nothing connected to GPIO 34. A floating pin is an antenna: a spread of
       hundreds of counts. That's not a broken ADC, it's a missing wire.
    2. With a 10 kΩ pot (or the Ch 12 LDR divider). Leave the knob still.
       Some dozens of counts of spread on raw readings is normal for the ESP32 ADC.
       Averaging shrinks it, at the cost of more readings per value.
  Never act on one single reading: compare the spread with the change you care about.

  Wiring (run 2): 10 kΩ potentiometer
    outer leg -> 3V3   other outer leg -> GND   middle leg (wiper) -> GPIO 34
  Or the Ch 12 LDR: LDR from 3V3 to GPIO 34, 10 kΩ from GPIO 34 to GND.

  Raw analogRead() on GPIO 34 (ADC1), 12-bit: 0..4095. Same rule as Ch 12.

  Serial Monitor: 115200 baud. Expected output (pot, knob still; your numbers differ):
    ---- GPIO 34 ----
    raw    (64 x 1 ) : min=2019 max=2072 spread=53 avg=2045
    avg 16 (32 x 16) : min=2040 max=2049 spread=9  avg=2045
    avg 64 (32 x 64) : min=2043 max=2047 spread=4  avg=2045

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const int ADC_PIN = 34;

int readAverage(int n) {                 // one value = average of n readings
  long sum = 0;
  for (int i = 0; i < n; i++) sum += analogRead(ADC_PIN);
  return sum / n;
}

// Take `count` values, each the average of `n` readings; print their spread.
void measure(const char *label, int count, int n) {
  int mn = 4095, mx = 0;
  long sum = 0;
  for (int i = 0; i < count; i++) {
    int v = readAverage(n);
    mn = min(mn, v);
    mx = max(mx, v);
    sum += v;
  }
  Serial.printf("%s (%2d x %-2d) : min=%4d max=%4d spread=%-4d avg=%ld\n",
                label, count, n, mn, mx, mx - mn, sum / count);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\nChapter 17 · Experiment 6 · ADC noise on GPIO 34");
  Serial.println("Run 1: nothing connected. Run 2: pot or LDR, knob still.");
}

void loop() {
  Serial.println("---- GPIO 34 ----");
  measure("raw   ", 64, 1);
  measure("avg 16", 32, 16);
  measure("avg 64", 32, 64);
  delay(3000);
}
