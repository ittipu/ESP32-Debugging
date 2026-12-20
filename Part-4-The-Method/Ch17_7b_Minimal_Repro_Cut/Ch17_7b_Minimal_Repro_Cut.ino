/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 17 · Experiment 7b — The minimal reproducible example
  (Part 4 · deck slide 13, step 5)

  Ch17_7_Minimal_Repro, cut down to only what still crashes. One bug, nothing else:
  the BOOT button sets count to 0, then the average divides by it.
  This is what you would post when asking for help: anyone can run it in 10 seconds.

  Press BOOT → Guru Meditation Error ... (IntegerDivideByZero).
  The fix (Ch17_7_Minimal_Repro with APPLY_FIX 1): check count before dividing.

  volatile: only so the compiler can't "see" the zero ahead of time and change the
  crash into something else. The big sketch doesn't need it.

  Wiring: none.  Serial Monitor: 115200 baud.
  Board: ESP32 Dev Module · Arduino core 3.x
*/

volatile uint32_t count = 10, total = 5000;

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);              // BOOT button
}

void loop() {
  if (digitalRead(0) == LOW) count = 0;  // BOOT: reset stats
  long avg = total / count;              // crash: count is 0
  Serial.println(avg);
  delay(500);
}
