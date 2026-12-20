/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 17 · Experiment 7 — Minimal reproducible example: cut until the bug is alone
  (Part 4 · deck slide 13 · uses Experiment 3's backtrace decoding)

  A "big" sketch with a hidden bug. It does five jobs:
    LED heartbeat   blinks GPIO 2 with millis()
    ADC reading     reads GPIO 34 every 100 ms
    Stats           count and total of the readings
    Report          prints the average every 2 s
    Serial menu     s = report now · r = reset stats · h = help
    BOOT button     resets the stats
  The bug report says "it crashes sometimes". Your job:
    1. Reproduce it: find what triggers it every time. (Hint: press BOOT.)
    2. Read the chip: decode the Backtrace (Exp 3). Which function, which line?
    3. Cut half: delete the LED and ADC sections (marked CUT 1). Still crashes?
    4. Cut again: delete the Serial menu (CUT 2). Still crashes?
    5. What's left is small enough to see the bug. Compare with
       Ch17_7b_Minimal_Repro_Cut, the 15-line version.
    6. Fix it: set APPLY_FIX to 1. Press BOOT 20 times: no crash.

  Before you ask for help online, bring: board + core version, the minimal sketch,
  the exact Serial output as text, what you expected, what you already tried.

  Wiring: none (GPIO 34 floating is fine: any number will do).

  Serial Monitor: 115200 baud. Expected output:
    avg=1843 from 20 samples
    avg=1851 from 40 samples
    BOOT: stats reset
    Guru Meditation Error: Core  1 panic'ed (IntegerDivideByZero). Exception was unhandled.
    ...
    Backtrace: 0x400d....:0x3ffb.... ...
    (decoded: printReport() at Ch17_7_Minimal_Repro.ino:<line of "total / count">)

  Board: ESP32 Dev Module · Arduino core 3.x
*/

#define APPLY_FIX 0                  // 0 = the bug · 1 = the fix

const int LED_PIN  = 2;
const int ADC_PIN  = 34;
const int BOOT_PIN = 0;

uint32_t count = 0;                  // number of readings since the last reset
uint32_t total = 0;                  // sum of those readings
bool reportNow = false;

// ================= CUT 1 (start): LED heartbeat =================
void updateLed() {
  static uint32_t last = 0;
  static bool on = false;
  if (millis() - last < 500) return;
  last = millis();
  on = !on;
  digitalWrite(LED_PIN, on);
}
// ================= CUT 1 (end) ==================================

// ================= CUT 1 (start): ADC reading ===================
void readAdc() {
  static uint32_t last = 0;
  if (millis() - last < 100) return;
  last = millis();
  int raw = analogRead(ADC_PIN);
  count++;
  total += raw;
}
// ================= CUT 1 (end) ==================================

void resetStats() {
  count = 0;
  total = 0;
}

// The report: average of the readings so far
void printReport() {
#if APPLY_FIX
  if (count == 0) {                  // no data yet
    Serial.println("avg: no samples yet");
    return;
  }
#endif
  long avg = total / count;
  Serial.printf("avg=%ld from %lu samples\n", avg, count);
}

// ================= CUT 2 (start): Serial menu ===================
void printHelp() {
  Serial.println("Menu: s = report now · r = reset stats · h = help");
}

void handleSerial() {
  if (!Serial.available()) return;
  char c = Serial.read();
  switch (c) {
    case 's': reportNow = true; break;
    case 'r':
      resetStats();
      Serial.println("menu: stats reset");
      reportNow = true;
      break;
    case 'h': printHelp(); break;
    default: break;
  }
}
// ================= CUT 2 (end) ==================================

// BOOT button: reset the stats, show the (empty) report at once
void handleButton() {
  static bool     lastBtn  = HIGH;
  static uint32_t lastEdge = 0;
  bool btn = digitalRead(BOOT_PIN);
  if (btn == lastBtn || millis() - lastEdge < 50) return;
  lastEdge = millis();
  lastBtn  = btn;
  if (btn == LOW) {
    resetStats();
    Serial.println("BOOT: stats reset");
    reportNow = true;
  }
}

void handleReport() {
  static uint32_t last = 0;
  if (millis() - last >= 2000) {
    last = millis();
    reportNow = true;
  }
  if (reportNow) {
    reportNow = false;
    printReport();
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BOOT_PIN, INPUT_PULLUP);
  Serial.println("\nChapter 17 · Experiment 7 · The big sketch");
  Serial.printf("APPLY_FIX = %d. Press BOOT and watch.\n", APPLY_FIX);
  printHelp();
}

void loop() {
  updateLed();       // CUT 1
  readAdc();         // CUT 1
  handleSerial();    // CUT 2
  handleButton();
  handleReport();
}
