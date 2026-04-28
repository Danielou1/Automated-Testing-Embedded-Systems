# Weather Station — Design Document

This document describes the design of the weather station device (the SUT —
System Under Test). It is the reference specification cited by
`requirements.md` and is the authoritative source for protocol formats,
data-point layouts, state-machine behaviour, and peripheral mapping.

The document is descriptive. It states *what the firmware does*. Normative
shall-statements against which the firmware is verified live in
`requirements.md`.

---

## 1. Introduction

The weather station is an embedded device built around the STM32F429I-DISC1
evaluation board. It samples environmental data (temperature, humidity,
pressure, 3-axis angular rate), regulates a 5 V PWM fan to a configurable
target speed, displays status information on the on-board LCD, persists its
configuration across power cycles, and communicates with an external host
over a CAN bus.

Observable behaviour is exposed exclusively through:

- The **CAN bus** (broadcasts, command/response frames).
- The on-board **LCD** (human-readable status).
- Board-level signals observable with a logic analyzer (fan PWM, fan tacho).
- The **USER button** (PA0 / WKUP1) and **NRST** (hard reset).
- The **SWD** debug interface (for invasive inspection with a debugger).

CAN is the only programmable observation channel. The firmware does not
emit debug UART output in the delivered build.

---

## 2. Hardware platform

| Component | Part / details |
|---|---|
| Board | STMicroelectronics STM32F429I-DISC1 Discovery |
| MCU | STM32F429ZIT6 — ARM Cortex-M4F, 180 MHz, FPU |
| Internal flash | 2 MB (firmware + configuration block) |
| SRAM | 192 KB + 64 KB CCMRAM |
| External SDRAM | 64 Mbit (IS42S16400J) — used as LCD framebuffer |
| LCD | 2.4″ QVGA TFT, ILI9341, 240×320 px, SPI-based, driven via LTDC |
| BME280 | Bosch temperature / humidity / pressure sensor, I²C |
| Gyroscope | STMicroelectronics I3G4250D / L3GD20, 3-axis, SPI |
| Fan | Noctua 5 V PWM fan, 4-wire (PWM input, tacho output) |
| CAN transceiver | External USB–CAN adapter on host side; SUT uses the on-chip CAN1 peripheral |
| Reset button | B2 on the board, NRST pin |
| User button | B1 on the board, connected to PA0 / SYS_WKUP1 |
| Debugger | ST-LINK/V2-B on-board, SWD |

---

## 3. Pin and peripheral map

All pins listed below are the concrete pins used by the SUT firmware.

| Peripheral | Pin(s) | AF | Notes |
|---|---|---|---|
| CAN1 RX | PA11 | AF9 | Push-pull. Shared with LTDC R4 — CAN is initialised *after* LCD init to reclaim the pin; only the red channel loses a bit, the display is used white-on-black. |
| CAN1 TX | PA12 | AF9 | Push-pull. Shared with LTDC R5 (same note). |
| I²C3 SCL | PA8 | AF4 | Open-drain. BME280 sensor. 100 kHz standard mode. |
| I²C3 SDA | PC9 | AF4 | Open-drain. BME280 sensor. |
| SPI5 | PF7, PF8, PF9, PC1 | AF5 | Gyroscope. Managed by the on-board BSP driver. |
| TIM3 CH1 | PB4 | AF2 | Fan PWM output. 25 kHz, open-drain (fan provides its own internal pull-up to 5 V). |
| TIM2 CH1 | PA5 | AF1 | Fan tacho input capture. 1 µs timebase. Rising-edge capture. |
| SYS_WKUP1 | PA0 | — | USER button B1 and STANDBY wake pin. `EWUP1` is armed before every STANDBY entry. |
| LTDC + FMC | many | — | On-board LCD and SDRAM. Pins are managed by the board-support package. |

The I3G4250D gyroscope is wired on the board such that its interrupt
outputs land on PA1 and PA2. Those two pins are therefore unusable as
general-purpose inputs regardless of GPIO configuration.

---

## 4. Observable interfaces

| Interface | Direction | Purpose |
|---|---|---|
| CAN1 | bidirectional | Periodic broadcasts (sensor data, state); query/response for status, configuration, log retrieval; commands (maintenance, standby, clear-watchdog, write-config). **Primary programmable observation channel.** |
| LCD | SUT → human | Current state, live sensor values, fan RPM / duty, FAULT countdown, SAFE / STANDBY / MAINTENANCE banners. |
| Fan PWM (PB4) | SUT → external | PWM signal observable with a logic analyzer. Frequency 25 kHz, duty 0..100 %. |
| Fan tacho (PA5) | external → SUT | Tacho pulse train from the Noctua fan, 2 pulses per revolution. Observable with a logic analyzer. |
| USER button B1 | human → SUT | Only input that wakes the device from STANDBY short of a hard reset. |
| NRST | human → SUT | Hard reset from any state. |
| SWD | bidirectional | Debugger connection. Permits invasive state inspection with GDB / OpenOCD. |

