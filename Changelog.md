# Changelog â€“ gpiodWrap
**Author:** Kay Donau

All notable changes to **gpiodWrap** will be documented in this file.

---

## [2.0.1] - 2026-12-17

> **License Change:** Switched to **MIT**.

### Added
- **Runtime Interrupt Control Overload:**
  - `interruptPin(pin, const PinFlags&)`: Updates runtime worker control flags (`RUN`, `PAUSE`, `STOP`, idle duration, run mode, and spin priority) without restarting or re-registering the callback.

### Changed
- **Absolute `steady_clock` Deadline Scheduling in `dynamicWorker()`:** Replaced relative post-`setPin()` waits in active `MICROS` spin modes (`spinMode() != PinFlags::OFF`) with an absolute `std::chrono::steady_clock` edge schedule (`next_edge`) so the `setPin()` `ioctl`/PCIe round-trip no longer accumulates onto every half-period.
  - Polls directly against `next_edge` in `PinFlags::BUSY` mode and polls the sub-microsecond remainder after `spinHybrid()` in hybrid spin modes to eliminate `1 µs` truncation jitter.
  - Resets `next_edge = now` when falling behind the syscall ceiling to prevent catch-up bursts, and clears schedule state across `PAUSE` intervals and empty queues.
  - Raises the documented Raspberry Pi 5 (`libgpiod` v2, RP1) userspace limit in `MICROS` mode to **`500 kHz`** (`1 µs` half-period, `2.000 µs` period); short-duration stress tests without long-term stability guarantees peaked at `625 kHz` (`800 ns` / `800 ns`).

### Fixed
- **C++17 Overload Resolution in `interruptPin()`:** Constrained the callback template via `std::enable_if_t` so passing non-`const` `PinFlags` selects the `const PinFlags&` overload instead of triggering the callback `static_assert`, aligned the `(int, uint64_t)` callback check, and updated the fallback `static_assert` message to English.
- **Consumer Lifetime & Initial Output Level in `lineRequest()`:** Stored the consumer label safely per line in `StaticLineData` and applied `initial_val` when requesting output lines.
- **Interrupt Event Draining in `interruptWorker()`:** Added a null check on the line request before buffer allocation and drained stale kernel edge events via a shared helper before signaling `ready`, after both timed and untimed `PAUSE` intervals (via `was_paused`), and on worker exit.

---

## [2.0.0] - 2026-11-29

> **License Change:** Switched to the **GNU General Public License v3.0 (GPLv3)**.
>
> **Major Release Notice:** Due to fundamental architectural improvements, **v2.0.0** introduces breaking API changes. Existing user code must be adapted to the new `gpiodWrap` structureâ€”the gains in performance, determinism, and type safety make it well worth the upgrade.

### Architecture & Performance
- **Lock-Free Fixed-Array Architecture:** Replaced dynamic `std::map` lookups and heavy mutex locking with fixed-size, cache-aligned per-line arrays (`static_line_data`, `line_threads`, `pulse_flags`, `pwm_flags`, `irq_flags`). Each GPIO line now owns a dedicated memory region optimized to fit cleanly into the CPU cache.
- **32-Bit Packed Atomic `PinFlags`:** Introduced a lock-free 32-bit bitfield register (`LineFlags` / `PinFlags`) per worker type, allowing runtime updates to worker states (`RUN`, `PAUSE`, `STOP`), run modes (`LOOP`, `SEQUENCE`), timing strategies (`AUTO`, `SLEEP`, `HYBRID`, `BUSY`), idle cooldowns, and thread priorities without mutex contention or thread restarts.
- **Timing Engine (`idle_offset` & `spinHybrid`):**
  - *Idle Offset Calibration:* Calibrates the mathematical timing baseline during idle states to compensate for Linux kernel scheduling latency, minimizing baseline jitter regardless of system load.
  - *Hybrid Spin Mechanism:* The `spinHybrid` timing mode absorbs dynamic CPU load fluctuations by sleeping for coarse intervals and actively spinning on the CPU core during tight final time margins.
