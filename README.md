# Weather Station — STM32F429I-DISC1

Embedded weather station firmware for the STMicroelectronics STM32F429I-DISC1
Discovery board.

## Overview

The device samples temperature, humidity, and pressure from a BME280, reads a
3-axis angular rate from the on-board L3GD20 / I3G4250D gyroscope, and regulates
a 4-wire PWM fan to a configurable target RPM using a PID controller with
tacho feedback. Live values, the current system state, and any threshold or
shock events are displayed on the on-board 2.4″ QVGA LCD.

The primary programmable interface is CAN. A host can observe periodic
broadcasts (sensor data, system state), issue query and command frames
(configuration read/write, status, log retrieval, maintenance, standby,
watchdog clear), and authenticate into a maintenance mode to persist configuration
changes into internal flash. The full protocol, state machine, and data model
are defined in [`docs/design.md`](docs/design.md); the verification rubric against which the
firmware is graded lives in [`docs/requirements.md`](docs/requirements.md).

This repository is the **System Under Test** for the *Automated Software
Testing for Embedded Systems* master module at THM. It is delivered to student
groups who build an automated test environment around it.

## Features

- **FreeRTOS** application with eight tasks (sensor acquisition, CAN RX/TX,
  fan control, config persistence, LCD, watchdog, state machine).
- **CAN protocol** at 500 kbit/s, standard 11-bit IDs, little-endian payloads:
  - Periodic broadcasts `0x100`–`0x106` (BME280, gyro, SAFE-state notification).
  - Commands `0x200`–`0x209` with matching `0x300`–`0x305` responses.
- **Maintenance mode** gated by a hardware-RNG challenge / XOR-response handshake.
- **Configuration persistence** in internal flash (sector 12, bank 2) with a
  CRC32-protected block and a wear counter; falls back to defaults on corrupt
  block.
- **Fan control** — 25 kHz PWM output and tacho input capture, PID with
  derivative-on-measurement and anti-windup.
- **Watchdog, reset-reason classification, and low-power modes** — IWDG,
  STANDBY (wake via USER button or NRST), FAULT auto-reset, SAFE state
  triggered by watchdog-induced reset.
- **Ring-buffered logging** retrievable over CAN (64 entries, `INFO`..`FATAL`
  levels).

## Hardware

### Platform

| Component | Details |
|---|---|
| Board | STM32F429I-DISC1 Discovery |
| MCU | STM32F429ZIT6 — Cortex-M4F, 180 MHz, FPU, 2 MB flash, 192 KB SRAM |
| On-board LCD | 2.4″ QVGA ILI9341 over LTDC, SDRAM framebuffer |
| On-board gyroscope | STMicro L3GD20 or I3G4250D (rev D), SPI5 |
| On-board buttons | USER `B1` (PA0 / WKUP1) — wakes from STANDBY; `NRST` — hard reset |
| Debugger | ST-LINK/V2-B, SWD, USB Virtual COM Port |

### Required external components

- **Bosch BME280 breakout** — temperature / humidity / pressure sensor (I²C).
- **4-wire PWM fan** — developed against a 5 V Noctua PWM fan (2 tacho
  pulses per revolution). Any 4-wire PWM fan with a tacho output works; tuning
  defaults assume a Noctua-class fan.
- **USB–CAN adapter with SocketCAN support** — e.g. Waveshare USB-CAN-A. The
  firmware drives the on-chip CAN1 peripheral at 500 kbit/s; this is the
  adapter on the host side of the bus.
- **External 5 V supply** for the fan. Do **not** back-feed the board's USB
  rail.

### Wiring

| External signal | Board pin | MCU function | Notes |
|---|---|---|---|
| BME280 SCL | PA8 | I2C3_SCL (AF4) | 100 kHz, internal pull-up; 4.7 kΩ external pull-up recommended. |
| BME280 SDA | PC9 | I2C3_SDA (AF4) | Same pull-up note. |
| BME280 VDD | 3V3 | — | 3.3 V supply. |
| BME280 GND | GND | — | Common ground. |
| BME280 CSB | 3V3 | — | Tie high to select I²C mode (datasheet §6.1). |
| BME280 SDO | GND | — | Tie low for address `0x76` (datasheet §6.2). |
| Fan PWM | PB4 | TIM3_CH1 (AF2) | 25 kHz, open-drain — relies on the fan's internal 5 V pull-up. |
| Fan tacho | PA5 | TIM2_CH1 (AF1) | Input capture on rising edge, 1 µs timebase. Pulses shorter than 6 ms are rejected to suppress transient 65 535 RPM readings. |
| Fan VDD | external 5 V | — | Not the board's USB rail. |
| Fan GND | GND | — | Common with board GND. |
| CAN bus L → H pair | PA11 (RX) / PA12 (TX) | CAN1 (AF9) | Shared with LTDC R4/R5; CAN is initialised after the LCD to reclaim the pins. Adapter labels are MCU-perspective: connect adapter `CAN_RX` → PA11, adapter `CAN_TX` → PA12. |

## Getting started

### Prerequisites

Ubuntu/Debian:

