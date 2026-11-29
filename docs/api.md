<div align="center">
  <img src="/resources/images/logo/gw.png" alt="gpiodWrap Logo" width="260"> 
</div>
<br><br>




## 📖 API Reference `gpiodWrap >= v2.x` & (`gpiodWrapV1 >= v0.1.x` **Partially correct. Will be included in upcoming releases.**)

All public methods, types, and enums live inside the classes. For convenience, common constants and enums are also exposed via `using namespace gpiodwrap;` & `using namespace gpiodwrapv1;`.
<br><br><br>
Quick Navigation
- [1. Chip Initialization & Lifecycle](#1-chip-initialization--lifecycle)
- [2. Type-Safe Pin Configuration](#2-type-safe-pin-configuration)
- [3. Basic Digital I/O & Pin Management](#3-basic-digital-io--pin-management)
- [4. Asynchronous Pulse & Software PWM](#4-asynchronous-pulse--software-pwm)
- [5. Asynchronous Edge Interrupts](#5-asynchronous-edge-interrupts)
- [6. Cycle Counters & Live Runtime Control (`PinFlags`)](#6-cycle-counters--live-runtime-control-pinflags)
- [7. Enums & Configuration Structs](#7-enums--configuration-structs)
- [8. Return & Error Codes](#8-return--error-codes)

---

### 1. Chip Initialization & Lifecycle

| Method | Description |
| :--- | :--- |
| `gpiodWrap()` | Automatically detects the Raspberry Pi GPIO chip (`pinctrl-rp1`, `rp1-gpio`, `bcm2711`, `bcm2835`, etc.). |
| `gpiodWrap(unsigned int chipnum)` | Opens a specific `/dev/gpiochipN` device by index. |
| `int openChip(unsigned int chipnum = auto)` | Opens or re-opens a GPIO chip at runtime. |
| `void closeChip()` | Stops all worker threads, transitions active outputs to a safe high-impedance state, and releases the GPIO chip. |
| `ChipInfo getChipInfo()` | Returns metadata (`file decryptor`, `name`, `label`, `num_lines`, etc.) of the currently active GPIO chip. |

---

### 2. Type-Safe Pin Configuration

Separates input and output modes into distinct `enum class` types (`InputMode` and `OutputMode`), preventing invalid combinations at compile time.

> **Note:** `pin` is the GPIO line number (BCM numbering, **NOT** the physical board pin number).

| Method | Description |
| :--- | :--- |
| `int configurePin(pin, InputMode, debounce_ms = 0, polarity = ACTIVE_HIGH, consumer = "gpiodWrap")` | Configures an input line (`INPUT`, `PULLUP`, `PULLDOWN`, `BIAS_DISABLE`) with optional kernel/hardware debouncing. |
| `int configurePin(pin, OutputMode, polarity = ACTIVE_HIGH, consumer = "gpiodWrap")` | Configures an output line (`OUTPUT`, `OUTPUT_PULLUP`, `OPEN_DRAIN`, `OPEN_SOURCE`, `PUSH_PULL`). |
| `int configurePin(pin, InputMode, PinEdge, debounce_ms = 0, polarity = ACTIVE_HIGH, consumer = "gpiodWrap")` | Configures an input line for edge interrupt detection (`RISING`, `FALLING`, `BOTH`) with optional debouncing. |
| `int configurePin(pin, const PinConfig& cfg)` | Full low-level hardware control via `PinConfig` struct (direction, bias, drive, edge, polarity, debounce, consumer, timestamp unit and event clock source). |

### Quick Example
```cpp
using namespace gpiodwrap;

gpio.configurePin(17, OUTPUT);                 // Standard push-pull output
gpio.configurePin(22, PULLUP, 25);             // Input with pull-up & 25 ms debounce
gpio.configurePin(27, PULLUP, FALLING, 30);    // Interrupt input on falling edge

PinConfig cfg;
    cfg.dir      = INPUT;      // INPUT, OUTPUT
    cfg.bias     = PULLUP;     // PULLUP, PULLDOWN, BIAS_DISABLE
    cfg.edge     = RISING;     // RISING, FALLING, BOTH
    cfg.unit     = MILLIS;     // MILLIS, MICROS
    cfg.consumer = "myGPIO";   // Name of consumer
    cfg.debounce = 40;         // Kernel debounce

gpio.configurePin(23, cfg);

```

---

### 3. Basic Digital I/O & Pin Management

| Method | Description |
| :--- | :--- |
| `int setPin(unsigned int pin, PinValue val)` | Sets an output pin to `HIGH` (`1`) or `LOW` (`0`). |
| `PinValue getPin(unsigned int pin, uint16_t debounce_ms = 0)` | Reads the current logic level (`HIGH`, `LOW`, or `ERROR`) with optional non-blocking debouncing. |
| `PinValue getPinChange(unsigned int pin)` | Detects discrete signal level transitions (`HIGH`, `LOW`, `ERROR`) without creating a background thread. |
| `int resetPin(unsigned int pin, PinValue val = LOW)` | Stops any active worker thread on `pin`, clears queues/counters/flags, and sets an output pin to `val`. |
| `int releasePin(unsigned int pin)` | Resets `pin`, sets outputs to a safe state, and releases the kernel line request. |

---

### 4. Asynchronous Pulse & Software PWM

Both `pulsePin()` and `pwmPin()` run on a lock-free, cache-aligned background engine (`dynamicWorker`) supporting live updates without restarting threads.

| Method | Description |
| :--- | :--- |
| `int pulsePin(unsigned int pin, uint32_t high_us, uint32_t low_us)` | Generates continuous or counted pulses with microsecond `HIGH` and `LOW` durations. |
| `int pulsePin(unsigned int pin, const PinFlags& flags)` | Updates runtime flags (`RUN`, `STOP`, `PAUSE`, `LOOP`, `SEQUENCE`, spin mode, priority, jitter offset) for `pulsePin`. |
| `int pwmPin(unsigned int pin, float duty_cycle, uint32_t frequency_hz)` | Generates microsecond-precision software PWM (`0.0%`–`100.0%` duty cycle at `frequency_hz`). |
| `int pwmPin(unsigned int pin, const PinFlags& flags)` | Updates runtime flags for `pwmPin` on the fly. |

### Quick Example
```cpp
gpio.configurePin(18, OUTPUT);
gpio.pwmPin(18, 50.0f, 1000);   // Start 1 kHz PWM at 50% duty cycle
gpio.pwmPin(18, 85.0f, 1000);   // Smoothly update duty cycle to 85% while running
```
---

### 5. Asynchronous Edge Interrupts

| Method | Description |
| :--- | :--- |
| `int interruptPin(pin, callback, unit = MILLIS, buffer_size = 32, timeout_ns = 50000000)` | Starts an asynchronous edge listener on `pin`. Accepts flexible callbacks: `void()`, `void(int)`, `void(int, PinEdgeLevel)`, or `void(int, PinEdgeLevel, uint64_t)`.|

### Quick Example
```cpp
gpio.configurePin(27, PULLUP, FALLING, 20);
gpio.interruptPin(27, [](int pin, PinEdgeLevel edge, uint64_t timestamp_ms) {
    std::cout << "Interrupt on GPIO " << pin << " at " << timestamp_ms << " ms\n";
});
```
---

### 6. Cycle Counters & Live Runtime Control (`PinFlags`)

Every worker thread (`PulseThread`, `PwmThread`, `InterruptThread`) can be controlled at runtime—or pre-configured before launch—using lock-free atomic cycle counters and 32-bit masked `PinFlags` (`values` + `mask`).

| Method | Description |
| :--- | :--- |
| `int setCycleCount(unsigned int pin, uint32_t count, WorkerType target = AutoThread)` | Sets the number of execution cycles (`0` = infinite). In `SEQUENCE` mode, the worker advances to the next queued entry once `count` cycles complete; in `LOOP` mode, it repeats the latest entry. When `target == AutoThread` and no worker is active yet, `count` is pre-staged across all worker types for `pin`. Returns `0` on success or `-1` on invalid pin/request. |
| `uint32_t getCycleCount(unsigned int pin, WorkerType target = AutoThread)` | Returns the remaining number of cycles/events (`0` when completed or in infinite mode). |
| `int setWorker(unsigned int pin, Worker v, WorkerType target = AutoThread)` | Sets worker state (`RUN`, `STOP`, `PAUSE`). |
| `int setRunMode(unsigned int pin, RunMode v, WorkerType target = AutoThread)` | Switches between continuous (`LOOP`) and queued single-shot (`SEQUENCE`) execution. |
| `int setSpinMode(unsigned int pin, SpinMode v, WorkerType target = AutoThread)` | Selects active spin-wait strategy (`OFF`, `YIELD`, `NOP`, `BUSY`). |
| `int setSpinLatency(unsigned int pin, SpinLatency v, WorkerType target = AutoThread)` | Configures spin latency threshold (`BALANCED`, `INSANE`, `REALTIME`). |
| `int setSpinPriority(unsigned int pin, SpinPriority v, WorkerType target = AutoThread)` | Sets POSIX thread priority (`NONE` [`SCHED_OTHER`], `LOW`, `MEDIUM`, `HIGH`, `MAX` [`SCHED_FIFO`]). |
| `int setJitterOffset(unsigned int pin, uint8_t v)` | Applies a 3-bit OS scheduler latency compensation level (`OFFSET_NONE` through `OFFSET_140`, mapping to `0`–`140 µs` via `resolveJitterOffset()`). Automatically targets the active worker on `pin`. |
| `int setIdleDuration(unsigned int pin, uint16_t v, WorkerType target = AutoThread)` | Configures cooldown/pause duration (`0`–`65535`, scaled by `IdleUnit`) when `Worker::PAUSE` is active. |

#### `WorkerType` Targets
* `AutoThread` *(default)*: Automatically resolves to the currently active worker on `pin` (or pre-stages across all worker slots if none is running yet).
* `PulseThread`: Targets `pulsePin()` operations.
* `PwmThread`: Targets `pwmPin()` operations.
* `InterruptThread`: Targets `interruptPin()` event listeners.

#### OS Scheduler Compensation (`JitterOffset`) & Hardware Presets
`JitterOffset` compensates baseline Linux OS scheduler wakeup latency measurable while idling. Rather than passing arbitrary values, `PinFlags` provides 8 calibrated levels (`0`–`7`) mapped in `20 µs` steps via `resolveJitterOffset(level)`:

| Constant | Level | Compensation (`µs`) | Recommended Target Hardware *(Idle-Calibrated)* |
| :--- | :---: | :---: | :--- |
| `PinFlags::OFFSET_NONE` | `0` | `0 µs` | Disabled / Custom timing |
| `PinFlags::OFFSET_20` | `1` | `20 µs` | Fine-tuning step |
| `PinFlags::OFFSET_40` | `2` | `40 µs` | Fine-tuning step |
| `PinFlags::OFFSET_60` | `3` | `60 µs` | **Raspberry Pi 4 / 5, CM4 / CM5, Pi 400 / 500** *(oscilloscope-calibrated on Pi 5)* |
| `PinFlags::OFFSET_80` | `4` | `80 µs` | **Raspberry Pi 3, CM3** *(oscilloscope-calibrated on Pi 3)* |
| `PinFlags::OFFSET_100` | `5` | `100 µs` | **Raspberry Pi 2, CM2, Zero 2** *(estimated)* |
| `PinFlags::OFFSET_120` | `6` | `120 µs` | **Raspberry Pi 1, CM1, Zero / Zero W** *(oscilloscope-calibrated on Pi 1)* |
| `PinFlags::OFFSET_140` | `7` | `140 µs` | High-load / conservative fallback |

> **Note: `JitterOffset` only takes effect when `SpinMode::OFF` is active. When using any active SpinMode, timing compensation is handled automatically by `spinHybrid()`.

### Quick Example
```cpp
using namespace gpiodwrap;

gpio.configurePin(18, OUTPUT);

// Pre-stage 50 pulses with Pi 4/5 scheduler compensation
gpio.setCycleCount(18, 50);
gpio.setJitterOffset(18, PinFlags::OFFSET_60);
gpio.pulsePin(18, 500, 500);

// Or combine multiple flags atomically in one call:
PinFlags flags;
flags.setRunMode(PinFlags::SEQUENCE)
     .setSpinMode(PinFlags::NOP)
     .setJitterOffset(PinFlags::OFF);
gpio.pulsePin(18, flags);
```

---

### 7. Enums & Configuration Structs

All types live inside `gpiodwrap` / `gpiodwrapv1`.

#### Pin Configuration (`InputMode`, `OutputMode`, `PinEdge`, `PinPolarity`)
* **`InputMode`**: `INPUT`, `PULLUP`, `PULLDOWN`, `BIAS_DISABLE`
* **`OutputMode`**: `OUTPUT`, `OUTPUT_PULLUP`, `OPEN_DRAIN`, `OPEN_SOURCE`, `PUSH_PULL`
* **`PinEdge`**: `NONE`, `RISING`, `FALLING`, `BOTH`
* **`PinPolarity`**: `ACTIVE_HIGH`, `ACTIVE_LOW`
* **`PinValue`**: `LOW` (`0`), `HIGH` (`1`), `ERROR` (`-1`)
* **`PinEdgeLevel`**: `NO_CHANGE`, `IS_RISING`, `IS_FALLING`

#### Worker & Timing Control
* **`WorkerType`**: `AutoThread`, `PulseThread`, `PwmThread`, `InterruptThread`
* **`Worker`**: `RUN` (`0`), `STOP` (`1`), `PAUSE` (`2`)
* **`RunMode`**: `LOOP` *(continuous)*, `SEQUENCE` *(queued single-shot)*
* **`UnitMode`**: `MILLIS` (`0`), `MICROS` (`1`)
* **`InvertMode`**: `DIRECT` (`0`), `INVERT` (`1`)
* **`IdleUnit`**: `MILLIS` (`0`), `MICROS` (`1`)
* **`SpinMode`**: `OFF` (`0`), `YIELD` (`1`), `NOP` (`2`), `BUSY` (`3`)
* **`SpinLatency`**: `BALANCED` (`0`), `INSANE` (`1`), `REALTIME` (`2`)
* **`SpinPriority`**: `NONE` (`SCHED_OTHER`), `LOW`, `MEDIUM`, `HIGH`, `MAX` (`SCHED_FIFO`)

#### `PinConfig` Struct
* **`PinConfig`**: Low-level descriptor combining `direction`, `bias`, `drive`, `edge`, `polarity`, `debounce_ms`, `consumer`, and `event_clock`.

#### `PinFlags` & `UnpackedFlags` Bit-Layout
`PinFlags` uses a 32-bit `values` word paired with a 32-bit `mask` so individual fields can be updated atomically without overwriting unrelated settings:

| Bits | Width | Field | Values / Constants |
| :--- | :---: | :--- | :--- |
| `0..1` | 2-bit | `Worker` | `RUN` (`0`), `STOP` (`1`), `PAUSE` (`2`) |
| `2` | 1-bit | `RunMode` | `LOOP` (`0`), `SEQUENCE` (`1`) |
| `3` | 1-bit | `UnitMode` | `MILLIS` (`0`), `MICROS` (`1`) |
| `4` | 1-bit | `InvertMode` | `DIRECT` (`0`), `INVERT` (`1`) |
| `5` | 1-bit | `IdleUnit` | `MILLIS` (`0`), `MICROS` (`1`) |
| `6..7` | 2-bit | `SpinMode` | `OFF` (`0`), `YIELD` (`1`), `NOP` (`2`), `BUSY` (`3`) |
| `8..9` | 2-bit | `SpinLatency` | `BALANCED` (`0`), `INSANE` (`1`), `REALTIME` (`2`) |
| `10..12` | 3-bit | `SpinPriority` | `NONE` (`0`), `LOW` (`1`), `MEDIUM` (`2`), `HIGH` (`3`), `MAX` (`4`) |
| `13..15` | 3-bit | `JitterOffset` | `OFFSET_NONE` (`0`) .. `OFFSET_140` (`7`) → `resolveJitterOffset()` (`0`–`140 µs`) |
| `16..31` | 16-bit | `idleDuration` | `0` – `65535` (unit defined by `IdleUnit`) |

- [Check pinflags.md](pinflags.md)
  
---

### 8. Return & Error Codes

All status-returning functions return `0` on success or a negative error code on failure. You can translate any error code into a human-readable message at runtime using `getDebugMsg()`.

| Method | Description |
| :--- | :--- |
| `getDebugMsg(int err_num) const` | Returns a descriptive debug string for any `gpiodWrap` or `libgpiod` error code. |

#### Error Code Reference

| Code | Category | Meaning |
| :---: | :---: | :--- |
| `  0` | Success | Operation succeeded (`HIGH` / `LOW` for digital reads). |
| ` -1` | `[APP]` | Chip not found. |
| ` -2` | `[APP]` | Chip not opened. |
| ` -3` | `[APP]` | Line not requested. |
| ` -4` | `[APP]` | Line write failed. |
| ` -5` | `[APP]` | Line read failed. |
| ` -6` | `[APP]` | Line number outside the valid range. |
| ` -7` | `[APP]` | Invalid time unit. |
| ` -8` | `[APP]` | Passed an invalid value. |
| ` -9` | `[APP]` | Thread was not started. |
| `-10` | `[APP]` | Thread cannot be joined. |
| `-11` | `[APP]` | Thread not exist. |
| `-12` | `[APP]` | Thread priority outside the valid range. |
| `-20` | `[GPIOD]` | Line request was not successful. |
| `-21` | `[GPIOD]` | Line request config was not successful. |
| `-22` | `[GPIOD]` | Line settings was not successful. |
| `< 0` | `[SYS]` | Underlying `libgpiod` / POSIX `-errno` failure (e.g., `-EBUSY`, `-EPERM`). |

### Quick Example
```cpp

#include <iostream>
#include <chrono>
#include <thread>

#include "gpiodWrap.hpp"

gpiodWrap gpio;

int main() {

    using namespace gpiodwrap;

    int state_17 = gpio.configurePin(17, INPUT);
    if (state_17 != 0) {
        gpio.getDebugMsg(state_17);
        return -1;
    }

    int state_27 = gpio.configurePin(27, OUTPUT);
        gpio.getDebugMsg(state_27);
        return -1;
    }

    std::cout << "gpiodWrap ready to work!\n";

}

```