- **POSIX Realtime Scheduling (`SCHED_FIFO` / `SCHED_OTHER`):** Added per-worker realtime thread priority control (`NONE`, `LOW`, `MEDIUM`, `HIGH`, `MAX`) via `pthread_setschedparam` with graceful fallback when running without root privileges.
- **ARMv6 & Cross-Pi Compatibility:** Replaced `std::atomic<bool>` flags with 32-bit `std::atomic<uint32_t>` operations to guarantee lock-free execution (`LDREX`/`STREX`) even on legacy single-core Raspberry Pi 1 / Zero (ARMv6) boards. Built against C++17/C++20 standards with an optimized CMake build system across Raspberry Pi 1 through 5.
- **Hardware & Kernel Debouncing:** Input debouncing now leverages Linux kernel `hrtimer` intervals or native hardware debouncing on Raspberry Pi 5 (RP1).

### Type-Safe Pin Configuration
- **Split `InputMode` & `OutputMode` Enums:** Separated pin directions into strictly typed `InputMode` (`INPUT`, `PULLUP`, `PULLDOWN`, `BIAS_DISABLE`) and `OutputMode` (`OUTPUT`, `OUTPUT_PULLUP`, `OPEN_DRAIN`, `OPEN_SOURCE`, `PUSH_PULL`) enums, eliminating invalid combinations (such as output interrupts) at compile time.
- **Three-Tier Configuration API:**
  - *Beginner / Standard:* Simple one-liners like `configurePin(pin, PULLUP, 20)` or `configurePin(pin, OUTPUT)`.
  - *Interrupt Input:* Dedicated `configurePin(pin, InputMode, PinEdge, debounce)` overload.
  - *Expert / Full Control (`PinConfig` Struct):* Full low-level hardware control over direction, bias, drive, edge detection, active-low polarity, debounce, consumer label, and event clock source (`MONOTONIC` / `REALTIME`).

### Added
- **`pulsePin()`:** Asynchronous, lock-free pulse generator supporting both direct duration parameters (`high_duration`, `low_duration`) and live `PinFlags` control.
- **`pwmPin()`:** Microsecond-precision software PWM generator (`duty_cycle`, `frequency_hz`) backed by the unified `dynamicWorker` engine with live parameter and flag updates.
- **`interruptPin()`:** Unified asynchronous edge-interrupt listener supporting flexible callbacks (`void()`, `void(int)`, `void(int, PinEdgeLevel)`, `void(int, uint64_t)`, `void(int, PinEdgeLevel, uint64_t)`), selectable timestamp units (`NANOS`, `MICROS`, `MILLIS`), one-shot mode (`SEQUENCE`), and cooldown pauses via `PinFlags`.
- **`getPinChange()`:** Monitors a GPIO pin for a specific level transition via polling.
- **`getChipInfo()`:** Retrieves metadata (name, label, line count) for the active GPIO chip.
- **`resetPin()`:** Safely stops active worker threads on a line and resets the pin to a defined logic level.
- **`releasePin()`:** Releases the kernel line request and clears all associated line settings and resources.
- **`getDebugMsg()`:** Returns a readable text of the API error codes.

### Changed
- **`configurePin()`:** Redesigned around `InputMode`, `OutputMode`, `PinEdge`, and `PinConfig` with integrated kernel/hardware debouncing.

### Fixed
- **`findChip()`:** An edge case regarding chip detection has been resolved for various Raspberry Pi board revisions, with optimizations implemented for compatible OS and kernel versions.

### Removed
- **`getDebouncedEventLocked()`:** Replaced by native kernel/hardware debouncing and the new `interruptWorker`.
- **`blinkPin()`:** Superseded by the far more flexible `pulsePin()` and `pwmPin()` engines.
- **`bindInterrupt()` / `watchInterrupt()` / `unbindInterrupt()`:** Consolidated into the streamlined `configurePin()` + `interruptPin()` + `resetPin()`/`releasePin()` workflow.
- **`All errors & debug methods`:** Replacement `getDebugMsg()`.