---

## 5. System state machine

```
Power-On ──▶ BOOT ──▶ SELFTEST ──▶ ACTIVE ⇄ MAINTENANCE
              │         │             │
              │         │ (failure)   │
              │         ▼             ▼
              │       FAULT         STANDBY
              │         │             │
              │         │ (30 s)      │ (B1 / NRST)
              │         ▼             ▼
              │   NVIC_SystemReset  BOOT
              │
              │ (previous reset was watchdog)
              ▼
            SAFE
              │
              │ (CMD_CLEAR_WATCHDOG)
              ▼
          SELFTEST ──▶ ACTIVE
```

### 5.1 States

| Code | State | Meaning |
|---|---|---|
| 0x00 | BOOT | Very early after reset. Classifies the reset cause and selects the next state. |
| 0x01 | SELFTEST | Runs sensor presence checks (BME280, gyroscope). |
| 0x02 | ACTIVE | Normal operation: sensor broadcasts, fan PID regulation, CAN queries served. |
| 0x03 | MAINTENANCE | Authenticated configuration window. Sensor tasks, fan, and periodic flash write-back are paused. |
| 0x04 | SAFE | Degraded mode entered after a watchdog-triggered reset. Sensor broadcasts suspended, fan at a fixed duty cycle, waiting for `CMD_CLEAR_WATCHDOG`. |
| 0x05 | STANDBY | Low-power mode entered on host command. Only NRST or B1 can wake the device. |
| 0x06 | FAULT | Unrecoverable condition (for example, SELFTEST failure). 30 s countdown then `NVIC_SystemReset`. |

### 5.2 Transitions

| From | To | Trigger |
|---|---|---|
| BOOT | SELFTEST | last reset was anything other than watchdog |
| BOOT | SAFE | last reset reason equals `RESET_REASON_WATCHDOG` |
| SELFTEST | ACTIVE | all sensor init successful |
| SELFTEST | FAULT | any sensor init failed |
| ACTIVE | MAINTENANCE | `CMD_AUTH_MAINT` with correct response |
| MAINTENANCE | ACTIVE | `CMD_EXIT_MAINT` |
| ACTIVE | STANDBY | `CMD_ENTER_STANDBY` |
| STANDBY | BOOT | B1 press (WKUP1) or NRST press |
| SAFE | SELFTEST | `CMD_CLEAR_WATCHDOG` |
| FAULT | — | auto-reset after 30 s via `NVIC_SystemReset` |

### 5.3 Entry actions

- **SELFTEST**: BME280 and gyroscope are probed. Failures are logged as
  per-sensor FATAL entries and the state transitions to FAULT.
- **ACTIVE**: fan PID is enabled and re-seeded. `LOG_CODE_FAN_PID_START`
  (INFO, source FAN) is logged.
- **MAINTENANCE**: sensor tasks, fan task, and periodic config write-back
  are paused. `task_lcd` shows a MAINTENANCE banner.
- **STANDBY**: any dirty configuration is flushed to flash, an INFO log
  entry `LOG_CODE_STANDBY_ENTRY` is written, the LCD is updated with a
  STANDBY panel, `EWUP1` is armed on PA0, and `HAL_PWR_EnterSTANDBYMode()`
  is called.
- **SAFE**: the configuration is flushed to flash, the fan PID is disabled
  and the fan is driven at the fixed duty `cfg.fan.safe_state_duty_cycle`,
  sensor broadcasts (0x100–0x105) are suspended, a single
  `BROADCAST_SAFE_STATE` frame (0x106) is emitted, an ERROR log entry
  `LOG_CODE_SAFE_WATCHDOG_RESET` is written, and MAINTENANCE entry is
  refused for the duration of SAFE.
- **FAULT**: a FATAL log entry is written, the LCD displays a FAULT panel
  with a live countdown, and after `FAULT_AUTO_RESET_TIMEOUT_MS` the device
  resets itself. The next boot classifies the reset as
  `RESET_REASON_FAULT`.

---

## 6. FreeRTOS task structure

