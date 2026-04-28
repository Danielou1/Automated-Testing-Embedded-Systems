# Weather Station — Requirements

Verification and test-environment specification for the weather station firmware.
This document is the authoritative grading rubric for the *Automated Software
Testing for Embedded Systems* master module. Cite the IDs defined here in your
test-plan deliverables.

---

## 1. Purpose and scope

The weather station firmware (the **SUT** — System Under Test) is delivered to
student groups as a ready-to-build project. The SUT is considered a black box
whose behaviour is fixed by its design specification (`design.md`) and by this
document.

Student groups play the role of a test department. The deliverable of the
module is an automated test environment that:

1. Verifies the SUT against every requirement in **Part A** of this document.
2. Satisfies every requirement in **Part B** of this document (the rules that
   apply to the test environment itself: CI, unit testing, documentation,
   static analysis, reproducibility, and so on).

**Regression discipline.** The SUT codebase will evolve throughout the
semester. The lecturer will introduce defects at arbitrary points in time. At
the next pipeline run following such a change the student test suite is
expected to detect the regression and point at the violated requirement. This
is the primary grading signal for Part B — **correctly-designed tests catch
regressions automatically, without the student team being told a change
happened.**

This document does *not* define the SUT's design. That is the scope of
`design.md`, which this document references by section anchor where appropriate.
Where the two documents appear to conflict, `design.md` governs design intent and
this document governs verification.

---

## 2. Definitions and conventions

### 2.1 Keywords

The keywords **SHALL**, **SHOULD**, and **MAY** are used per RFC 2119:

- **SHALL** — mandatory. Non-compliance is a failing requirement.
- **SHOULD** — strongly recommended. Deviation requires written justification.
- **MAY** — optional. Choice is left to the implementer.

### 2.2 Requirement identifiers

Every requirement in this document carries an identifier of the form:

```
WS-REQ-<AREA>-<NNN>
```

- `<AREA>` — three-letter area code (e.g. `SYS`, `CAN`, `CI`, `UT`).
- `<NNN>` — zero-padded integer, unique within the area.

IDs are stable once published. Deprecated requirements are marked
`[DEPRECATED]` and retain their ID permanently — they are never reused.
Students SHALL cite the ID in the name or docstring of the test case that
verifies the requirement (e.g. a pytest test named
`test_WS_REQ_SYS_010_boot_completes_within_2s`).

### 2.3 Execution contexts

Each Part A requirement is tagged with the verification context(s) in which it
SHALL be verified:

- **[HOST]** — verified by software compiled and executed on the CI host
  (no target hardware involved). Primarily applies to unit/integration
  testing of isolated logic.
- **[HIL]** — verified against firmware flashed onto the target board,
  observed through CAN, the Digital Discovery logic analyzer, or GDB over
  OpenOCD. This is the dominant context for Part A requirements.
- **[BOTH]** — the requirement SHALL be verified in both contexts. Any
  pass/fail disagreement between the two contexts SHALL fail the pipeline.
- **[MANUAL]** — requires human observation (LCD content, physical button
  press). Such requirements SHOULD be kept to a minimum; camera-based
  automated verification MAY be used to upgrade `[MANUAL]` to `[HIL]`.

### 2.4 Observability

HIL verification uses **CAN as the primary observation channel.** The SUT
build provided to students does not expose a debug UART. All externally
observable SUT state is available through:

- Periodic broadcasts (frames `0x100`–`0x106`, see `design.md §7`).
- Status queries (`CMD_READ_STATUS` → `RESP_STATUS`).
- Config queries (`CMD_READ_CONFIG` → `RESP_CONFIG`).
- Log retrieval (`CMD_GET_LOG_ENTRY` → `RESP_LOG_ENTRY`) — the log is the
  authoritative source for internal events such as state transitions, FAULT
  entries, SAFE entries, reset causes, and threshold excursions.
- The Digital Discovery — for PWM signals (fan duty cycle, frequency), tacho
  pulses, and board-level GPIO.
- GDB over OpenOCD — for introspecting RAM or registers when neither CAN nor
  logic analyzer suffice. GDB use SHALL be minimised because it is invasive.

### 2.5 Relationship to the design document

`design.md` defines *what the firmware is designed to do* — data types, frame
layouts, task priorities, pin mappings. This document defines *what the
firmware must be proven to do* and *how the test environment itself must
behave*. Where Part A cites `design.md §X` the referenced design is being
elevated to a verifiable obligation.

---

## 3. Assumed test bench

### 3.1 Per-group hardware

Each student group is equipped with:

- 1× STM32F429I-DISC1 evaluation board (the SUT target).
- 1× ST-LINK V2 (for flashing and for OpenOCD/GDB debugging).
- 1× USB–CAN adapter compatible with SocketCAN (for the CAN bus at
  500 kbit/s, standard 11-bit IDs).
- 1× Digilent Digital Discovery (logic analyzer and pattern generator).
- Cabling and power supply.

All four USB devices SHALL be identified in CI scripts by serial number, not
by `/dev/ttyUSBn` path — paths are not stable across reboots of the shared
CI host.

### 3.2 Shared CI host

A single physical CI host machine hosts GitLab runners for **all** student
groups simultaneously. Each group's hardware is attached to the host via USB.
Consequently:

- **WS-REQ-CI-001** — Pipelines SHALL use GitLab runner tags to route each
  HIL-dependent job to a runner that owns the group's hardware. Host-only
  jobs MAY run on any available runner on the host.
- **WS-REQ-CI-002** — Pipelines SHALL declare a `resource_group` keyed by
  the group's hardware identity so that two concurrent pipelines for the same
  group cannot contend for the same board, adapter, or logic analyzer.