---

## [1.2.2] - 2026-10-01

> **POSIX Async-Signal-Safe Signal Handling:** Refactored signal handling to strictly comply with POSIX asynchronous signal safety, eliminating potential deadlocks, data corruption, or undefined behavior.
>
> Signal handling can now be disabled at compile time (see README and v1.2.2 discussions for details).

### Fixed
- **`setupSignalHandling()`:** Now manages signal setup and launches the dedicated watchdog thread.
- **`gpiodWrap()`:** Removed redundant signal-disabling logic from the constructor.
- **`getPinErrorNum()`:** Fixed error code return value.
- **`watchInterrupt()`:** Properly evaluates pin values and returns the requested edge direction.

---

## [1.2.1] - 2026-09-29

> Signal handling can now be flexibly disabled via the constructor, allowing user applications to retain full control over `SIGINT` and `SIGTERM`.

### Added
- **`gpiodWrap()`:** Default constructor with automatic chip detection and `SignalHandling::Enabled`.
- **`gpiodWrap(SignalHandling sh)`:** Constructor overload using `enum class SignalHandling` (`Enabled` / `Disabled`, default `Enabled`).
- **`gpiodWrap(pin)`:** Constructor overload for targeted chip selection.
- **`getStrErr()`:** Returns a human-readable description of global `ErrorRegister` flags.
- **`getStrErrPin(pin)`:** Returns a human-readable description of pin-specific errors.

### Changed
- **`getErrorStr()`:** Completely rewritten and split into `getStrErr()` and `getStrErrPin()`.

### Fixed
- Signal handling edge cases, `watchInterrupt()`, `signalHandler()`, and `getPinErrorNum()` (`return 0;`).

---

## [1.2.0] - 2026-09-26

> **Focus Areas:** Thread safety, safe pin default states, structured error handling, and decoupled event processing.
> **CMake Build System:** Simplified compilation of example applications.

### Added
- **`getPinEvent(pin, debounce_ms)`:** Reads pin edge events with integrated software debouncing and returns `PinEvent` (`IS_RISING`, `IS_FALLING`, `NO_EVENT`).
- **`bindInterrupt(pin, dir, edge, debounce_ms)`:** Registers and configures a GPIO line for edge interrupt detection.
- **`unbindInterrupt(pin)`:** Unregisters the interrupt for the given pin and terminates its worker thread.
- **`watchInterrupt(pin, callback)`:** Starts interrupt monitoring and dispatches events to `void()` or `void(int)` callbacks.
- **Global Error Register API:** `anyGlobalError()`, `hasGlobalError(enum)`, `getGlobalErrorNum()`, `clearGlobalErrors()`, `clearGlobalError(enum)`.
- **Pin Error Register API:** `anyPinError(pin)`, `hasPinError(pin, enum)`, `getPinErrorNum(pin)`, `clearPinErrors(pin)`, `clearPinError(pin, enum)`.
- **Error Descriptions:** `getErrorStr()`, `getErrorStr(enum)`, `getErrorStr(pin)`, `getErrorStr(enum, pin)`.
- **`softPwm(pin, percent, frequency)`:** Replaced `pwmPin()` with microsecond-precision (`high_us`, `low_us`) timing and lock-free runtime duty cycle updates without restarting threads.

### Internal / Private Improvements
- **`registerPin()`:** Centralized GPIO line setup using the `libgpiod` v2 API (`gpiod_line_settings`, `gpiod_line_config`, `gpiod_request_config`).
- **`PinState` Struct:** Centralized per-pin resource management (requests, threads, PWM states, and debounce instances).
- **`InterruptWorker`:** Dedicated worker thread backed by a thread-safe event queue (`std::queue`, `std::condition_variable`) to decouple callbacks from the hardware event loop.
- **`safeStatePin()`:** Automatically transitions output pins into a safe state upon reset or shutdown.
- **Signal Handler (`SIGINT`, `SIGTERM`):** Automatic GPIO resource cleanup on unexpected termination.
- **`ErrorRegister` Enum:** 16-bit bitmask error tracking for global and per-pin diagnostics.