| Task | Priority | Stack (words) | Period |
|---|---|---|---|
| `task_can_rx` | 4 | 256 | event-driven (unblocked from CAN RX ISR via task notification) |
| `task_state` | 4 | 512 | 100 ms |
| `task_bme280` | 3 | 512 | `cfg.bme280.sample_interval_ms` |
| `task_gyro` | 3 | 512 | `cfg.gyro.sample_interval_ms` |
| `task_fan` | 3 | 256 | 50 ms |
| `task_config` | 3 | 512 | periodic dirty-flag flush every `CONFIG_WRITE_INTERVAL_MS` |
| `task_lcd` | 2 | 512 | 500 ms |
| `task_watchdog` | 1 | 128 | 100 ms |

All sensor and fan tasks pause themselves whenever the system is not in
ACTIVE (they wake at their normal period, re-check state, and sleep again).

---

## 7. CAN protocol

### 7.1 Parameters

- Bitrate: **500 kbit/s**
- Identifier format: **standard (11-bit)**
- All payload multi-byte fields are **little-endian**.
- All broadcast frames are transmitted with **DLC = 8**.
- Response frames have the DLC required by their payload; unused trailing
  bytes carry zero.

### 7.2 Broadcast frames (SUT → host)

| CAN ID | Name | Bytes 0–3 | Bytes 4–7 |
|---|---|---|---|
| 0x100 | `BROADCAST_BME280_TEMP` | `float temperature_degC` | `uint32_t seq` |
| 0x101 | `BROADCAST_BME280_HUM`  | `float humidity_percent` | `uint32_t seq` |
| 0x102 | `BROADCAST_BME280_PRES` | `float pressure_hPa` | `uint32_t seq` |
| 0x103 | `BROADCAST_GYRO_X` | `float angular_rate_x_dps` | `uint32_t seq` |
| 0x104 | `BROADCAST_GYRO_Y` | `float angular_rate_y_dps` | `uint32_t seq` |
| 0x105 | `BROADCAST_GYRO_Z` | `float angular_rate_z_dps` | `uint32_t seq` |
| 0x106 | `BROADCAST_SAFE_STATE`  | 8 reserved bytes (all zero) | — |

**Sequence counter invariants:**

- The three BME280 frames of one measurement round carry the same `seq`
  value. Consecutive rounds increment `seq` by exactly 1.
- The three gyroscope frames of one measurement round carry the same `seq`
  value. Consecutive rounds increment `seq` by exactly 1.
- The BME280 and gyroscope `seq` counters are independent of each other.

`BROADCAST_SAFE_STATE` is emitted **exactly once** on SAFE entry. It is not
re-transmitted for the duration of SAFE.

While in SAFE, the sensor broadcasts (0x100–0x105) are suspended.

### 7.3 Command frames (host → SUT)

| CAN ID | Name | Byte 0 | Bytes 1–7 |
|---|---|---|---|
| 0x200 | `CMD_READ_STATUS` | `StatusId_t id` | — |
| 0x201 | `CMD_READ_CONFIG` | `ConfigId_t id` | — |
| 0x202 | `CMD_WRITE_CONFIG` | `ConfigId_t id` | value (up to 7 bytes, little-endian) |
| 0x203 | `CMD_ENTER_MAINT` | 0x01 | — |
| 0x204 | `CMD_AUTH_MAINT` | — | bytes 0–3: `uint32_t response` |
| 0x205 | `CMD_EXIT_MAINT` | 0x01 | — |
| 0x207 | `CMD_ENTER_STANDBY` | 0x01 | — |
| 0x208 | `CMD_GET_LOG_ENTRY` | `uint8_t index` (0 = newest) | — |
| 0x209 | `CMD_CLEAR_WATCHDOG` | 0x01 | — |

### 7.4 Response frames (SUT → host)

| CAN ID | Name | Byte 0 | Bytes 1–7 |
|---|---|---|---|
| 0x300 | `RESP_STATUS` | `StatusId_t id` | value (little-endian, layout per §8.3) |
| 0x301 | `RESP_CONFIG` | `ConfigId_t id` | value (little-endian, layout per §8.4) |
| 0x302 | `RESP_AUTH_MAINT` | 0x01 = ACK, 0x00 = NACK | — |
| 0x303 | `RESP_ENTER_MAINT` | — | bytes 0–3: `uint32_t challenge`, bytes 4–7: reserved |
| 0x305 | `RESP_LOG_ENTRY` | `uint8_t level` | byte 1: `uint8_t source`, bytes 2–5: `uint32_t timestamp_seq`, bytes 6–7: low 16 bits of `code` |

