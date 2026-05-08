# Doxygen Guidelines

All project source files use **Doxygen** for API documentation. This document
defines the conventions that the codebase has been written to and that the
project's `Doxyfile` is expected to enforce (see `WS-REQ-DOC-014`).

No `@author` or `@date` tags — `git log` / `git blame` are authoritative for
attribution and history.

## File headers

Every `.c` and `.h` file starts with a Doxygen file block **before any code or
`#include`** (in `.h` files, before the include guard):

```c
/**
 * @file bme280.c
 * @brief BME280 driver — adapter between the Bosch API and the weather station interface.
 * @ingroup drivers
 *
 * Optional longer description paragraph with implementation notes,
 * design rationale, or hardware specifics.
 */
```

- `@file` — must match the actual filename
- `@brief` — one-line summary of what the file provides
- `@ingroup` — module group this file belongs to (see *Module grouping* below)
- Additional paragraphs after `@brief` when the file has non-obvious design
  context (e.g., why forced mode, why CAN init runs after LCD)

Header files place the file block **before** the include guard:

```c
/**
 * @file bme280.h
 * @brief BME280 temperature/humidity/pressure driver interface.
 * @ingroup drivers
 */
#ifndef DRIVER_BME280_H
#define DRIVER_BME280_H
```

## Module grouping

Each module has a `@defgroup` in its primary header. All other files in the
module use `@ingroup`.

| Group | `@defgroup` location | Files |
|-------|---------------------|-------|
| `app` | `state_machine.h` | `config.*`, `status.*`, `log.*`, `state_machine.*` |
| `drivers` | `bme280.h` (or a future `drivers.h`) | `bme280.*`, `gyro.*`, `lcd.*`, `fan.*`, `flash.*` |
| `can` | `can_protocol.h` | `can.*`, `can_tx.*`, `can_rx.*`, `can_protocol.h` |
| `core` | `debug.h` | `debug.*`, `system_clock.*`, `rng.*` |

The `@defgroup` block in the primary header:

```c
/**
 * @defgroup drivers Peripheral Drivers
 * @brief Hardware abstraction for on-board sensors, actuators, and storage.
 * @{
 */
...
/** @} */
```

## Function documentation

**All functions** (public and `static`):

- `@brief` — one-line summary. Add an extra paragraph after `@brief` when
  further explanation helps.
- `@param` — for every parameter. Include units where applicable (e.g.,
  `@param temp Temperature in degrees Celsius`).
- `@return` — for non-void returns. Use `@retval` when documenting specific
  return values:
  ```c
  /**
   * @brief Initialise the on-board gyroscope via BSP.
   *
   * @retval true  BSP_GYRO_Init() succeeded.
   * @retval false BSP reported an error (check SPI5 wiring).
   */
  ```
- `@pre` — when callers must satisfy ordering or state preconditions (e.g.,
  `@pre lcd_driver_init() has been called` for CAN init).
- `@post` — when the function establishes postconditions callers may rely on.
- `@note` — non-obvious behaviour, caveats, or design context that doesn't
  fit in `@brief`:
  ```c
  /** @note Drift is not compensated — angles accumulate error over time. */
  ```
- `@warning` — things that can break if misused:
  ```c
  /** @warning Must not be called from ISR context — uses HAL_Delay(). */
  ```
- `@sa` — cross-reference related functions when the connection isn't
  obvious (e.g., `@sa can_tx_broadcast_bme280`).
- `@todo` — mark incomplete functionality.

## Enums and defines

- Every enum variant gets a trailing `/**< ... */` comment:
  ```c
  typedef enum {
      SYS_STATE_BOOT        = 0x00, /**< Initial state after power-on/reset */
      SYS_STATE_SELFTEST    = 0x01, /**< Running peripheral self-tests */
  } SystemState_t;
  ```
- Every `#define` (in `.c` and `.h` files alike) gets a `@brief` — either a
  trailing `/**< ... */` after the value or a leading `/** ... */` block.
  File-static macros are no exception; Doxygen's default `EXTRACT_STATIC`
  does *not* hide them, and `WARN_AS_ERROR=YES` in `Doxyfile` will fail CI.
- Multi-branch macros (e.g. `#ifdef X / #else / #endif`) need a `@brief` on
  *each* branch's `#define` — Doxygen treats them as separate members.
- Groups of related `#define`s use `@name` grouping with `@{` / `@}`.

## Struct fields

Every struct field gets a trailing `/**< ... */` with units and valid range
where applicable:

```c
typedef struct {
    uint16_t sample_interval_ms;    /**< Measurement interval in ms (100–60000) */
    float    temp_threshold_high;   /**< High temperature alarm in deg C */
} ConfigBme280_t;
```

## Include guard closing comment

`#endif` lines include the guard macro name:

```c
#endif /* DRIVER_BME280_H */
```