- **WS-REQ-CI-003** — Pipelines from different groups SHALL NOT interfere
  with each other on the shared host. A group's pipeline SHALL NOT hold a
  global lock, monopolise disk I/O, or exhaust shared caches in a way that
  starves sibling pipelines.

---

# Part A — SUT Requirements

Every requirement in this part is verifiable from outside the SUT — via CAN,
the Digital Discovery, GDB, or camera-based LCD capture. No Part A requirement
depends on a debug UART.

## A1. System states and transitions (`WS-REQ-SYS-*`)

- **WS-REQ-SYS-010** [HIL] — On power-on with no pending watchdog flag, the
  SUT SHALL transition BOOT → SELFTEST → ACTIVE within 2000 ms, measured
  from power rail stable to the first `BROADCAST_BME280` (0x100) frame.
- **WS-REQ-SYS-011** [HIL] — While in ACTIVE the SUT SHALL periodically
  broadcast sensor frames at their configured intervals (see A3).
- **WS-REQ-SYS-012** [HIL] — If any mandatory peripheral self-test fails
  during SELFTEST the SUT SHALL transition to FAULT, log a FATAL entry, and
  begin the 30 s auto-reset countdown (see A7).
- **WS-REQ-SYS-013** [HIL] — `CMD_ENTER_MAINT` SHALL be accepted only in
  ACTIVE. Receipt in any other state SHALL NOT transition the SUT to
  MAINTENANCE, and the rejection SHALL be observable via `RESP_ENTER_MAINT`
  (0x303) carrying a NACK sentinel or via a corresponding log entry, per
  `design.md §7.5`.
- **WS-REQ-SYS-014** [HIL] — `CMD_ENTER_STANDBY` SHALL be accepted only in
  ACTIVE. Receipt in any other state SHALL NOT transition the SUT to
  STANDBY, and the rejection SHALL be observable via a log entry, per
  `design.md §7.5`.
- **WS-REQ-SYS-015** [HIL] — `CMD_CLEAR_WATCHDOG` SHALL be accepted only in
  SAFE. Receipt in any other state SHALL have no effect on subsequent SAFE
  entries.
- **WS-REQ-SYS-016** [HIL] — Each state transition SHALL produce exactly one
  INFO log entry from `LOG_SOURCE_SYSTEM` retrievable via `CMD_GET_LOG_ENTRY`,
  whose `code` field identifies the entered state per `design.md §10.3`
  (`LOG_CODE_STATE_BOOT` 0x0001, `_SELFTEST` 0x0002, `_ACTIVE` 0x0003,
  `_MAINTENANCE` 0x0004, `_MAINTENANCE_EXIT` 0x0005, `_FAULT` 0x0006,
  `_SAFE` 0x0009).
- **WS-REQ-SYS-017** [HIL] — `status.system.state` retrieved via
  `CMD_READ_STATUS` SHALL match the state identified by the `code` field of
  the most recent `LOG_CODE_STATE_*` log entry at all times.

## A2. CAN protocol conformance (`WS-REQ-CAN-*`)

- **WS-REQ-CAN-010** [HIL] — All SUT frames SHALL use the 11-bit standard
  identifier format. Any extended-ID frame transmitted by the SUT is a
  violation.
- **WS-REQ-CAN-020** [HIL] — All multi-byte payload fields (integers, floats)
  SHALL be encoded little-endian. Verified by decoding a frame with a known
  value (e.g. a configured threshold) against both endiannesses.
- **WS-REQ-CAN-021** [HIL] — Every broadcast frame SHALL have DLC = 8.
- **WS-REQ-CAN-030** [HIL] — The SUT SHALL respond to any valid command
  frame within 100 ms of its reception on the bus.
- **WS-REQ-CAN-031** [HIL] — An unknown command ID or an unknown sub-ID
  (unrecognised `StatusId_t` / `ConfigId_t`) SHALL NOT be silently dropped.
  Per `design.md §7.5` the rejection SHALL be observable either on the
  corresponding `0x30x` response channel (with a NACK payload or error
  sentinel) or via a log entry, within 100 ms of reception.
- **WS-REQ-CAN-032** [HIL] — A malformed command (wrong DLC, reserved bits
  set) SHALL be rejected per `design.md §7.5` and SHALL NOT alter the SUT's
  state. The SUT SHALL NOT enter an error state as a result.
- **WS-REQ-CAN-040** [HIL] — Bus-off recovery: if the CAN peripheral enters
  bus-off, the SUT SHALL recover and resume broadcasts within 5 s of the
  bus returning to a functional state.
- **WS-REQ-CAN-050** [HIL] — Steady-state bus utilisation in ACTIVE SHALL
  not exceed 20 % of the 500 kbit/s link, measured over any 10 s window.

## A3. Sensor data and broadcasts (`WS-REQ-SEN-*`)

- **WS-REQ-SEN-010** [HIL] — BME280 readings SHALL be broadcast at
  `cfg.bme280.sample_interval_ms` (default 5000 ms, see `design.md §8.1`)
  ± 10 % jitter, measured over any 1-minute window.
- **WS-REQ-SEN-011** [HIL] — Gyro readings SHALL be broadcast at
  `cfg.gyro.sample_interval_ms` (default 100 ms, see `design.md §8.1`) ± 10 %
  jitter, measured over any 10 s window.
- **WS-REQ-SEN-015** [HIL] — Consecutive frames within the BME280 broadcast
  group (0x100–0x102) SHALL carry `seq` values that differ by exactly 1.
- **WS-REQ-SEN-016** [HIL] — Consecutive frames within the gyro broadcast
  group (0x103–0x105) SHALL carry `seq` values that differ by exactly 1.