### Changed & Expanded
- **`getPin(pin, debounce_ms)`:** Returns `PinValue` for exception-free error handling and supports inline software debouncing.
- **`closeChip()`:** Gracefully terminates all worker threads, drains queues, puts outputs into a safe state, and releases the GPIO chip.
- **`namespace gpiodwrap`:** Corrected namespace spelling (`gpiowrap` -> `gpiodwrap`) and added aliases for `PinEvent` and `ErrorRegister` constants.

### Removed
- **`debouncePin()`:** Integrated directly into `getPin()`, `getPinEvent()`, and `watchInterrupt()`.
- **`attachInterrupt()` / `detachInterrupt()`:** Replaced by `bindInterrupt()`, `watchInterrupt()`, and `unbindInterrupt()`.
- **`pwmPin()`:** Replaced by `softPwm()`.
- **Exceptions in Core Functions:** Replaced with `std::optional` and the internal error register.
- **Enum & Architecture Refactors:** Renamed `Direction` to `PinDirection`; decoupled `libgpiod` edge loops from callback execution; introduced dedicated per-pin `DebounceState` structs.

### Fixed
- Resolved thread-safety race conditions via consistent mutex locking (mtx, errorMtx, interruptQueueMtx).
- Prevented resource leaks and hanging threads during abrupt shutdowns using signal handling and atomic runtime flags.

---

## [1.1.0] - 2026-09-07

### Added
- **`openChip()`:** Initializes the GPIO chip automatically if no chip index is specified.
- **`findChip()`:** Automatically detects the appropriate GPIO chip path across Raspberry Pi 1â€“5 boards by matching chip labels (`pinctrl-rp1`, `rp1-gpio`, `pinctrl-bcm2712`, `pinctrl-bcm2835`).
- **`Flexible Chip Selection`:** Retained explicit chip selection via the constructor while adding runtime initialization through `openChip()`.
- **`closeChip()`:** Safely stops all active threads and releases chip resources at runtime.

---

## [1.0.0] - 2026-09-04

Complete Rewrite: Ground-up refactoring built on the libgpiod 2.x C API.
Renamed main class from gpiodWrapper to gpiodWrap.

### Added
- **`API Shortcuts (namespace gpiodwrap)`:** Global aliases (`INPUT`, `OUTPUT`, `PULLUP`, `HIGH`, `LOW`, `RISING`, `FALLING`, etc.) for clean, Arduino-like syntax without macro collisions.
- **`debouncePin()`:** Built-in software debouncing helper for buttons, reed switches, and mechanical sensors.
- **`Thread Safety`:** Full synchronization of class resources via `std::mutex` and `std::atomic`.

### Changed
- Scoped Enums: Moved Direction, PinValue, and Edge into gpiodWrap as strongly typed enum class definitions.
- libgpiod 2.x Compliance: Updated all event types to official libgpiod 2.x nomenclature (e.g., `GPIOD_LINE_EDGE_RISING`).

### Fixed
- Interrupt Self-Stop Deadlock: `stopPinThread()` checks `std::this_thread::get_id()` to prevent deadlocks if a callback stops or reconfigures its own thread.
- Event Buffer Reuse: Allocated `gpiod_edge_event_buffer` once per event loop instead of per iteration, preventing heap fragmentation and memory leaks.
- Data Races: Secured thread handle lifecycle and edge event cleanup.

---

## [0.1.1] - 2026-01-16

### Fixed
- Corrected `GPIOD_LINE_BIAS_DISABLE` constant mapping.
