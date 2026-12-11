

# DoseSense

**A 7-box smart pill organizer that reminds you, watches the lids and reports to your phone.**

![MCU](https://img.shields.io/badge/MCU-STM32L4S5VI-03234B?logo=stmicroelectronics&logoColor=white)
![Core](https://img.shields.io/badge/core-Cortex--M4F%20%40%20120%20MHz-blue)
![Wi-Fi](https://img.shields.io/badge/Wi--Fi-ESP32--C3-E7352C?logo=espressif&logoColor=white)
![IDE](https://img.shields.io/badge/IDE-STM32CubeIDE-0A66C2)
![PlatformIO](https://img.shields.io/badge/ESP32-PlatformIO-F5822A?logo=platformio&logoColor=white)



---

## Table of contents

1. [Overview](#overview)
2. [Features](#features)
3. [System architecture](#system-architecture)
4. [Hardware](#hardware)
5. [How it works](#how-it-works)
6. [Firmware structure](#firmware-structure)
7. [Data storage (EEPROM)](#data-storage-eeprom)
8. [ESP32-C3 Wi-Fi bridge](#esp32-c3-wi-fi-bridge)
9. [Building and flashing](#building-and-flashing)
10. [Repository layout](#repository-layout)

---

## Overview

DoseSense is an embedded medication-adherence monitor built around the **STM32 B-L4S5I-IOT01A**
Discovery kit. Each of the **7 pill boxes** has a magnet in its lid and an **A3144 Hall sensor**.
The device knows *which* lid was opened and *when*, compares it with the schedule the user set
up, and gives immediate feedback with a display, LEDs and a buzzer.

At the end of each day an **ESP32-C3** receives a summary over UART and serves a colored
history table over Wi-Fi, so a caregiver can check adherence from any phone or PC on the
same network.

## Features

| | Feature |
|---|---|
| 🕒 | **Dose windows** – each dose is open from 5 min before to 30 min after its time; overlapping windows are cut automatically |
| 🔔 | **Reminder** – 3 beeps at *dose time − 5 min* and a "TAKE NOW!" screen |
| ✅ | **Lid tracking** – 7 Hall sensors via an MCP23017; correct box = green LED, wrong box = red LED + buzzer |
| 🎛️ | **Rotary-encoder setup** – pick a box, set hour and minute, delete a box; everything is saved to EEPROM |
| 💾 | **Power-loss safe** – setup and today's status are stored with magic, version and CRC-16 |
| 📡 | **Wi-Fi history** – ESP32-C3 keeps 60 days of history and serves it over HTTP on port 80 |
| 🐕 | **Watchdog** – independent watchdog (~4 s) refreshed from the non-blocking main loop |

## System architecture

![System block diagram](docs/block_diagram.svg)

The STM32 talks to the DS3231 RTC, AT24C32 EEPROM and MCP23017 over a single **I²C1** bus,
drives the ST7735 display with a bit-banged SPI, and forwards the daily summary to the ESP32-C3
over **UART4**. Debug `printf` output goes to the ST-Link virtual COM port (USART1).

## Hardware

| Part | Role | Interface / address |
|---|---|---|
| STM32 B-L4S5I-IOT01A | Main controller (Cortex-M4F, 120 MHz) | – |
| MCP23017 | 16-bit I/O expander, reads 7 Hall sensors (GPA0–GPA6) | I²C `0x20`, INTA → PD14 |
| 7 × A3144 | Hall sensors, one per pill box (magnet in lid) | open-collector, 5 V supply |
| DS3231 | Real-time clock with CR2032 backup | I²C `0x68` |
| AT24C32 | 4 KB EEPROM | I²C `0x57` |
| ST7735 1.8" TFT | 128 × 160 RGB565 display | software SPI on PC1–PC5 |
| KY-040 | Rotary encoder with push button | PA5 CLK, PA6 DT, PA7 SW |
| Active buzzer | Reminder and wrong-box alarm | PB0 (LOW = sound) |
| LEDs | Green = correct box, Red = wrong box | PB4 / PA2 |
| USER button B2 | Re-enter setup from run mode | PC13 (on board) |
| ESP32-C3 DevKit | Wi-Fi bridge and web server | UART4 115200 8N1 |

### Wiring

> All logic is **3.3 V**. Only the Hall sensors are powered from **5 V**. Share a common GND.

![Wiring diagram](docs/wiring_diagram.svg)

### MCP23017 pin-by-pin

The expander is the part that is easiest to wire wrongly, so it has its own diagram.
Note that **RESET (pin 18) must be tied to 3V3**.

![MCP23017 pinout](docs/mcp23017_pinout.svg)

## How it works

### Application state machine

The firmware is a three-state machine advanced once per main-loop pass. Inputs, alerts and the
UART are polled in *every* state, and the watchdog is refreshed on every pass.

![Application state machine](docs/app_fsm.svg)

| State | What happens |
|---|---|
| **BOOT** | Loads the setup from EEPROM. A valid setup with at least one box goes to RUN, otherwise to SETUP. |
| **SETUP** | The rotary encoder edits the boxes. Alerts are off and lid events are discarded. |
| **RUN** | Tracks the clock, reminders, lid events and missed doses, and sends the daily summary. |

### Setup menu

Everything is done with the rotary encoder only: *turn* to change the value, *push* to confirm.
A box is deleted by choosing `OFF` as its hour; two boxes cannot share the same time.

![Setup menu flow](docs/setup_flow.svg)

### Dose windows

A window is `[dose time − 5 min, dose time + 30 min)`. When another dose starts inside that
range, the earlier window ends where the next one begins.

![Dose window timeline](docs/dose_window.svg)

| Phase | Opening the box means |
|---|---|
| UPCOMING | wrong box |
| REMINDER (−5 min) | taken |
| OPEN (until +30 min) | taken, green LED |
| CLOSED (still pending) | marked **MISSED**, opening is a wrong box |

### Run-mode processing

One pass of `run_mode_run()` is non-blocking: every step returns quickly, so the rest of the
main loop keeps running.

![Run mode processing](docs/run_loop.svg)

## Firmware structure

The code is layered; each layer only calls the layers below it.

![Firmware modules](docs/firmware_modules.svg)

| Layer | Folder | Modules |
|---|---|---|
| Application | `Core/Src/main.c` | `program()` dispatcher (BOOT / SETUP / RUN), polls inputs, refreshes the IWDG |
| Modes and UI | `Core/Src/ui/` | `run_mode`, `setup_menu`, `ui_screens` |
| Dose services | `Core/Src/dose/` | `dose_config`, `dose_schedule`, `dose_today`, `dose_storage`, `dose_alerts`, `lid_monitor` |
| Communication | `Core/Src/comm/` | `esp_link` (UART4 + DMA frames, ACK, resend) |
| Drivers | `Core/Src/devices/` | `encoder`, `button`, `mcp23017`, `ds3231`, `at24c32`, `st7735`, `buzzer`, `led`, `i2c_bus` |
| HAL / CubeMX | `Core/Src/` + `Drivers/` | clock, GPIO, I²C1, UART4 + DMA, USART1, RTC, IWDG |

All headers live in `Core/Inc`.

## Data storage (EEPROM)

Two 32-byte records are kept in the AT24C32. A record is only accepted when its **magic**,
**version** and **CRC-16/CCITT-FALSE** all match; a blank chip or a torn write simply reads as
"no record" (no setup → SETUP mode, no today record → start a fresh day).

![EEPROM memory map](docs/eeprom_map.svg)

## ESP32-C3 Wi-Fi bridge

The ESP32-C3 firmware (`esp32c3/`) receives the daily summary from the STM32, acknowledges it,
stores it in NVS (60 days, round-robin) and serves a history page at `http://<device-ip>/`.

**UART protocol** – ASCII lines `$BODY*XX\n`, where `XX` is the XOR of all `BODY` bytes in hex.

| Direction | Frame | Meaning |
|---|---|---|
| STM32 → ESP32 | `DAY,<YYYYMMDD>,<b1>;…;<b7>,<seq>` | Day summary; each box is `T<HHMM>` taken, `M<HHMM>` missed, `-` not tracked |
| STM32 → ESP32 | `MBOX,<type>,<slot>,<HHMM>,<seq>` | Box event (logged on the ESP32 console) |
| ESP32 → STM32 | `ACK,<seq>` | Frame received |
| ESP32 → STM32 | `WIFI,UP` / `WIFI,DOWN` | Wi-Fi status, repeated every 30 s |

A summary is resent after 500 ms without an ACK (3 tries), then every 30 s until acknowledged.
The web page auto-refreshes every 30 s and shows each day as a table: **green** = taken,
**red** = missed, **grey** = not tracked, plus a *taken / tracked* count.

## Building and flashing

### STM32 firmware

1. Install **STM32CubeIDE** and open this folder as an existing project (`.project` / `.cproject`).
2. Right-click the project → **Refresh**, then **Clean Project** and **Build Project**.
3. Connect the board over USB (ST-Link) and start a debug session (**Run → Debug**).
4. Open the ST-Link virtual COM port at **115200 8N1** to see debug output.

To change pins or peripherals, edit `DoseSense.ioc` in CubeMX and regenerate; user code is kept
inside the `USER CODE` blocks.

### ESP32-C3 firmware

Requires [PlatformIO](https://platformio.org/).

```bash
cd esp32c3
cp include/secrets.h.example include/secrets.h   # then put your Wi-Fi name and password in it
pio run -t upload
pio device monitor                               # prints the IP of the history page
```

`secrets.h` is git-ignored, so your credentials are never committed. The UART pins
(`STM_RX_PIN=4`, `STM_TX_PIN=5`) and baud rate are set in `platformio.ini`.

## Repository layout

```
DoseSense/
├── Core/
│   ├── Inc/                 all headers
│   ├── Src/
│   │   ├── main.c           application state machine
│   │   ├── devices/         hardware drivers
│   │   ├── dose/            schedule, tracking, storage, alerts
│   │   ├── ui/              run mode, setup menu, screens
│   │   ├── comm/            ESP32 link
│   │   └── stm32l4xx_*.c    CubeMX-generated files
│   └── Startup/             startup assembly
├── Drivers/                 STM32 HAL and CMSIS
├── esp32c3/                 Wi-Fi bridge (PlatformIO project)
├── docs/                    diagrams used in this README
├── DoseSense.ioc            CubeMX configuration
```