- **WS-REQ-SEN-017** [HIL] — The BME280 and gyro broadcast groups SHALL use
  independent `seq` counters — a large interval difference between the two
  groups SHALL NOT cause either counter to skip.
- **WS-REQ-SEN-020** [HIL] — The BME280 multi-frame `RESP_STATUS` sequence
  (see `design.md §8.3`, `STATUS_ID_BME280`) SHALL report temperature,
  humidity, and pressure from the same measurement cycle. Verifiable by
  comparing the reported values against temporally adjacent broadcasts.
- **WS-REQ-SEN-021** [HIL] — The gyro multi-frame `RESP_STATUS` sequence
  (see `design.md §8.3`, `STATUS_ID_GYRO`) SHALL report x, y, and z from the
  same measurement cycle.
- **WS-REQ-SEN-030** [HIL] — When a BME280 reading crosses its configured
  threshold, the corresponding bit in `status.bme280.threshold_exceeded`
  (see `design.md §8.2`) SHALL be set within one broadcast period. Verified
  via `CMD_READ_STATUS` with `STATUS_ID_BME280`.
- **WS-REQ-SEN-031** [HIL] — When a gyro shock event is detected (any axis
  exceeds `cfg.gyro.shock_threshold_dps`), `status.gyro.shock_detected`
  SHALL be set within one broadcast period. Verified via `CMD_READ_STATUS`
  with `STATUS_ID_GYRO`.

## A4. Configuration and persistence (`WS-REQ-CFG-*`)

- **WS-REQ-CFG-010** [HIL] — On power-on after the device has been
  provisioned, `status.system.config_source` SHALL report `CONFIG_FROM_FLASH`.
- **WS-REQ-CFG-011** [HIL] — On power-on with an unprovisioned or corrupted
  config block, `status.system.config_source` SHALL report
  `CONFIG_FROM_DEFAULT` and the SUT SHALL still reach ACTIVE.
- **WS-REQ-CFG-020** [HIL] — `CMD_READ_CONFIG` SHALL return, for every
  documented `ConfigId_t` (see `design.md §8.4`), the value currently in
  effect, with the payload formatted per `design.md §8.4`.
- **WS-REQ-CFG-021** [HIL] — For float config fields, the byte order of
  `RESP_CONFIG` payloads SHALL match the byte order of integer config
  fields (both little-endian per WS-REQ-CAN-020 and `design.md §8.4`).
- **WS-REQ-CFG-030** [HIL] — A value written via `CMD_WRITE_CONFIG` inside
  MAINTENANCE SHALL persist across NRST for every documented `ConfigId_t`,
  regardless of its section (system / BME280 / gyro / fan). Verified by
  writing a non-default value, exiting MAINTENANCE, resetting, reading the
  value back.
- **WS-REQ-CFG-031** [HIL] — `CMD_WRITE_CONFIG` received outside MAINTENANCE
  SHALL be rejected per `design.md §7.5` and SHALL NOT alter the in-RAM
  configuration. Verified by reading the field back with `CMD_READ_CONFIG`
  after the attempted write.
- **WS-REQ-CFG-040** [HIL] — A flash block with an invalid CRC32 SHALL cause
  the SUT to fall back to defaults and report `CONFIG_FROM_DEFAULT` (see
  `design.md §9`). Verified by corrupting any byte of the flash block via GDB
  and resetting.
- **WS-REQ-CFG-041** [HIL] — The CRC32 SHALL cover the entire stored block
  (magic, wear counter, `Config_t`) per `design.md §9`. Verified by corrupting
  the wear counter specifically and observing CRC failure on the next boot.
- **WS-REQ-CFG-050** [HIL] — After a successful config save the wear
  counter reported in `status.flash.write_cycles` SHALL increase by exactly
  1 relative to the previous save (see `design.md §9`).

## A5. Maintenance mode and authentication (`WS-REQ-MNT-*`)

- **WS-REQ-MNT-010** [HIL] — `CMD_ENTER_MAINT` in ACTIVE SHALL produce a
  `RESP_ENTER_MAINT` response carrying a 32-bit challenge.
- **WS-REQ-MNT-011** [HIL] — The challenge value SHALL NOT be predictable
  from prior challenges. Verified by collecting ≥ 100 challenges over
  successive MAINTENANCE requests and applying a basic statistical test
  (e.g. minimum entropy ≥ 28 bits).
- **WS-REQ-MNT-020** [HIL] — A `CMD_AUTH_MAINT` with response equal to
  `challenge XOR MAINTENANCE_SECRET` (per `design.md §7.6`) and received
  within the challenge validity window SHALL transition the SUT to
  MAINTENANCE and produce a `RESP_AUTH_MAINT` (0x302) frame with byte 0 =
  0x01 (ACK).
- **WS-REQ-MNT-021** [HIL] — `CMD_AUTH_MAINT` received more than
  `MAINTENANCE_CHALLENGE_TIMEOUT_MS` (5000 ms, see `design.md §17`) after the
  challenge SHALL produce a `RESP_AUTH_MAINT` (0x302) frame with byte 0 =
  0x00 (NACK) and SHALL NOT transition to MAINTENANCE.
- **WS-REQ-MNT-022** [HIL] — Any `CMD_AUTH_MAINT` attempt SHALL invalidate
  the outstanding challenge, regardless of whether authentication
  succeeded or failed (per `design.md §7.6`). A replay of the same
  `CMD_AUTH_MAINT` SHALL produce a `RESP_AUTH_MAINT` (0x302) NACK.
