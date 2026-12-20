/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 17 · Experiment 2 — Why did it reboot? Print esp_reset_reason() at every boot
  (Part 1 · deck slide 6 · callback: Ch 15 wake-up cause, Ch 16 task watchdog)

  The chip remembers why it last reset. Ask it in setup(), every time: it is the
  single most useful debug habit. This sketch prints the reason, then offers a
  menu that resets the board five different ways. Read the reason after each one.

  Type one letter in the Serial Monitor (any line ending) and press Enter:
    r  ESP.restart()              → ESP_RST_SW
    a  abort()                    → ESP_RST_PANIC
    p  read through a null pointer → ESP_RST_PANIC   (Guru Meditation Error)
    w  starve Core 0 for 5 s      → ESP_RST_TASK_WDT
    d  deep sleep for 3 s         → ESP_RST_DEEPSLEEP (+ wake-up cause, Ch 15)
  By hand:
    plug the USB cable in         → ESP_RST_POWERON
    press EN                      → ESP_RST_POWERON  (on the ESP32 the EN pin is a
                                                       power-on reset)

  Compare with the ROM boot line just above our output:
    rst:0x1 (POWERON_RESET)   power on, EN
    rst:0x5 (DEEPSLEEP_RESET) deep sleep wake
    rst:0xc (SW_CPU_RESET)    restart, abort, panic, watchdog … all the same code!
  The ROM line can't tell those apart. esp_reset_reason() can.

  Why "w" uses a task on Core 0: the task watchdog (5 s, then panic) watches the
  IDLE task of Core 0. A busy loop() on Core 1 does not trip it (loop() is only
  watched after enableLoopWDT()). So we create a task pinned to Core 0 that never
  waits: IDLE0 never runs, the watchdog fires. Same as Ch 16 Experiment 3.

  Wiring: none.

  Serial Monitor: 115200 baud. Expected output after typing w:
    > w: task "hog" spins on Core 0 and never waits. Watchdog in ~5 s...
    E (8214) task_wdt: Task watchdog got triggered. The following tasks/users did not reset the watchdog in time:
    E (8214) task_wdt:  - IDLE0 (CPU 0)
    E (8214) task_wdt: Tasks currently running:
    E (8214) task_wdt: CPU 0: hog
    E (8214) task_wdt: CPU 1: loopTask
    E (8214) task_wdt: Aborting.
    ... Backtrace ...
    Rebooting...
    ets Jun  8 2016 00:22:57
    rst:0xc (SW_CPU_RESET),boot:0x13 (SPI_FAST_FLASH_BOOT)
    ...
    Chapter 17 · Experiment 2 · boot #2 since power on
    Reset reason: ESP_RST_TASK_WDT (task watchdog)
  The exact panic text depends on the core version: copy yours from the board.

  Board: ESP32 Dev Module · Arduino core 3.x
*/

#include "esp_system.h"   // esp_reset_reason()
#include "esp_sleep.h"    // deep sleep, wake-up cause

RTC_DATA_ATTR uint32_t bootCount = 0;   // survives deep sleep, cleared at power on (Ch 15)

const char *resetName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "ESP_RST_POWERON (power on)";
    case ESP_RST_EXT:       return "ESP_RST_EXT (external pin)";
    case ESP_RST_SW:        return "ESP_RST_SW (ESP.restart)";
    case ESP_RST_PANIC:     return "ESP_RST_PANIC (crash)";
    case ESP_RST_INT_WDT:   return "ESP_RST_INT_WDT (interrupt watchdog)";
    case ESP_RST_TASK_WDT:  return "ESP_RST_TASK_WDT (task watchdog)";
    case ESP_RST_WDT:       return "ESP_RST_WDT (other watchdog)";
    case ESP_RST_DEEPSLEEP: return "ESP_RST_DEEPSLEEP (woke from deep sleep)";
    case ESP_RST_BROWNOUT:  return "ESP_RST_BROWNOUT (brownout)";
    case ESP_RST_SDIO:      return "ESP_RST_SDIO";
    default:                return "ESP_RST_UNKNOWN or other";
  }
}

const char *wakeName(esp_sleep_wakeup_cause_t c) {
  switch (c) {
    case ESP_SLEEP_WAKEUP_TIMER:     return "TIMER";
    case ESP_SLEEP_WAKEUP_EXT0:      return "EXT0 (one pin)";
    case ESP_SLEEP_WAKEUP_EXT1:      return "EXT1 (pin mask)";
    case ESP_SLEEP_WAKEUP_TOUCHPAD:  return "TOUCHPAD";
    case ESP_SLEEP_WAKEUP_UNDEFINED: return "none (not a deep-sleep wake)";
    default:                         return "other";
  }
}

void printMenu() {
  Serial.println("Menu: r restart · a abort · p panic · w watchdog · d deep sleep");
}

// "w": a task that never blocks, pinned to Core 0, above IDLE (priority 0)
void hogTask(void *p) {
  for (;;) { }                             // never waits: IDLE0 starves
}

void setup() {
  Serial.begin(115200);
  delay(500);                              // give the Serial Monitor time to connect
  bootCount++;

  esp_reset_reason_t r = esp_reset_reason();
  Serial.printf("\nChapter 17 · Experiment 2 · boot #%lu since power on\n", bootCount);
  Serial.printf("Reset reason: %s\n", resetName(r));
  if (r == ESP_RST_DEEPSLEEP) {
    Serial.printf("Wakeup cause: %s (Ch 15)\n", wakeName(esp_sleep_get_wakeup_cause()));
  }
  printMenu();
}

void loop() {
  if (!Serial.available()) { delay(10); return; }
  char c = Serial.read();
  if (c == '\r' || c == '\n' || c == ' ') return;

  switch (c) {
    case 'r':
      Serial.println("> r: calling ESP.restart()...");
      Serial.flush();                      // let the text leave before the reset
      ESP.restart();
      break;

    case 'a':
      Serial.println("> a: calling abort()...");
      Serial.flush();
      abort();
      break;

    case 'p': {
      Serial.println("> p: reading through a null pointer...");
      Serial.flush();
      int *volatile ptr = nullptr;         // volatile: the compiler can't "see" it is null
      Serial.println(*ptr);                // LoadProhibited → panic → reboot
      break;
    }

    case 'w':
      Serial.println("> w: task \"hog\" spins on Core 0 and never waits. Watchdog in ~5 s...");
      xTaskCreatePinnedToCore(hogTask, "hog", 2048, NULL, 5, NULL, 0);
      break;

    case 'd':
      Serial.println("> d: deep sleep for 3 s (timer wake)...");
      Serial.flush();
      esp_sleep_enable_timer_wakeup(3ULL * 1000000ULL);
      esp_deep_sleep_start();
      break;

    default:
      Serial.printf("? unknown command '%c'\n", c);
      printMenu();
  }
}
