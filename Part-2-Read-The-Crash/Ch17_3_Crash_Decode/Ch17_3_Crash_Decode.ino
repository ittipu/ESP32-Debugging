/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 17 · Experiment 3 — Crash on purpose, then decode the backtrace to a file and line
  (Part 2 · deck slides 7 and 8)

  Type one letter in the Serial Monitor and press Enter:
    n  read through a null pointer  → Guru Meditation Error ... (LoadProhibited)
    z  divide an integer by zero    → Guru Meditation Error ... (IntegerDivideByZero)
  The ESP32 prints a crash log and reboots. After the reboot the sketch prints the
  reset reason (Experiment 2) and the ELF SHA256 of this build.

  Decode the crash (Arduino IDE 2.x, no plugin needed):
    1. Sketch → Export Compiled Binary. The core copies the build files to
         <this sketch folder>\build\esp32.esp32.esp32\Ch17_3_Crash_Decode.ino.elf
    2. Find addr2line, which ships with the ESP32 core. On Windows:
         %LOCALAPPDATA%\Arduino15\packages\esp32\tools\esp-x32\<version>\bin\xtensa-esp32-elf-addr2line.exe
       (Linux: ~/.arduino15/packages/... · macOS: ~/Library/Arduino15/packages/...)
    3. Open a terminal in the build folder and paste the Backtrace addresses:
         xtensa-esp32-elf-addr2line -pfiaC -e Ch17_3_Crash_Decode.ino.elf 0x400d1a3b:0x3ffb2260 0x400d1b89:0x3ffb2280
       Output, one line per address, newest call first:
         0x400d1a3b: readValue(int*) at ...\Ch17_3_Crash_Decode.ino:<line>
         0x400d1b89: loop() at ...\Ch17_3_Crash_Decode.ino:<line>
       The top line is the line that crashed. (-p pretty · -f function · -i inlined ·
       -a address · -C C++ names)

  Same build only: every recompile moves the addresses. The "ELF file SHA256" line
  in the crash must match the one this sketch prints at boot.

  Why noinline and volatile below: to keep the demo honest and readable.
  noinline keeps readValue() and average() as their own functions in the backtrace.
  volatile stops the compiler from "seeing" the null pointer or the zero at compile
  time and replacing the crash with something else. Real bugs don't need either.

  Wiring: none.

  Serial Monitor: 115200 baud. Expected output after typing n (addresses differ):
    > n: reading through a null pointer...
    Guru Meditation Error: Core  1 panic'ed (LoadProhibited). Exception was unhandled.

    Core  1 register dump:
    PC      : 0x400d1a3e  PS      : 0x00060830  A0      : 0x800d1b8c  A1      : 0x3ffb2260
    ...
    EXCVADDR: 0x00000000  ...                       ← the bad address: 0 = null pointer

    Backtrace: 0x400d1a3b:0x3ffb2260 0x400d1b89:0x3ffb2280 0x400d2f41:0x3ffb22a0

    ELF file SHA256: 9c3f1e7a

    Rebooting...
    ...
    Reset reason: ESP_RST_PANIC (crash)
    This build: ELF SHA256 9c3f1e7a

  Board: ESP32 Dev Module · Arduino core 3.x
*/

#include "esp_system.h"     // esp_reset_reason()
#include "esp_app_desc.h"   // esp_app_get_elf_sha256()

int *volatile badPtr  = nullptr;   // a pointer that was never set
volatile int  samples = 0;         // a count that is still zero

// Bug 1: reads through whatever pointer it gets, without checking it
__attribute__((noinline)) int readValue(int *p) {
  return *p;                       // p == nullptr → LoadProhibited
}

// Bug 2: divides without checking the count
__attribute__((noinline)) long average(long total, int count) {
  return total / count;            // count == 0 → IntegerDivideByZero
}

void setup() {
  Serial.begin(115200);
  delay(500);

  char sha[9];                                 // the crash log prints 8 hex chars
  esp_app_get_elf_sha256(sha, sizeof(sha));   // first 8 hex chars, as in the crash log

  Serial.println("\nChapter 17 · Experiment 3 · Crash decode");
  Serial.printf("Reset reason: %s\n", esp_reset_reason() == ESP_RST_PANIC ? "ESP_RST_PANIC (crash)" : "not a crash");
  Serial.printf("This build: ELF SHA256 %s\n", sha);
  Serial.println("Type n (null pointer) or z (divide by zero), then Enter.");
}

void loop() {
  if (!Serial.available()) { delay(10); return; }
  char c = Serial.read();

  if (c == 'n') {
    Serial.println("> n: reading through a null pointer...");
    Serial.flush();
    int v = readValue(badPtr);
    Serial.println(v);             // never reached
  } else if (c == 'z') {
    Serial.println("> z: dividing by zero...");
    Serial.flush();
    long avg = average(1000, samples);
    Serial.println(avg);           // never reached
  }
}