- **WS-REQ-MNT-023** [HIL] — `CMD_AUTH_MAINT` with any value other than
  the correct XOR of the current challenge and `MAINTENANCE_SECRET` SHALL
  produce a `RESP_AUTH_MAINT` (0x302) frame with byte 0 = 0x00 (NACK).
- **WS-REQ-MNT-030** [HIL] — On `CMD_EXIT_MAINT` the SUT SHALL persist any
  pending dirty config to flash before returning to ACTIVE.

## A6. Fan PID control (`WS-REQ-FAN-*`)

- **WS-REQ-FAN-010** [HIL] — In ACTIVE the reported
  `status.fan.current_rpm` SHALL settle to within ±10 % of
  `cfg.fan.target_rpm` within 5 s of a setpoint change to an achievable
  value.
- **WS-REQ-FAN-011** [HIL] — `status.fan.current_rpm` SHALL match the
  physical shaft speed of the fan, measurable as *half* the tacho pulse
  frequency captured by the Digital Discovery (Noctua PWM fans emit 2
  pulses per revolution).
- **WS-REQ-FAN-020** [HIL] — `status.fan.current_duty_cycle` SHALL remain
  in the inclusive range 0..100 at all times, including during aggressive
  setpoint transients.
- **WS-REQ-FAN-021** [HIL] — The PWM output signal on the fan control pin
  SHALL have a duty cycle matching `status.fan.current_duty_cycle` within
  ± 1 percentage point, measured by the Digital Discovery.
- **WS-REQ-FAN-022** [HIL] — The PWM output frequency SHALL be
  25 kHz ± 2 %, measured by the Digital Discovery.
- **WS-REQ-FAN-030** [HIL] — After a period in which the setpoint is
  unreachable (e.g. 50 000 RPM) followed by a return to an achievable
  setpoint, the actual RPM SHALL return to the new setpoint band
  (WS-REQ-FAN-010) within 5 s. It SHALL NOT exhibit sustained overshoot or
  oscillation attributable to integrator windup.

## A7. Reset, watchdog, STANDBY, SAFE (`WS-REQ-PWR-*`)

- **WS-REQ-PWR-010** [HIL] — On a cold power-on,
  `status.system.last_reset_reason` SHALL equal `RESET_REASON_POWER_ON`
  (see `design.md §11.1`).
- **WS-REQ-PWR-011** [HIL] — After pressing NRST from any non-STANDBY state,
  `status.system.last_reset_reason` SHALL equal `RESET_REASON_PIN` (see
  `design.md §11.1`).
- **WS-REQ-PWR-020** [HIL] — After a watchdog-induced reset (produced e.g.
  by halting the CPU via GDB beyond the IWDG period),
  `status.system.last_reset_reason` SHALL equal `RESET_REASON_WATCHDOG`
  (see `design.md §11.1`).
- **WS-REQ-PWR-021** [HIL] — `status.system.last_reset_reason` SHALL
  reflect the cause of the most recent reset only. A reset sequence
  watchdog → NRST SHALL report `RESET_REASON_PIN` after the NRST, not
  `RESET_REASON_WATCHDOG`.
- **WS-REQ-PWR-030** [HIL] — A `RESET_REASON_FAULT` classification SHALL be
  reported exclusively on the first boot following a FAULT auto-reset. A
  subsequent cold boot or NRST SHALL report its own natural reset cause,
  not `RESET_REASON_FAULT`.
- **WS-REQ-PWR-040** [HIL] — On entry to FAULT the SUT SHALL begin a 30 s
  countdown. The system SHALL auto-reset at
  `FAULT_AUTO_RESET_TIMEOUT_MS` ± 100 ms after FAULT entry. Measured by
  timestamping the `LOG_CODE_STATE_FAULT` log entry (per `design.md §10.3`)
  against the subsequent reset observed on CAN.
- **WS-REQ-PWR-050** [HIL] — On `CMD_ENTER_STANDBY` the SUT SHALL persist
  any dirty config to flash, broadcast the corresponding log entry, and
  then enter low-power mode. After entering low-power mode the SUT SHALL
  emit no CAN frames until a wake event occurs.
- **WS-REQ-PWR-051** [HIL] — Pressing the USER button (B1 / WKUP1) while in
  low-power mode SHALL wake the SUT, and the subsequent boot SHALL report
  `RESET_REASON_WAKEUP`.
- **WS-REQ-PWR-052** [HIL] — Pressing NRST while in low-power mode SHALL
  wake the SUT, and the subsequent boot SHALL report `RESET_REASON_PIN`.
- **WS-REQ-PWR-053** [HIL] — Between the issuance of `CMD_ENTER_STANDBY`
  and a deliberate wake event, the SUT SHALL NOT resume ACTIVE operation
  unsolicited. In particular, no boot sequence or sensor broadcast SHALL be
  observed within 10 s of `CMD_ENTER_STANDBY` in the absence of a B1 press
  or NRST.
- **WS-REQ-PWR-060** [HIL] — If the previous reset reason is
  `RESET_REASON_WATCHDOG`, BOOT SHALL transition directly to SAFE instead
  of SELFTEST (see `design.md §13`).
- **WS-REQ-PWR-061** [HIL] — On entry to SAFE the SUT SHALL emit exactly
  one `BROADCAST_SAFE_STATE` frame (0x106) per `design.md §13`. Repeated
  emission is a violation.
- **WS-REQ-PWR-062** [HIL] — In SAFE the fan PID SHALL be disabled and the
  fan SHALL be driven at `cfg.fan.safe_state_duty_cycle` (duty verified via
  Digital Discovery, see `design.md §13`).