### 7.5 Error handling

- A command with an unknown CAN ID is answered with a NACK response on the
  corresponding `0x30x` channel where one exists (for example, an
  unrecognised `ConfigId_t` inside `CMD_READ_CONFIG` returns `RESP_CONFIG`
  with an error sentinel in the payload).
- A command that is valid in principle but not accepted in the current
  state (for example, `CMD_WRITE_CONFIG` outside MAINTENANCE, or
  `CMD_CLEAR_WATCHDOG` outside SAFE) is rejected and takes no effect on
  state.
- A command with a malformed payload (wrong DLC, out-of-range identifier)
  is rejected and does not alter device state.
- The SUT never silently drops a well-formed command; every command yields
  either a response frame or a log entry (or both).

### 7.6 Maintenance authentication

```
Host                                        SUT
 |──── CMD_ENTER_MAINT (0x203) ───────────▶ |
 |                                          |  challenge = RNG(uint32_t)
 |◀─── RESP_ENTER_MAINT (0x303, challenge) ─|
 |                                          |
 |  response = challenge XOR MAINTENANCE_SECRET
 |                                          |
 |──── CMD_AUTH_MAINT (0x204, response) ──▶ |
 |◀─── RESP_AUTH_MAINT (0x302, ACK/NACK) ───|
```

- `MAINTENANCE_SECRET = 0xDEADBEEF`.
- The challenge is generated from the hardware RNG.
- The challenge is valid for `MAINTENANCE_CHALLENGE_TIMEOUT_MS` (5000 ms)
  after it is issued. An `CMD_AUTH_MAINT` received after that window is
  rejected with NACK.
- The challenge is invalidated on use, regardless of whether the
  authentication succeeded or failed. A replay of the same
  `CMD_AUTH_MAINT` is answered with NACK.
- Only one challenge is outstanding at a time; issuing a new
  `CMD_ENTER_MAINT` supersedes any pending challenge.
- Once authenticated, MAINTENANCE is exited by `CMD_EXIT_MAINT`. On exit,
  any dirty configuration is immediately flushed to flash.

---

## 8. Data model

### 8.1 Configuration data points

All configuration is held in a single `Config_t` structure, loaded from
flash on boot. On a CRC mismatch the structure is re-initialised to
defaults and `status.system.config_source` is set to `CONFIG_FROM_DEFAULT`.

Configuration can only be written by the host while the device is in
MAINTENANCE, using `CMD_WRITE_CONFIG`. A dirty flag drives periodic
write-back every `CONFIG_WRITE_INTERVAL_MS`. Immediate flushes occur on
STANDBY entry, SAFE entry, and `CMD_EXIT_MAINT`.

#### BME280 (`cfg.bme280`)

| Field | Type | Default | Units |
|---|---|---|---|
| `sample_interval_ms` | `uint16_t` | 5000 | ms |
| `temp_threshold_high` | `float` | 40.0 | °C |
| `humidity_threshold_high` | `float` | 80.0 | % |
| `pressure_threshold_low` | `float` | 950.0 | hPa |

#### Gyroscope (`cfg.gyro`)

| Field | Type | Default | Units |
|---|---|---|---|
| `sample_interval_ms` | `uint16_t` | 100 | ms |
| `shock_threshold_dps` | `float` | 200.0 | deg/s |

#### Fan (`cfg.fan`)

| Field | Type | Default | Units |
|---|---|---|---|
| `target_rpm` | `uint16_t` | 1500 | RPM |
| `pid_kp` | `float` | 0.2 | — |
| `pid_ki` | `float` | 0.08 | — |
| `pid_kd` | `float` | 0.0 | — |
| `safe_state_duty_cycle` | `uint8_t` | 50 | % (0..100) |

#### Flash (`cfg.flash`)

| Field | Type | Default | Units |
|---|---|---|---|
| `log_interval_s` | `uint16_t` | 300 | s |

### 8.2 Status data points

Read-only from the host side. Accessed via `CMD_READ_STATUS`.

#### System (`status.system`)

| Field | Type |
|---|---|
| `state` | `SystemState_t` |
| `last_reset_reason` | `ResetReason_t` |
| `config_source` | `ConfigSource_t` |
| `uptime_s` | `uint32_t` |

#### BME280 (`status.bme280`)

| Field | Type |
|---|---|
| `sensor_ok` | `bool` |
| `last_temp` | `float` (°C) |
| `last_humidity` | `float` (%) |
| `last_pressure` | `float` (hPa) |
| `threshold_exceeded` | `uint8_t` bitmask — bit 0: temp high, bit 1: humidity high, bit 2: pressure low |

