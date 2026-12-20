/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 17 · Experiment 1 — Debug output: label it, level it, switch it off
  (Part 1 · deck slide 5)

  Every 2 seconds the sketch takes a (pretend) temperature and a raw ADC reading,
  then prints them four ways, so you can compare:
    1. Bare print     three numbers, no names. Which one is which?
    2. Labelled       one printf line: time, tag, name=value, units
    3. DBG() macro    like 2, but "#define DEBUG 0" removes it from the build
    4. log_e … log_v  the core's own log macros: time, level, file, line, function

  Try this:
    a) Upload as it is (DEBUG 1). Read the four styles.
    b) Set DEBUG to 0, upload again: the [DBG] lines are gone. Compare
       "Sketch uses … bytes" in the IDE output: the prints were never compiled.
    c) Tools → Core Debug Level: try None, Error, Info, Verbose. Upload after each
       change (it is a compile-time setting). Watch the log_x lines appear/vanish.
       At Debug and Verbose the core also prints a chip report at boot.
    d) Read the last line of each round: what three Serial lines cost in time.

  Wiring: none. GPIO 34 is read with nothing on it (a floating pin), only so
  there is a changing number to print.

  Serial Monitor: 115200 baud. Expected output (DEBUG 1, Core Debug Level Info):
    ---- round 3 ----
    1) bare:
    27.4
    1843
    1
    2) [  6012 ms] [SENSOR] temp=27.4 C raw=1843 ok=1
    3) [DBG] temp=27.4 C raw=1843
    [  6013][I][Ch17_1_Debug_Output.ino:93] loop(): 4) temp=27.4 C
    [  6014][W][Ch17_1_Debug_Output.ino:95] loop(): 4) temp high: 30.1 C   (only when > 30 C)
    print cost: 3 lines of 46 chars took 9874 us
  Error lines appear every 5th round (pretend sensor failure).
  Your times and line numbers will differ.

  Board: ESP32 Dev Module · Arduino core 3.x
*/

#define DEBUG 1          // 1 = DBG() prints · 0 = every DBG() line disappears from the build

#if DEBUG
  #define DBG(...) Serial.printf(__VA_ARGS__)
#else
  #define DBG(...)       // empty: not even compiled
#endif

const int ADC_PIN = 34;
uint32_t round_ = 0;

// A pretend sensor: slowly rising temperature, fails every 5th read.
bool readSensor(float &temp) {
  round_++;
  if (round_ % 5 == 0) {
    log_e("sensor not found (pretend failure, round %lu)", round_);
    return false;
  }
  temp = 26.0f + (round_ % 10) * 0.5f;
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(500);                              // give the Serial Monitor time to connect
  Serial.println("\nChapter 17 · Experiment 1 · Debug output");
  Serial.printf("DEBUG = %d · Core Debug Level (CORE_DEBUG_LEVEL) = %d\n", DEBUG, CORE_DEBUG_LEVEL);
  Serial.println("Levels: 0 None · 1 Error · 2 Warn · 3 Info · 4 Debug · 5 Verbose");
}

void loop() {
  uint32_t t0 = micros();
  float temp = 0;
  bool ok = readSensor(temp);
  int raw = analogRead(ADC_PIN);

  Serial.printf("\n---- round %lu ----\n", round_);

  // 1) Bare print: no names, no units, no time
  Serial.println("1) bare:");
  Serial.println(temp, 1);
  Serial.println(raw);
  Serial.println(ok);

  // 2) Labelled: who, when, what, with units, in one line
  Serial.printf("2) [%6lu ms] [SENSOR] temp=%.1f C raw=%d ok=%d\n", millis(), temp, raw, ok);

  // 3) DBG(): same idea, but can be compiled out
  DBG("3) [DBG] temp=%.1f C raw=%d\n", temp, raw);

  // 4) The core's log macros. Shown only at or above Tools → Core Debug Level.
  log_i("4) temp=%.1f C", temp);
  if (temp > 30.0f) log_w("4) temp high: %.1f C", temp);
  log_d("4) raw=%d", raw);
  log_v("4) loop took %lu us so far", micros() - t0);

  // What do prints cost? Time three 46-character lines back to back.
  uint32_t p0 = micros();
  for (int i = 0; i < 3; i++) Serial.println("print cost test: 0123456789 0123456789 012345");
  uint32_t cost = micros() - p0;
  Serial.printf("print cost: 3 lines of 46 chars took %lu us\n", cost);

  delay(2000);
}