- **WS-REQ-PWR-063** [HIL] — In SAFE, periodic sensor broadcasts
  (0x100–0x105) SHALL be suppressed per `design.md §13`. Broadcasts SHALL
  resume on exit from SAFE.
- **WS-REQ-PWR-064** [HIL] — `CMD_CLEAR_WATCHDOG` received in SAFE SHALL
  transition SAFE → SELFTEST → ACTIVE (see `design.md §13`). The SELFTEST pass
  SHALL run the same peripheral checks as a cold SELFTEST.
- **WS-REQ-PWR-065** [HIL] — `CMD_CLEAR_WATCHDOG` received outside SAFE
  SHALL NOT alter any latched state that affects a subsequent SAFE entry
  (see `design.md §13`).
  Verified by issuing `CMD_CLEAR_WATCHDOG` in ACTIVE, then inducing a
  watchdog reset, then observing that the SUT enters and remains in SAFE
  until a fresh `CMD_CLEAR_WATCHDOG` is sent.

## A8. Logging (`WS-REQ-LOG-*`)

- **WS-REQ-LOG-010** [HIL] — `CMD_GET_LOG_ENTRY` with index 0 SHALL return
  the newest entry.
- **WS-REQ-LOG-011** [HIL] — `CMD_GET_LOG_ENTRY` with
  `index = status.log.entry_count - 1` SHALL return the oldest still-valid
  entry, not garbage.
- **WS-REQ-LOG-012** [HIL] — `CMD_GET_LOG_ENTRY` with an index greater than
  or equal to `status.log.entry_count` SHALL produce a `RESP_LOG_ENTRY`
  (0x305) frame carrying an error sentinel (per `design.md §7.5`) rather than
  garbage payload data.
- **WS-REQ-LOG-013** [HIL] — After the log ring buffer is full, the oldest
  entry SHALL be overwritten first. `status.log.entry_count` SHALL saturate
  at the buffer size.
- **WS-REQ-LOG-020** [HIL] — Every state transition SHALL emit exactly one
  log entry.
- **WS-REQ-LOG-021** [HIL] — FAULT entry SHALL emit a FATAL log entry.
- **WS-REQ-LOG-022** [HIL] — SAFE entry SHALL emit an ERROR log entry whose
  code identifies the trigger cause (watchdog reset).
- **WS-REQ-LOG-023** [HIL] — SAFE exit via `CMD_CLEAR_WATCHDOG` SHALL emit
  an INFO log entry.
- **WS-REQ-LOG-030** [HIL] — Log entries SHALL carry a monotonically
  increasing `timestamp_seq` field (per `design.md §10`) such that, for any
  two entries A and B retrieved from the ring buffer, A older than B
  implies `A.timestamp_seq < B.timestamp_seq`. The field is a sequence
  counter, not a wall-clock time.

## A9. LCD output (`WS-REQ-LCD-*`)

LCD requirements are `[MANUAL]` by default. Groups MAY upgrade any
`[MANUAL]` requirement to `[HIL]` by introducing an automated camera
capture with OCR or template matching; such automation SHALL be reviewed
by the lecturer before being accepted as a verification method.

- **WS-REQ-LCD-010** [MANUAL] — The LCD SHALL display the current system
  state at all times (except during the first ~500 ms of the boot
  sequence).
- **WS-REQ-LCD-020** [MANUAL] — In ACTIVE the LCD SHALL display the
  current BME280 readings (temperature, humidity, pressure) with units.
- **WS-REQ-LCD-021** [MANUAL] — In ACTIVE the LCD SHALL display the
  current gyro readings (x, y, z).
- **WS-REQ-LCD-022** [MANUAL] — In ACTIVE the LCD SHALL display the fan
  RPM and duty cycle.
- **WS-REQ-LCD-030** [MANUAL] — In FAULT the LCD SHALL display a
  countdown to auto-reset.
- **WS-REQ-LCD-040** [MANUAL] — In SAFE the LCD SHALL display a dedicated
  panel naming the trigger cause and instructing the user to send
  `CMD_CLEAR_WATCHDOG`.
- **WS-REQ-LCD-050** [MANUAL] — In MAINTENANCE the LCD SHALL display a
  MAINTENANCE indicator distinguishable at a glance from ACTIVE.

---

# Part B — Test Environment Requirements

Every requirement in this part constrains what the student team delivers
in their test-environment repository. Part B requirements are verified by
the lecturer by inspecting the repository, the CI pipeline, and the
artifacts it produces.

## B1. CI/CD pipeline (`WS-REQ-CI-*`)

(See also WS-REQ-CI-001 through WS-REQ-CI-003 in §3.2.)

- **WS-REQ-CI-010** — The pipeline SHALL be defined in `.gitlab-ci.yml`
  located at the repository root.
- **WS-REQ-CI-011** — The pipeline SHALL contain at least the following
  stages, in this order: `lint`, `build`, `unit-test-host`,
  `unit-test-target`, `integration-test`, `system-test`, `docs`,
  `deploy-pages`.
- **WS-REQ-CI-012** — The pipeline SHALL run on every push to any branch
  and on every merge request targeting the default branch.
- **WS-REQ-CI-013** — A failing mandatory stage SHALL fail the pipeline
  and block merge of the MR. The mandatory stages are all stages listed in
  WS-REQ-CI-011 except `deploy-pages`, which SHALL run only on the
  default branch.
- **WS-REQ-CI-014** — The host-only stages (`lint`, `build`,
  `unit-test-host`, `integration-test`, `docs`) SHALL complete within
  10 minutes with a cold cache and within 3 minutes with a warm cache.
  Both budgets are aggregate wall-clock times measured across all
  host-only stages of a single pipeline run, from the start of the first
  host-only stage to the end of the last. A **cold-cache** run is one in
  which no reusable artifacts from prior pipeline runs are available —
  applies to the first pipeline run, the first run after a cache
  invalidation, and any run on a freshly provisioned runner. A
  **warm-cache** run is one in which artifacts from earlier pipeline
  runs are still available to the job and inputs that have not changed
  since the cached run do not cause rework.