#### Gyroscope (`status.gyro`)

| Field | Type |
|---|---|
| `sensor_ok` | `bool` |
| `shock_detected` | `bool` |
| `current_x_dps` | `float` |
| `current_y_dps` | `float` |
| `current_z_dps` | `float` |

#### Fan (`status.fan`)

| Field | Type |
|---|---|
| `current_rpm` | `uint16_t` |
| `current_duty_cycle` | `uint8_t` (0..100 %) |
| `pid_active` | `bool` |

#### Flash (`status.flash`)

| Field | Type |
|---|---|
| `write_cycles` | `uint32_t` |
| `last_write_ok` | `bool` |

#### Log (`status.log`)

| Field | Type |
|---|---|
| `entry_count` | `uint16_t` |

### 8.3 Status IDs

Byte 0 of `CMD_READ_STATUS` and `RESP_STATUS`. The payload layout in
bytes 1..7 of the response follows the field type of the underlying
`Status_t` member. Multi-field sections are returned as packed
little-endian tuples in the order listed in §8.2.

| Value | Name | Payload |
|---|---|---|
| 0x00 | `STATUS_ID_SYSTEM_STATE` | `uint8_t state` |
| 0x02 | `STATUS_ID_LAST_RESET_REASON` | `uint8_t reason` |
| 0x03 | `STATUS_ID_CONFIG_SOURCE` | `uint8_t source` |
| 0x04 | `STATUS_ID_UPTIME` | `uint32_t uptime_s` |
| 0x10 | `STATUS_ID_BME280` | `uint8_t sensor_ok`, `float temp`, `float humidity`, `float pressure`, `uint8_t threshold_exceeded` — tuple spans bytes 1..7 with `(sensor_ok \| threshold_exceeded)` packed and the three floats compressed by requesting this section as a sequence of sub-frames (see note) |
| 0x20 | `STATUS_ID_GYRO` | `uint8_t sensor_ok`, `uint8_t shock_detected`, `float x`, `float y`, `float z` |
| 0x30 | `STATUS_ID_FAN` | `uint16_t rpm`, `uint8_t duty`, `uint8_t pid_active` |
| 0x50 | `STATUS_ID_FLASH` | `uint32_t write_cycles`, `uint8_t last_write_ok` |
| 0x60 | `STATUS_ID_LOG` | `uint16_t entry_count` |

Sections whose natural tuple exceeds seven payload bytes (BME280, gyro)
are served as multi-frame responses: the SUT emits one `RESP_STATUS` frame
per field using the same `StatusId_t` in byte 0, in the order declared in
§8.2. A host reading such a section observes the fields of a single
measurement cycle.

### 8.4 Config IDs

Byte 0 of `CMD_READ_CONFIG`, `CMD_WRITE_CONFIG`, and `RESP_CONFIG`. The
payload in bytes 1..7 is the raw little-endian representation of the
field's native C type.

| Value | Name | Field | Type |
|---|---|---|---|
| 0x00 | `CONFIG_ID_BME280_INTERVAL` | `cfg.bme280.sample_interval_ms` | `uint16_t` |
| 0x01 | `CONFIG_ID_BME280_TEMP_HIGH` | `cfg.bme280.temp_threshold_high` | `float` |
| 0x02 | `CONFIG_ID_BME280_HUM_HIGH` | `cfg.bme280.humidity_threshold_high` | `float` |
| 0x03 | `CONFIG_ID_BME280_PRES_LOW` | `cfg.bme280.pressure_threshold_low` | `float` |
| 0x10 | `CONFIG_ID_GYRO_INTERVAL` | `cfg.gyro.sample_interval_ms` | `uint16_t` |
| 0x11 | `CONFIG_ID_GYRO_SHOCK_THRESH` | `cfg.gyro.shock_threshold_dps` | `float` |
| 0x20 | `CONFIG_ID_FAN_TARGET_RPM` | `cfg.fan.target_rpm` | `uint16_t` |
| 0x21 | `CONFIG_ID_FAN_PID_KP` | `cfg.fan.pid_kp` | `float` |
| 0x22 | `CONFIG_ID_FAN_PID_KI` | `cfg.fan.pid_ki` | `float` |
| 0x23 | `CONFIG_ID_FAN_PID_KD` | `cfg.fan.pid_kd` | `float` |
| 0x26 | `CONFIG_ID_FAN_SAFE_DUTY` | `cfg.fan.safe_state_duty_cycle` | `uint8_t` |
| 0x30 | `CONFIG_ID_FLASH_LOG_INTERVAL` | `cfg.flash.log_interval_s` | `uint16_t` |

