# ESP32 Debugging & Troubleshooting

Code for **Chapter 17** of the **Full-Stack IoT Engineer Bootcamp** by [IoT Bhai](https://www.youtube.com/@IoTBhai).

Seven standalone sketches that teach you how to find out *why* your ESP32 misbehaves: read the Serial output, check the reset reason, decode a crash log, show errors with an LED, detect an I2C fault, measure ADC noise, and cut a big sketch down to a minimal reproducible example.

> *"Don't guess. Read the evidence."*

📺 **Video:** [https://youtu.be/2OVS-jecivc]
📝 **Blog post:** https://iotbhai.io/chapter-17-esp32-debugging/
📚 **Full playlist:** https://www.youtube.com/playlist?list=PL2NeaKs4fcMzFLZ_7MP8Pd75mSjpxnyXi

---

## What you will learn

- Labelled debug output, a `DEBUG` macro that compiles out, and `log_e` / `log_w` / `log_i` with **Core Debug Level**
- Printing `esp_reset_reason()` at boot to see why the board restarted
- The anatomy of a **Guru Meditation Error**: exception, registers, backtrace
- Decoding a backtrace to a file and line number
- Fingerprints of a brownout, a stack overflow, a task watchdog, an I2C fault and ADC noise
- LED blink codes for when there is no Serial Monitor
- Checking an I2C device with `Wire.endTransmission()` and recovering without a reboot
- Measuring ADC noise (min, max, spread) and averaging it away
- Building a minimal reproducible example before asking for help

---

## Hardware

| Part | Used in |
|---|---|
| ESP32 Development Board (ESP32-WROOM-32 DevKit) | All experiments |
| 1.3" I2C OLED, SH1106, 128×64 | Experiment 5 |
| Potentiometer or LDR module | Experiment 6 |
| Jumper wires | Experiments 5 and 6 |

Rule for the series: **one component per experiment**. Experiments 1 to 4 and 7 need only the ESP32 and a USB cable.

### Pins

| Signal | GPIO |
|---|---|
| On-board LED | 2 |
| BOOT button | 0 |
| OLED SDA | 21 |
| OLED SCL | 22 |
| Pot / LDR signal | 34 (ADC1) |

OLED I2C address: `0x3C`.

---

## Software

- **Board:** ESP32 Dev Module (classic ESP32)
- **Arduino core:** `esp32` by Espressif, version **3.x** (IDF 5.x)
- **IDE:** Arduino IDE 2.x
- **Library:** [U8g2](https://github.com/olikraus/u8g2) by olikraus (install from Library Manager, used in Experiment 5)
- **Serial Monitor baud rate:** `115200`

### Core Debug Level

Experiment 1 uses the core's own log macros. In the Arduino IDE, open **Tools → Core Debug Level** and choose the level you want (None, Error, Warn, Info, Debug, Verbose). It is set at compile time, so re-upload the sketch after you change it.

---

## Repository layout

```
ESP32-Debugging/
├── Part-1-See-Inside/
│   ├── Ch17_1_Debug_Output/
│   └── Ch17_2_Reset_Reason/
├── Part-2-Read-The-Crash/
│   └── Ch17_3_Crash_Decode/
├── Part-3-Hardware-Faults/
│   ├── Ch17_4_Blink_Codes/
│   ├── Ch17_5_I2C_Check/
│   └── Ch17_6_ADC_Noise/
├── Part-4-The-Method/
│   ├── Ch17_7_Minimal_Repro/
│   └── Ch17_7b_Minimal_Repro_Cut/
├── LICENSE
└── README.md
```

Each sketch is in its own folder. Open the `.ino` file, select the board and port, and upload.

---

## Experiments

### Part 1: See inside

**Experiment 1 · `Ch17_1_Debug_Output`** (ESP32 only)
Four ways to print the same value, from a bare `Serial.println` to labelled `printf` lines, a `DEBUG` macro and the core's `log_x` macros. It also times what printing costs.
- The `DEBUG` macro compiles the prints out completely when you turn it off.
- Change **Tools → Core Debug Level** and watch which `log_x` lines appear. Each one shows the time, level, file, line and function, like `[  1234][E][file.ino:57] func(): message`.

**Experiment 2 · `Ch17_2_Reset_Reason`** (ESP32 only)
Prints `esp_reset_reason()` at every boot. A Serial menu lets you cause each kind of restart on purpose, then read the reason after the reboot.

| Key | Action |
|---|---|
| `r` | `ESP.restart()` |
| `a` | `abort()` |
| `p` | Panic (bad memory access) |
| `w` | Task watchdog (starve Core 0) |
| `d` | Deep sleep, then read the wake cause |

A boot counter kept in RTC memory shows that the count survives a software restart.

> The ROM boot line (`rst:0x..`) and `esp_reset_reason()` use **different numbering**. They do not match one to one. Print `esp_reset_reason()` in your own sketches.

### Part 2: Read the crash

**Experiment 3 · `Ch17_3_Crash_Decode`** (ESP32 only)
Two deliberate crashes, chosen from the Serial Monitor:

| Key | Crash | Exception |
|---|---|---|
| `n` | Read through a null pointer in `readValue()` | `LoadProhibited` |
| `z` | Divide by zero in `average()` | `IntegerDivideByZero` |

The sketch also prints the **ELF SHA256** of this build, so you can check that the `.elf` file you decode with matches the firmware on the board.

#### How to decode the backtrace

1. **Keep the `.elf` file.** In the IDE choose **Sketch → Export Compiled Binary**. The `.elf` is saved in `<sketch folder>\build\esp32.esp32.esp32\`.
2. **Trigger the crash** and copy the `Backtrace:` line from the Serial Monitor. It looks like `0x400d…:0x3ffb… 0x400d…:0x3ffb…`.
3. **Run `addr2line` from the core's toolchain** on the addresses (the part before each colon is the program counter):

```
xtensa-esp32-elf-addr2line -pfiaC -e <sketch>.ino.elf <addresses>
```

On Windows the tool is inside the Arduino15 packages folder:
`%LOCALAPPDATA%\Arduino15\packages\esp32\tools\esp-x32\<version>\bin\`

The output gives the function, file and line for each address. Start with the first entry that is in **your** file.

> The old *ESP Exception Decoder* plugin works only with Arduino IDE 1.8. For IDE 2.x use `addr2line` as above.

### Part 3: Hardware faults

**Experiment 4 · `Ch17_4_Blink_Codes`** (ESP32 only)
Show an error state with the on-board LED (GPIO 2) when Serial is not available. For example, 2 blinks means "sensor missing" and 3 blinks means "I2C error". The blinking is **non-blocking** (no `delay()` in `loop()`).

**Experiment 5 · `Ch17_5_I2C_Check`** (I2C OLED)
Checks whether the OLED answers, at boot and while running, using the return value of `Wire.endTransmission()`. Unplug the OLED while the sketch runs to see the error, plug it back in, and the sketch re-initialises the display without a reboot.

On core 3.x, `endTransmission()` returns these values:

| Value | Meaning |
|---|---|
| 0 | Success |
| 2 | No acknowledge (address or data NACK, or device not found) |
| 4 | Other error |
| 5 | Timeout |

**Experiment 6 · `Ch17_6_ADC_Noise`** (potentiometer or LDR)
Reads raw `analogRead()` on GPIO 34 and prints the **min, max and spread** for three methods: single raw reads, averaging 16 reads, and averaging 64 reads. Try it with the pin floating, then connected to your pot or LDR.

### Part 4: The method

**Experiment 7 · `Ch17_7_Minimal_Repro`** (ESP32 only)
A larger sketch with a bug in it. Follow the `CUT 1` and `CUT 2` markers to remove code step by step until only the line that breaks is left. At boot it reports a problem from `printReport()`, caused by a division by zero. Set the `APPLY_FIX` switch to see it work.

**`Ch17_7b_Minimal_Repro_Cut`** is the finished result: the same bug in about 11 lines of code, small enough to post in a forum question or a GitHub issue.

---

## Slide-only topics

These are in the video but have no sketch:

- **Brownout:** `Brownout detector was triggered` followed by a reset loop. Usual causes are a weak USB cable or port, motor or relay inrush current, and long thin wires. Fix the power, not the detector.
- **Stack overflow:** seen in Chapter 16.
- **Logic analyser:** a cheap USB logic analyser with PulseView / sigrok can show I2C, UART and SPI timing.
- **JTAG / GDB:** needs an external adapter on the classic ESP32. Covered in the Advanced Bootcamp.

---

## Troubleshooting

| Problem | Likely cause |
|---|---|
| Serial Monitor shows garbage | Baud rate is not `115200` |
| First lines after boot are missing | Add a short wait after `Serial.begin()` |
| `log_x` lines do not appear | Core Debug Level is set too low; re-upload after changing it |
| Decoder gives `??` for every address | The `.elf` does not match the firmware on the board; check the ELF SHA256 |
| OLED sketch does not compile | Install **U8g2** from Library Manager |
| Board keeps resetting on upload or run | Try another USB cable or port |

---

## Part of the bootcamp

| | |
|---|---|
| ⏮️ Previous | Chapter 16: FreeRTOS & Task Management ([ESP32-FreeRTOS](https://github.com/ittipu/ESP32-FreeRTOS)) |
| ⏭️ Next | Chapter 18: Memory Management (coming soon) |

---

## Links

- 🎥 YouTube: https://www.youtube.com/@IoTBhai
- 🌐 Website: https://iotbhai.io/
- 💻 GitHub: https://github.com/ittipu
- 📧 Email: tipu3001@gmail.com

---

## License

MIT. See [LICENSE](LICENSE).