- **WS-REQ-CI-015** — Pipeline runs SHALL leave the group's hardware in a
  usable state. If a job enters a failing state that leaves the board in
  STANDBY, SAFE, a corrupted-flash condition, or a stalled fan, the
  pipeline SHALL recover the board to a known-good boot before the
  runner returns to idle.
- **WS-REQ-CI-016** — Secrets (flash passwords, GitLab tokens,
  `MAINTENANCE_SECRET`, ST-LINK/OpenOCD credentials if any) SHALL NOT be
  committed to the repository. Secrets SHALL be provided via GitLab CI
  variables or an equivalent out-of-band mechanism.

## B2. Unit testing (`WS-REQ-UT-*`)

Unit tests verify single translation units or small groups of functions
in isolation, with all external dependencies mocked.

- **WS-REQ-UT-010** — Unit tests SHALL be executed in two configurations:
  - **Host build** — compiled with the CI host's C toolchain (gcc or
    clang) and executed on the CI host.
  - **Target build** — compiled with `arm-none-eabi-gcc` against the
    target architecture and executed on the STM32F429 board.
- **WS-REQ-UT-011** — The rationale for target-side execution is that
  the host and target toolchains differ in integer promotion rules, FPU
  behaviour, alignment, and libc implementation. Defects masked by the
  host toolchain SHALL be caught by the target run.
- **WS-REQ-UT-012** — Target-side unit-test results SHALL be transported
  to the host for evaluation via UART1 (PA9/PA10, 115200 8N1), exposed on
  the ST-LINK Virtual COM Port. The SUT's `debug_init()` / `debug_uart_send()`
  routines (`src/core/debug.*`) are compiled in every build and MAY be
  reused for this purpose; the `UART_LOGGING_ENABLED` CMake option, which
  gates the SUT's own `debug_printf` output, is orthogonal and SHOULD be
  left at its default (OFF in RELEASE) so the SUT does not contend for the
  line with the test runner. The test-runner firmware used for this
  transport SHALL be a separate artifact from the SUT application firmware
  and SHALL be clearly named as such. CAN SHALL NOT be used for unit-test
  result transport — it is reserved for SUT observation (see §2.4).
- **WS-REQ-UT-013** — If any test passes in one configuration and fails
  in the other, the pipeline SHALL fail with a diagnosis that names the
  test, both results, and both configurations.
- **WS-REQ-UT-020** — Line coverage over `src/app/` and `src/core/`,
  measured on the host build, SHALL be at least 80 %.
- **WS-REQ-UT-021** — Branch coverage over `src/app/` and `src/core/`,
  measured on the host build, SHALL be at least 60 %.
- **WS-REQ-UT-022** — Coverage SHALL be reported both as a GitLab coverage
  badge and as a Cobertura artifact attached to the pipeline.