---

## 9. Configuration persistence

- Storage: internal flash, sector 12 (bank 2), base address `0x08100000`.
- Block layout, little-endian:
  `{ uint32_t magic = 0x57534346 "WSCF" ; uint32_t wear_counter ; Config_t config ; uint32_t crc32 }`.
- The CRC32 (ISO-3309 / zlib polynomial) covers the entire block up to
  but not including the CRC word itself — i.e. magic, wear counter, and
  `Config_t` are all integrity-protected.
- On boot the block is read; if magic matches and CRC is valid, the
  configuration is loaded and `status.system.config_source` is set to
  `CONFIG_FROM_FLASH`. Otherwise, defaults are applied and
  `config_source` becomes `CONFIG_FROM_DEFAULT`.
- On each successful write the wear counter is incremented by 1 and
  reflected in `status.flash.write_cycles`.
- Writes erase the whole sector and then program the block word-aligned.

---

## 10. Logging

The device maintains a fixed-size ring buffer of `LogEntry_t` records in
RAM. It does not log to flash.

```c
typedef struct {
    uint32_t    timestamp_seq; /* monotonic sequence, not wall-clock */
    LogLevel_t  level;
    LogSource_t source;
    uint32_t    code;
} LogEntry_t;
```

- Buffer size: `LOG_BUFFER_SIZE` entries (default 64).
- The oldest entry is overwritten when the buffer is full;
  `status.log.entry_count` saturates at `LOG_BUFFER_SIZE`.
- Entries below `LOG_LEVEL` (default `LOG_LEVEL_INFO`) are discarded.
- Entries are retrieved with `CMD_GET_LOG_ENTRY(index)`, where index 0
  returns the newest entry.

### 10.1 Log levels

| Value | Name | Typical use |
|---|---|---|
| 0 | `LOG_LEVEL_DEBUG` | Verbose — not emitted at the default level |
| 1 | `LOG_LEVEL_INFO` | Normal operational events (state transitions, init) |
| 2 | `LOG_LEVEL_WARN` | Abnormal but recoverable conditions |
| 3 | `LOG_LEVEL_ERROR` | Errors requiring attention (SAFE triggers) |
| 4 | `LOG_LEVEL_FATAL` | Unrecoverable errors (FAULT entry) |

### 10.2 Log sources

| Value | Name |
|---|---|
| 0x00 | `LOG_SOURCE_SYSTEM` |
| 0x01 | `LOG_SOURCE_BME280` |
| 0x02 | `LOG_SOURCE_GYRO` |
| 0x03 | `LOG_SOURCE_FAN` |
| 0x04 | `LOG_SOURCE_CAN` |
| 0x05 | `LOG_SOURCE_FLASH` |

### 10.3 Log codes

| Value | Name | Source | Level | Emitted when |
|---|---|---|---|---|
| 0x0001 | `LOG_CODE_STATE_BOOT` | SYSTEM | INFO | BOOT is entered on any reset |
| 0x0002 | `LOG_CODE_STATE_SELFTEST` | SYSTEM | INFO | SELFTEST is entered |
| 0x0003 | `LOG_CODE_STATE_ACTIVE` | SYSTEM | INFO | ACTIVE is entered |
| 0x0004 | `LOG_CODE_STATE_MAINTENANCE` | SYSTEM | INFO | MAINTENANCE is entered |
| 0x0005 | `LOG_CODE_STATE_MAINTENANCE_EXIT` | SYSTEM | INFO | ACTIVE is re-entered from MAINTENANCE |
| 0x0006 | `LOG_CODE_STATE_FAULT` | SYSTEM | INFO | FAULT is entered |
| 0x0007 | `LOG_CODE_SELFTEST_FAIL` | per-sensor | FATAL | SELFTEST finds a sensor not responding |
| 0x0008 | `LOG_CODE_STANDBY_ENTRY` | SYSTEM | INFO | STANDBY is entered |
| 0x0009 | `LOG_CODE_STATE_SAFE` | SYSTEM | INFO | SAFE is entered |
| 0x0010 | `LOG_CODE_FAN_PID_START` | FAN | INFO | PID control loop (re)starts on entry to ACTIVE |
| 0x0021 | `LOG_CODE_SAFE_WATCHDOG_RESET` | SYSTEM | ERROR | Paired with `LOG_CODE_STATE_SAFE` when SAFE is entered because the previous reset was a watchdog reset |
| 0x0023 | `LOG_CODE_SAFE_RESOLVED` | SYSTEM | INFO | SAFE is exited after `CMD_CLEAR_WATCHDOG` |