```bash
sudo apt-get update
sudo apt-get install -y cmake make build-essential \
    gcc-arm-none-eabi libnewlib-arm-none-eabi \
    stlink-tools openocd gdb-multiarch
```

Minimum versions: CMake ≥ 3.20, arm-none-eabi-gcc ≥ 10.

### Clone

```bash
git clone <repo-url> weather_station
cd weather_station
```

External C dependencies (FreeRTOS, STM32 HAL, CMSIS, Discovery BSP, BME280 API)
are fetched automatically by CMake `FetchContent` on the first configure — an
internet connection is required for that first run.

| Dependency | Version |
|---|---|
| FreeRTOS Kernel | V11.1.0 |
| STM32F4xx HAL Driver | v1.8.3 |
| CMSIS Core (CMSIS_5) | 5.9.0 |
| CMSIS Device F4 | v2.6.9 |
| 32F429I Discovery BSP | v2.1.8 |
| Bosch BME280 Sensor API | bme280_v3.5.1 |

### Build

```bash
./scripts/build.sh debug      # -g3 -O0, UART diagnostics on
./scripts/build.sh release    # -O2, UART diagnostics off
```

Each configuration gets its own build directory (`build/debug/`,
`build/release/`); switching between them does not re-configure from scratch.

UART diagnostics are gated by the `UART_LOGGING_ENABLED` CMake option
(default `ON` in DEBUG, `OFF` in RELEASE). Override with
`-DUART_LOGGING_ENABLED=OFF|ON` at configure time. The UART1 hardware
(`debug_init()` / `debug_uart_send()` in `src/core/debug.*`) is compiled in
every build regardless of the logging gate, so the port stays available to
other consumers — for example a custom test-runner firmware — even when the
default diagnostics are off.

### Flash

```bash
./scripts/flash.sh debug      # build + flash via ST-LINK
./scripts/flash.sh release
```

### Provisioning a fresh board

On first flash the configuration block in flash sector 12 is empty. The
firmware detects the invalid block and boots with compiled-in defaults,
reporting `status.system.config_source = CONFIG_FROM_DEFAULT`. To seed a
valid block so subsequent boots report `CONFIG_FROM_FLASH`:

```bash
./scripts/openocd.sh            # in a separate terminal
./scripts/provision_device.sh   # GDB-calls config_save_to_flash() on the running firmware
```

To wipe the block and return the device to the unprovisioned state:

```bash
./scripts/wipe_config.sh
```

## Observing and controlling the device

### CAN

Assuming a SocketCAN-capable adapter brought up as `can0` at 500 kbit/s:

```bash
# Watch everything
candump can0

# Read the system state (STATUS_ID_SYSTEM_STATE = 0x00) via CMD_READ_STATUS (0x200)
cansend can0 200#00

# Request the newest log entry via CMD_GET_LOG_ENTRY (0x208)
cansend can0 208#00
```

See [`docs/design.md` §7](docs/design.md) for the complete frame catalogue and data layout.

### UART

In DEBUG builds, the ST-LINK Virtual COM Port exposes structured diagnostics:

```bash
screen /dev/ttyACM0 115200
```

Format: `[SOURCE] message`. Use `[INIT]` lines to confirm peripheral bring-up.

## Debugging

`.vscode/` ships Cortex-Debug launch configurations. With the
`marus25.cortex-debug` extension installed, pressing **F5** builds the DEBUG
firmware, flashes it via OpenOCD, and halts at `main()`.

## Project layout

```
weather-station/
├── CMakeLists.txt              Root build configuration
├── docs/
│   ├── design.md               Device design document (authoritative)
│   ├── requirements.md         Verification rubric (grading document)
│   └── datasheets/             STM32F429 + Discovery datasheets and schematic
├── cmake/
│   ├── stm32f429.cmake         ARM Cortex-M4F toolchain file
│   ├── STM32F429ZITx_FLASH.ld  Linker script
│   └── dependencies.cmake      FetchContent dependency declarations
├── scripts/
│   ├── build.sh                Configure + compile
│   ├── flash.sh                Build + flash via ST-LINK
│   ├── openocd.sh              OpenOCD GDB server for debugging/provisioning
│   ├── provision_device.sh     Seed the flash config block on a fresh device
│   ├── wipe_config.sh          Erase the flash config block
│   └── enter_standby.py        Host helper — sends CMD_ENTER_STANDBY over CAN
├── src/
│   ├── main.c                  HAL init, task creation, scheduler start
│   ├── FreeRTOSConfig.h        FreeRTOS kernel configuration
│   ├── startup_stm32f429xx.s   Vector table and reset handler
│   ├── app/                    State machine, config, status, logging
│   ├── core/                   Debug UART, system clock, RNG, reset reason, PID
│   ├── can/                    Protocol definitions, TX broadcasts, RX dispatch
│   └── drivers/                BME280, gyroscope, fan, flash, LCD
└── test/                       Reserved for student test team
```

## Further reading

- [`docs/design.md`](docs/design.md) — device design: states, transitions, CAN
  protocol, data model, enumerations, pin map.
- [`docs/requirements.md`](docs/requirements.md) — verification requirements
  (Part A) and test-environment requirements (Part B).
