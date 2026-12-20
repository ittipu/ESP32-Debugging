/*
  IoTBhai Full-Stack IoT Engineer Bootcamp
  Chapter 17 · Experiment 5 — Check every I2C call, recover without a reboot
  (Part 3 · deck slide 11 · callback: Ch 13 I2C OLED and scanner)

  Once a second the sketch asks the OLED "are you there?":
    Wire.beginTransmission(0x3C);
    err = Wire.endTransmission();
  and prints the code. Then:
    err == 0  → draw the screen
    err != 0  → print "OLED lost", stop drawing, but keep running
    back to 0 → call oled.begin() again (an OLED that lost power forgot its setup)

  What endTransmission() returns on ESP32 core 3.x:
    0  OK: the device answered (ACK)
    2  NACK: nobody answered (address or data: core 3.x gives 2 for both)
    4  other bus error
    5  timeout: the bus is stuck (default timeout 50 ms)
  The Arduino docs also list 1 and 3: core 3.x never returns them.

  Try this: let it run, pull the OLED off the breadboard (or pull its VCC wire),
  watch the codes, then plug it back in. No reboot.

  Not shown: a true bus hang (a device holding SDA low). The usual fix is ~9 clock
  pulses on SCL, then a STOP. Hard to cause on demand, so idea only.

  Wiring: 1.3" I2C OLED, SH1106 128x64 (same as Ch 13)
    VCC -> 3V3   GND -> GND   SDA -> GPIO 21   SCL -> GPIO 22   address 0x3C

  Library: U8g2 by oliver (Library Manager)

  Serial Monitor: 115200 baud. Expected output:
    OLED found at 0x3C, display started
    [I2C] check #1: endTransmission(0x3C) = 0  OK
    [I2C] check #2: endTransmission(0x3C) = 2  NACK: OLED missing
    [I2C] OLED lost: drawing paused, loop() keeps running
    [I2C] check #3: endTransmission(0x3C) = 2  NACK: OLED missing
    [I2C] check #4: endTransmission(0x3C) = 0  OK
    [I2C] OLED back: oled.begin() again
    [I2C] display restored, no reboot (lost 1x so far)

  Board: ESP32 Dev Module · Arduino core 3.x
*/

#include <Wire.h>
#include <U8g2lib.h>

#define OLED_ADDR 0x3C
#define SDA_PIN   21
#define SCL_PIN   22

U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);

bool     oledOk    = false;
uint32_t checks    = 0;
uint32_t lostCount = 0;

const char *errName(uint8_t err) {
  switch (err) {
    case 0:  return "OK";
    case 2:  return "NACK: OLED missing";
    case 4:  return "other bus error";
    case 5:  return "timeout: bus stuck";
    default: return "unexpected code";
  }
}

uint8_t checkOled() {
  Wire.beginTransmission(OLED_ADDR);
  return Wire.endTransmission();   // 0 = OK
}

void drawScreen() {
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x10_tf);
  oled.drawStr(0, 10, "I2C CHECK  0x3C");
  oled.setFont(u8g2_font_logisoso24_tn);
  char buf[12];
  snprintf(buf, sizeof(buf), "%lu", millis() / 1000);
  oled.drawStr(0, 44, buf);
  oled.setFont(u8g2_font_6x10_tf);
  snprintf(buf, sizeof(buf), "lost: %lu", lostCount);
  oled.drawStr(0, 62, buf);
  oled.drawStr(80, 62, "s up");
  oled.sendBuffer();
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\nChapter 17 · Experiment 5 · I2C check");
  Wire.begin(SDA_PIN, SCL_PIN);

  if (checkOled() == 0) {
    oled.begin();
    oledOk = true;
    Serial.println("OLED found at 0x3C, display started");
  } else {
    Serial.println("OLED not found at 0x3C: check wiring. The sketch keeps checking.");
  }
}

void loop() {
  static uint32_t lastCheck = 0;
  if (millis() - lastCheck < 1000) return;
  lastCheck = millis();

  uint8_t err = checkOled();
  checks++;
  Serial.printf("[I2C] check #%lu: endTransmission(0x3C) = %u  %s\n", checks, err, errName(err));

  if (err && oledOk) {                     // just lost it
    lostCount++;
    Serial.println("[I2C] OLED lost: drawing paused, loop() keeps running");
  }
  if (!err && !oledOk) {                   // just came back
    Serial.println("[I2C] OLED back: oled.begin() again");
    oled.begin();                          // re-init: it may have lost power
    Serial.printf("[I2C] display restored, no reboot (lost %lux so far)\n", lostCount);
  }
  oledOk = (err == 0);

  if (oledOk) drawScreen();                // skip I2C traffic while it's gone
}