Every state transition emits exactly one `LOG_CODE_STATE_*` entry at
INFO level from `LOG_SOURCE_SYSTEM`. SAFE entry additionally emits one
ERROR-level `LOG_CODE_SAFE_WATCHDOG_RESET` entry that records the reason.

---

## 11. Watchdog

- Hardware: the STM32F4 Independent Watchdog (IWDG).
- Timeout: `WATCHDOG_TIMEOUT_MS` (default 250 ms).
- Serviced by `task_watchdog` at 100 ms.
- A watchdog expiry triggers a full MCU reset. The next boot classifies
  the reset as `RESET_REASON_WATCHDOG` and the state machine enters SAFE
  instead of SELFTEST.
- IWDG runs in all system states, including SAFE and FAULT, so that a
  hung task is always caught.
- IWDG cannot be frozen in STANDBY on the F429. See §12.

### 11.1 Reset-reason classification

After reset the SUT reads the reset-cause registers and populates
`status.system.last_reset_reason`:

| Reason | `ResetReason_t` | Observed condition |
|---|---|---|
| POWER_ON | 0x00 | Cold power-on |
| WATCHDOG | 0x01 | IWDG expiry |
| PIN | 0x02 | NRST press, or STANDBY exit via NRST |
| STANDBY | 0x03 | Internal — IWDG-triggered reset while in STANDBY (firmware re-enters STANDBY silently, see §12) |
| FAULT | 0x04 | First boot following a FAULT auto-reset |
| WAKEUP | 0x05 | STANDBY exit via B1 (WKUP1) |

`last_reset_reason` reflects only the most recent reset. `RESET_REASON_FAULT`
is reported exclusively on the first boot after a FAULT auto-reset; a
subsequent NRST or cold boot reports its own natural cause.

---

## 12. Power management

### 12.1 STANDBY

- Entered on receipt of `CMD_ENTER_STANDBY` while in ACTIVE.
- Entry sequence: flush dirty configuration to flash → emit an INFO log
  entry → update the LCD with a STANDBY panel → arm `EWUP1` on PA0 →
  call `HAL_PWR_EnterSTANDBYMode()`.
- All CAN traffic ceases.
- Wake sources observed externally:
  - **B1 press** → device wakes and the next boot reports
    `RESET_REASON_WAKEUP`.
  - **NRST press** → device wakes and the next boot reports
    `RESET_REASON_PIN`.

The IWDG cannot be frozen in STANDBY on this MCU. In the absence of a
user wake event, the IWDG expires within roughly 250 ms and causes a
reset. The firmware detects this early in `main()` (`last_reset_reason`
equals `RESET_REASON_STANDBY`) and silently re-enters STANDBY before any
task starts. The externally observable effect is that STANDBY is
persistent: the device remains quiet on CAN and on the LCD until the user
presses B1 or NRST.

### 12.2 FAULT

- Entered when SELFTEST fails (or on any other unrecoverable fault
  produced by the state machine).
- A FATAL log entry is emitted.
- The LCD displays a FAULT panel with a countdown from 30 s.
- After `FAULT_AUTO_RESET_TIMEOUT_MS` (default 30 000 ms) the device
  calls `NVIC_SystemReset()`. The next boot classifies the reset as
  `RESET_REASON_FAULT`.

---

## 13. SAFE state

- **Single entry trigger:** `last_reset_reason == RESET_REASON_WATCHDOG`
  observed during BOOT.
- **Entry actions:**
  - Immediately flush any dirty configuration to flash.
  - Disable the fan PID and drive the fan at
    `cfg.fan.safe_state_duty_cycle` (default 50 %).
  - Suspend broadcasts 0x100 through 0x105.
  - Emit exactly one `BROADCAST_SAFE_STATE` frame (0x106, payload all
    zero). The frame is not repeated for the duration of SAFE.
  - Write an ERROR log entry with code `LOG_CODE_SAFE_WATCHDOG_RESET`.
  - Continue servicing the watchdog.
  - Continue sampling the BME280 and gyroscope internally;
    `status.gyro.shock_detected` still reflects detected shocks but does
    not affect state.
- **Exit:** `CMD_CLEAR_WATCHDOG` releases the SAFE latch; the next tick
  transitions SAFE → SELFTEST → ACTIVE (or FAULT if SELFTEST fails). On
  exit, a `LOG_CODE_SAFE_RESOLVED` INFO entry is written.
