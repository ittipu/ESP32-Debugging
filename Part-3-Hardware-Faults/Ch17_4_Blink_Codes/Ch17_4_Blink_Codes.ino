/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 17 · Experiment 4 — Blink codes: the LED reports errors when there is no Serial
  (Part 3 · deck slide 10 · callback: Ch 10 non-blocking millis())

  A finished device sits in a box on a wall, with no laptop attached. The on-board
  LED tells you what's wrong: count the blinks.
    1 blink   All OK (heartbeat: the code is alive)
    2 blinks  Sensor missing
    3 blinks  I2C error
    4 blinks  Reading out of range
  Each blink is 250 ms on, 250 ms off, then a 1.75 s gap before the pattern repeats.

  blinkCode() never blocks: it checks millis() and returns at once if it isn't time
  yet. loop() keeps running (here it reads the button). No delay() in loop().

  For the demo, press the BOOT button to step through the codes 1 → 2 → 3 → 4 → 1.
  In a real project, your code sets errorCode when something fails.

  Wiring: none (on-board LED GPIO 2, BOOT button GPIO 0).

  Serial Monitor: 115200 baud (only to confirm; the LED works without it):
    Chapter 17 · Experiment 4 · Blink codes
    error code 1: All OK
    error code 2: Sensor missing
    error code 3: I2C error

  Board: ESP32 Dev Module · Arduino core 3.x
*/

const int LED_PIN  = 2;
const int BOOT_PIN = 0;

const char *CODE_NAME[] = { "", "All OK", "Sensor missing", "I2C error", "Reading out of range" };

uint8_t errorCode = 1;                   // 1 = all OK

void blinkCode() {                       // call it every loop()
  static uint32_t last = 0;
  static uint8_t  step = 0;              // odd steps = LED on
  uint16_t wait = (step < 2 * errorCode) ? 250 : 1500;
  if (millis() - last < wait) return;    // not yet: back to loop()
  last = millis();
  step = (step + 1) % (2 * errorCode + 1);
  digitalWrite(LED_PIN, step % 2);
}

void setErrorCode(uint8_t code) {
  errorCode = code;
  Serial.printf("error code %u: %s\n", code, CODE_NAME[code]);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BOOT_PIN, INPUT_PULLUP);
  Serial.println("\nChapter 17 · Experiment 4 · Blink codes");
  Serial.println("Press BOOT to step through the codes. Count the blinks.");
  setErrorCode(1);
}

void loop() {
  blinkCode();

  // BOOT button: next code on each press (non-blocking debounce, 50 ms)
  static bool     lastBtn  = HIGH;
  static uint32_t lastEdge = 0;
  bool btn = digitalRead(BOOT_PIN);
  if (btn != lastBtn && millis() - lastEdge > 50) {
    lastEdge = millis();
    lastBtn  = btn;
    if (btn == LOW) setErrorCode(errorCode % 4 + 1);
  }
}