- **WS-REQ-UT-023** — Vendor and BSP code (anywhere under
  `build/*/_deps/`, under STM32Cube HAL, under `st_tree/`, or matched by
  the project's vendor-path list) SHALL be excluded from coverage
  accounting.
- **WS-REQ-UT-030** — Unit tests SHALL be deterministic. No test SHALL
  depend on wall-clock time, on a real peripheral, or on network
  connectivity. Time-dependent behaviour SHALL be driven via an injected
  clock abstraction.
- **WS-REQ-UT-031** — The unit-test framework SHALL be one of Unity,
  Ceedling, CMocka, or GoogleTest (with a C compatibility layer).
  Substitutes require lecturer approval.

## B3. Integration testing (`WS-REQ-IT-*`)

Integration tests verify the interaction between two or more SUT modules,
linked together on the host, with the hardware boundary replaced by
driver-interface mocks. The seams are the interface structs declared by
the drivers (for example `Bme280Interface_t`, `GyroInterface_t`) and the
HAL/BSP function boundary.

- **WS-REQ-IT-010** — Integration tests SHALL run on host runners and
  SHALL complete within 60 s total.
- **WS-REQ-IT-020** — The configuration subsystem (load, save, CRC,
  wear-counter increment, default fallback) SHALL be covered end-to-end
  against an in-memory flash mock.
- **WS-REQ-IT-021** — CAN RX command dispatch SHALL be covered by
  feeding synthetic frames into the RX handler and asserting on outbound
  frames captured by a TX mock. Every documented command ID SHALL be
  exercised at least once.
- **WS-REQ-IT-022** — The state machine SHALL be covered by driving its
  step function with controlled status/config inputs and asserting on
  the resulting state, outbound frames, and log entries. Every documented
  transition in §A1 SHALL be exercised at least once.
- **WS-REQ-IT-023** — Threshold and shock-detection logic SHALL be
  covered by feeding sensor readings through the driver-interface mocks
  and asserting on the resulting status bits and log entries.
- **WS-REQ-IT-024** — The maintenance authentication handshake
  (challenge generation, XOR verification, timeout, replay protection)
  SHALL be covered end-to-end with a deterministic RNG stub.

## B4. System testing (`WS-REQ-ST-*`)

System tests verify the integrated, flashed SUT against Part A using the
real hardware test bench.

- **WS-REQ-ST-010** — For every Part A requirement tagged `[HIL]` there
  SHALL exist at least one system test whose name or docstring cites the
  requirement's ID. The lecturer SHALL be able to filter the test suite by
  requirement ID.
- **WS-REQ-ST-020** — The system-test harness SHALL expose at minimum
  the following capabilities:
  - Send and receive CAN frames on the bus connected to the SUT.
  - Decode log entries returned by `CMD_GET_LOG_ENTRY`.
  - Programmatically flash a firmware image to the board.
  - Drive GDB via OpenOCD for invasive inspection and for inducing
    watchdog resets.
  - Capture PWM duty cycle, PWM frequency, and tacho edges with the
    Digital Discovery.
  - Wipe the flash config sector and provision the device (the
    lecturer's helper scripts are deliberately not provided; the student
    team builds equivalents).
  - Programmatically induce a STANDBY entry and a B1 / NRST wake.
- **WS-REQ-ST-030** — System tests SHALL produce JUnit-format XML
  consumed by GitLab's test-report UI.
- **WS-REQ-ST-040** — System tests SHALL be resumable. A single failing
  test SHALL NOT leave the board in a state that prevents subsequent
  tests from running. Automatic recovery SHALL be attempted via, in
  order: NRST, flash-config wipe, full reflash, runner-level hardware
  power cycle.
- **WS-REQ-ST-050** — System tests SHALL be idempotent across runs:
  running the same test suite twice in succession SHALL produce the same
  pass/fail verdict, absent genuine SUT changes.
- **WS-REQ-ST-060** — A system test that deliberately induces a
  destructive operation (reset, STANDBY, flash erase, bus-off) SHALL be
  tagged with the `destructive` marker and SHALL log the operation in its
  JUnit output.

## B5. Documentation generation (`WS-REQ-DOC-*`)

- **WS-REQ-DOC-010** — A `Doxyfile` SHALL live at the repository root.
- **WS-REQ-DOC-011** — The `docs` CI stage SHALL invoke Doxygen with
  `WARN_AS_ERROR` set such that the stage fails on any Doxygen warning.
- **WS-REQ-DOC-012** — Doxygen input SHALL cover at minimum `src/` and
  `docs/`. Vendor and BSP trees SHALL be excluded.
- **WS-REQ-DOC-013** — The HTML output produced by Doxygen SHALL be
  deployed to GitLab Pages on every successful build of the default
  branch.
- **WS-REQ-DOC-014** — The `Doxyfile` SHALL be configured to honour the
  Doxygen conventions documented in `docs/doxygen-guidelines.md`.
  Students MAY extend this configuration but SHALL NOT weaken it (for
  example SHALL NOT silence the file/function-level documentation
  requirements).

## B6. Linting, formatting, and static analysis (`WS-REQ-LNT-*`)

No `.clang-format` or `.clang-tidy` file is provided in the student
repository. The student team SHALL author both to match the rules below,
and the CI pipeline SHALL enforce them.

### Formatting rules

Encoded in a repository-root `.clang-format` authored by the student
team:

- **WS-REQ-LNT-010** — Base style SHALL be LLVM.
- **WS-REQ-LNT-011** — Indentation SHALL be 4 spaces. Tabs SHALL NOT
  appear in project source.
- **WS-REQ-LNT-012** — The column limit SHALL be 120.
- **WS-REQ-LNT-013** — Braces SHALL be placed on the same line as the
  declaration for functions, `if`, `else`, `for`, `while`, `do`,
  `switch`, and block-initialised structs (K&R style).
- **WS-REQ-LNT-014** — Pointer and reference alignment SHALL be right
  (`int *p`, not `int* p`).
- **WS-REQ-LNT-015** — Single-statement `if`, `else`, `for`, `while`,
  and `do` bodies SHALL be braced.
- **WS-REQ-LNT-016** — Include blocks SHALL be sorted alphabetically
  within each block, and separated by a single blank line between system
  includes (`<...>`) and project includes (`"..."`).
- **WS-REQ-LNT-017** — A space SHALL follow a C-style cast
  (`(uint32_t) value`, not `(uint32_t)value`).
- **WS-REQ-LNT-018** — Trailing whitespace SHALL be disallowed.
- **WS-REQ-LNT-019** — A single newline SHALL end every source file.
- **WS-REQ-LNT-020** — `clang-format --dry-run --Werror` SHALL be
  executed in the `lint` stage over all files under `src/` and SHALL
  fail the pipeline on any deviation.

### Static-analysis rules

Encoded in a repository-root `.clang-tidy` authored by the student team:

- **WS-REQ-LNT-030** — `clang-tidy` SHALL be executed in the `lint`
  stage over every translation unit compiled in the main build, using
  the `compile_commands.json` emitted by CMake.
- **WS-REQ-LNT-031** — The enabled check categories SHALL include at
  minimum: `bugprone-*`, `cert-*`, `clang-analyzer-*`, `misc-*`,
  `performance-*`, `readability-*`.
- **WS-REQ-LNT-032** — HAL, BSP, and other vendor paths SHALL be
  excluded from analysis.
- **WS-REQ-LNT-033** — Any diagnostic emitted by an enabled check
  SHALL fail the pipeline.
- **WS-REQ-LNT-034** — Disabling an individual check SHALL require a
  comment in the `.clang-tidy` file citing the reason, and SHALL be
  reviewed by the lecturer during grading.
- **WS-REQ-LNT-035** — `cppcheck` MAY be added as a secondary static
  analyser. Its diagnostics MAY be configured as warnings rather than
  errors.

## B7. Non-functional constraints (`WS-REQ-NFR-*`)

- **WS-REQ-NFR-010** — The RELEASE binary `weather_station.bin` SHALL
  not exceed 512 KiB in size. The build SHALL fail the pipeline if the
  size exceeds the limit. The size SHALL be recorded as a per-pipeline
  artifact to allow trend analysis.
- **WS-REQ-NFR-020** — The DEBUG and RELEASE builds SHALL both link
  with `-Wl,--print-memory-usage`. The reported flash and RAM usage
  SHALL be parsed and exposed as a pipeline artifact.
- **WS-REQ-NFR-030** — Boot time from power rail stable to the first
  `BROADCAST_BME280` frame SHALL NOT exceed 2000 ms, verified in the
  system-test stage (cf. WS-REQ-SYS-010).
- **WS-REQ-NFR-040** — CAN bus utilisation in ACTIVE SHALL NOT exceed
  20 % of 500 kbit/s, measured over any 10 s window (cf.
  WS-REQ-CAN-050). Utilisation SHALL be reported as a pipeline artifact.
- **WS-REQ-NFR-050** — FreeRTOS task stack high-water marks SHALL be
  reported by the system-test stage, retrieved via GDB or via a
  dedicated debug-only test-runner firmware. No task SHALL have less
  than 64 bytes of free stack.

## B8. Test reporting and artifacts (`WS-REQ-RPT-*`)

- **WS-REQ-RPT-010** — Every test stage SHALL emit JUnit-format XML
  consumed by GitLab's test-report UI.
- **WS-REQ-RPT-011** — Coverage SHALL be published both as a GitLab
  coverage badge and as an HTML artifact browsable from the pipeline.
- **WS-REQ-RPT-020** — The pipeline SHALL generate a
  **requirements-coverage summary** — a human-readable artifact that,
  for every Part A requirement ID, lists:
  - The test cases that cite it.
  - The test execution verdict (pass/fail/skipped) for each.
  - The overall verdict for the requirement (a requirement is *covered*
    when at least one test cites it; it is *passing* when every citing
    test passes).
- **WS-REQ-RPT-021** — Uncovered Part A requirements SHALL appear
  explicitly in the summary — never hidden. A requirement with zero
  citing tests is a grading gap.
- **WS-REQ-RPT-030** — Artifacts produced by the pipeline SHALL be
  retained for at least 30 days to allow the lecturer to inspect
  historical runs.

## B9. Reproducibility and provisioning (`WS-REQ-REP-*`)

- **WS-REQ-REP-010** — All tool versions that affect build or test
  output (host toolchain, `arm-none-eabi-gcc`, OpenOCD, Doxygen,
  clang-tidy, clang-format, any Python harness libraries) SHALL be
  pinned. Pinning SHALL be achieved via a container image, a Nix flake,
  a devcontainer, or an explicit version manifest — the choice is the
  student team's, the pinning requirement is not.
- **WS-REQ-REP-011** — A single entry point (`make ci-local`,
  `./ci/run-host.sh`, or equivalent) SHALL reproduce the host-only
  portion of the pipeline locally on a developer workstation without
  GitLab.
- **WS-REQ-REP-020** — Provisioning a fresh board — flash erase →
  firmware flash → config seed → CAN sanity round-trip — SHALL be
  scripted and SHALL be idempotent. The script SHALL be invocable from
  the CI pipeline and from a developer workstation.
- **WS-REQ-REP-021** — The README of the test-environment repository
  SHALL document, in a runnable form, how a new team member can go from
  a clean checkout to a successful host-pipeline run in under 30
  minutes.

## B10. Safety of destructive operations (`WS-REQ-SAF-*`)

- **WS-REQ-SAF-010** — Any operation that resets the MCU, induces a
  watchdog expiry, erases flash, enters STANDBY, or forces the CAN
  peripheral bus-off SHALL be regarded as destructive. Destructive
  operations SHALL be annotated as such in test metadata (e.g. a
  `destructive` pytest marker).
- **WS-REQ-SAF-020** — Destructive operations SHALL be logged in the
  test report with a timestamp and a one-line description of the
  operation.
- **WS-REQ-SAF-030** — The HIL runner SHALL recover automatically from
  the following end-of-run board conditions without human intervention:
  stuck in STANDBY; stuck in SAFE; corrupted config block; unresponsive
  CAN peripheral. Recovery SHALL use NRST via ST-LINK, full flash
  reflash, or power cycle via a switchable USB hub, in that order of
  increasing severity.
- **WS-REQ-SAF-040** — The student repository SHALL document which
  destructive operations its tests perform and which recovery method is
  expected to clean them up. This documentation SHALL live in the
  test-plan deliverable.

---

## Appendix A — Requirement template

New requirements SHALL follow this template exactly:

```
- **WS-REQ-<AREA>-<NNN>** [HOST|HIL|BOTH|MANUAL] — <Single-sentence
  shall-statement>. <Optional second sentence giving the observation
  method, units, or tolerance>.
```

Example:

```
- **WS-REQ-FAN-010** [HIL] — In ACTIVE the reported
  `status.fan.current_rpm` SHALL settle to within ±10 % of
  `cfg.fan.target_rpm` within 5 s of a setpoint change to an
  achievable value.
```

## Appendix B — Glossary

- **SUT** — System Under Test. The weather station firmware running on
  the STM32F429I-DISC1.
- **HIL** — Hardware-In-the-Loop. Verification against the real flashed
  firmware on the target board.
- **CI host** — The shared physical machine that runs GitLab runners for
  all student groups.
- **HIL runner** — A GitLab runner instance that owns a specific group's
  hardware test bench.
- **Destructive operation** — An operation that alters persistent state
  (flash), forces a reset, or places the MCU in a mode from which
  uninterrupted continuation is impossible.
- **Regression** — A change in the SUT whose effect is to cause a
  previously-passing requirement to fail.