- `CMD_CLEAR_WATCHDOG` received outside SAFE has no effect on subsequent
  SAFE entries.
- MAINTENANCE cannot be entered from SAFE.

---

## 14. Fan control

### 14.1 PWM output

- Pin PB4 (TIM3 CH1, AF2), open-drain, 25 kHz, duty 0..100 %.
- `status.fan.current_duty_cycle` is the commanded duty in percent and is
  always in the inclusive range 0..100.

### 14.2 Tacho input

- Pin PA5 (TIM2 CH1, AF1), input capture, 1 µs timebase, rising-edge
  capture.
- The Noctua fan emits 2 tacho pulses per shaft revolution.
- RPM is computed as `RPM = 30_000_000 / pulse_period_us`.
- Pulse periods below 6000 µs are rejected as spurious double-edges to
  suppress the 65 535 RPM reading that would otherwise appear transiently
  during spin-up.

### 14.3 PID controller

- Runs in `task_fan` at 50 ms.
- Control variable: `status.fan.current_rpm`. Setpoint:
  `cfg.fan.target_rpm`. Output: PWM duty cycle.
- Derivative term uses derivative-on-measurement.
- Anti-windup: conditional integration — the integral does not accumulate
  while the output is saturated.
- Enabled in ACTIVE, disabled in every other state.

### 14.4 Safe-state behaviour

In SAFE the PID is disabled and the fan is driven at the fixed duty
`cfg.fan.safe_state_duty_cycle`.

---

## 15. LCD

The 240×320 LCD displays information white-on-black. Contents depend on
the system state:

- **BOOT / SELFTEST:** a brief splash and self-test progress.
- **ACTIVE:** current system state, BME280 readings (temperature,
  humidity, pressure) with units, gyroscope readings (x, y, z), fan RPM
  and duty cycle, threshold indicators.
- **MAINTENANCE:** a MAINTENANCE banner distinguishable at a glance from
  ACTIVE; current configuration source (flash or default).
- **FAULT:** a FAULT banner with a live countdown to auto-reset.
- **SAFE:** a dedicated SAFE panel naming the trigger cause (watchdog
  reset) and instructing the operator to send `CMD_CLEAR_WATCHDOG`.
- **STANDBY:** a brief STANDBY panel shown just before entering low-power
  mode (the LCD is unpowered for the duration of STANDBY).

---

## 16. Enumerations

```c
typedef enum {
    SYS_STATE_BOOT        = 0x00,
    SYS_STATE_SELFTEST    = 0x01,
    SYS_STATE_ACTIVE      = 0x02,
    SYS_STATE_MAINTENANCE = 0x03,
    SYS_STATE_SAFE        = 0x04,
    SYS_STATE_STANDBY     = 0x05,
    SYS_STATE_FAULT       = 0x06,
} SystemState_t;

typedef enum {
    RESET_REASON_POWER_ON = 0x00,
    RESET_REASON_WATCHDOG = 0x01,
    RESET_REASON_PIN      = 0x02,
    RESET_REASON_STANDBY  = 0x03,
    RESET_REASON_FAULT    = 0x04,
    RESET_REASON_WAKEUP   = 0x05,
} ResetReason_t;

typedef enum {
    CONFIG_FROM_FLASH   = 0x00,
    CONFIG_FROM_DEFAULT = 0x01,
} ConfigSource_t;

typedef enum {
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO  = 1,
    LOG_LEVEL_WARN  = 2,
    LOG_LEVEL_ERROR = 3,
    LOG_LEVEL_FATAL = 4,
} LogLevel_t;

typedef enum {
    LOG_SOURCE_SYSTEM = 0x00,
    LOG_SOURCE_BME280 = 0x01,
    LOG_SOURCE_GYRO   = 0x02,
    LOG_SOURCE_FAN    = 0x03,
    LOG_SOURCE_CAN    = 0x04,
    LOG_SOURCE_FLASH  = 0x05,
} LogSource_t;
```

---

## 17. Compile-time constants

| Constant | Value |
|---|---|
| `WATCHDOG_TIMEOUT_MS` | 250 |
| `FAULT_AUTO_RESET_TIMEOUT_MS` | 30 000 |
| `CONFIG_WRITE_INTERVAL_MS` | 30 000 |
| `MAINTENANCE_CHALLENGE_TIMEOUT_MS` | 5 000 |
| `MAINTENANCE_SECRET` | `0xDEADBEEF` |
| `LOG_BUFFER_SIZE` | 64 |
| `LOG_LEVEL` | `LOG_LEVEL_INFO` |
