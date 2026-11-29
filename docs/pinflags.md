<div align="center">
  <img src="/resources/images/logo/gw.png" alt="gpiodWrap Logo" width="260">
</div>
<br><br><br>

## `PinFlags` & Live Runtime Control (`interruptPin`, `pulsePin` & `pwmPin`)
<br>
Every background worker is governed by a lock-free 32-bit `PinFlags` state register. You can either bundle multiple settings into a `PinFlags` packet when launching or updating a worker, or adjust individual parameters on the fly using direct `gpiodWrap` setter methods (`gpio.setWorker()`, `gpio.setSpinMode()`, `gpio.setJitterOffset()`, etc.).
<br><br><br>

Quick Navigation
- [setWorker](#1-worker-state-setworker)
- [setRunMode](#2-run-mode-setrunmode)
- [Time & Signal Modes](#3-time--signal-modes-setunitmode-setinvertmode-setidleunit)
- [setSpinMode](#4-timing--spin-strategy-setspinmode)
- [setSpinLatency](#5-spin-latency-profile-setspinlatency)
- [setSpinPriority](#6-posix-thread-priority-setspinpriority)
- [setIdleDuration & setJitterOffset](#7-idle-duration--jitter-offset-setidleduration-setjitteroffset)
- [Usage Examples](#usage-examples-with-using-namespace-gpiodwrap)


#### 1. Worker State (`setWorker`)

| Value | Description |
| :--- | :--- |
| `PinFlags::RUN` | Start or resume processing immediately. *(default)* |
| `PinFlags::PAUSE` | Pause the worker (optionally for a defined `IdleDuration` to insert protocol delays or cooldowns). |
| `PinFlags::STOP` | Gracefully stop and terminate the worker thread. |

#### 2. Run Mode (`setRunMode`)

| Value | Description |
| :--- | :--- |
| `PinFlags::LOOP` | Continuously repeat the job until stopped. *(default)* |
| `PinFlags::SEQUENCE` | Process a single job/event and return to the waiting queue (one-shot mode). |

#### 3. Time & Signal Modes (`setUnitMode`, `setInvertMode`, `setIdleUnit`)

| Category | Value | Description |
| :--- | :--- | :--- |
| **UnitMode** | `PinFlags::MILLIS` | Execute durations in milliseconds. *(default for `pulsePin`)* |
| | `PinFlags::MICROS` | Execute durations in microseconds. *(default for `pwmPin`)* |
| **InvertMode** | `PinFlags::DIRECT` | Pass level-based operations directly to the pin. *(default)* |
| | `PinFlags::INVERT` | Invert all output levels (`HIGH` ↔ `LOW`). |
| **IdleUnit** | `PinFlags::MILLIS` | Time unit for `IdleDuration` in milliseconds. *(default)* |
| | `PinFlags::MICROS` | Time unit for `IdleDuration` in microseconds. |

#### 4. Timing & Spin Strategy (`setSpinMode`)

– *author's interpretation* 😉

| Value | Description |
| :--- | :--- |
| `PinFlags::OFF` | No active spinning; relies purely on OS sleep. *(default)* |
| `PinFlags::YIELD` | Balanced spinning where the Linux kernel still gets a say (`std::this_thread::yield()`). |
| `PinFlags::NOP` | Tight CPU pause loop (`nop` instruction) where the kernel has less say while optimizing idle cycles. |
| `PinFlags::BUSY` | Pure busy-wait loop; the kernel has no say anymore—a brutal yet ultra-precise method when hard timing is required. |

#### 5. Spin Latency Profile (`setSpinLatency`)

| Value | Description |
| :--- | :--- |
| `PinFlags::BALANCED` | Best trade-off between timing accuracy and low CPU load. *(default)* |
| `PinFlags::INSANE` | Brutal CPU retention for razor-sharp timing edges. |
| `PinFlags::REALTIME` | Optimized for kernels with the `PREEMPT_RT` real-time patch (acts like eco/balanced on standard kernels). |

#### 6. POSIX Thread Priority (`setSpinPriority`)

| Value | Priority | Description |
| :--- | :---: | :--- |
| `PinFlags::NONE` | `0` | Normal user-space scheduler (`SCHED_OTHER`). *(default)* |
| `PinFlags::LOW` | `10` | Slight real-time preference (`SCHED_FIFO`). |
| `PinFlags::MEDIUM` | `50` | Moderate real-time preference (`SCHED_FIFO`). |
| `PinFlags::HIGH` | `80` | High real-time preference (`SCHED_FIFO`). |
| `PinFlags::MAX` | `99` | Maximum real-time priority (`SCHED_FIFO` – use with caution, not recommended for continuous `BUSY` loops). |

#### 7. Idle Duration & Jitter Offset (`setIdleDuration`, `setJitterOffset`)

* **`IdleDuration` (`0` – `65535`):** Duration of a `PinFlags::PAUSE` state in `MILLIS` or `MICROS`. *(default: `0`)*
* **`JitterOffset` (`0` – `7`):** Compensates kernel wake-up latency in microsecond mode (`0` to `140 µs` in `20 µs` steps). Verified recommendations across Raspberry Pi generations (adjust to match your specific board and system load):

| Constant | Offset | Verified Raspberry Pi Models |
| :--- | :---: | :--- |
| `PinFlags::OFFSET_NONE` | `0 µs` | No offset compensation *(default)* |
| `PinFlags::OFFSET_20` | `20 µs` | Low-latency / `PREEMPT_RT` setups |
| `PinFlags::OFFSET_40` | `40 µs` | Overclocked / tuned Pi 4 & Pi 5 |
| `PinFlags::OFFSET_60` | `60 µs` | **Pi 4, Pi 5, CM4, CM5, Pi 400, Pi 500** |
| `PinFlags::OFFSET_80` | `80 µs` | **Pi 3, CM3** |
| `PinFlags::OFFSET_100` | `100 µs` | **Pi 2, CM2, Pi Zero 2** |
| `PinFlags::OFFSET_120` | `120 µs` | **Pi 1, CM1, Pi Zero / Zero W** |
| `PinFlags::OFFSET_140` | `140 µs` | Heavy system load on legacy boards |

> **Note: `JitterOffset` only takes effect when `SpinMode::OFF` is active. When using any active SpinMode, timing compensation is handled automatically by `spinHybrid()`.

---

### Usage Examples (with `using namespace gpiodwrap;`)

```cpp
#include "gpiodWrap.hpp"

gpiodWrap gpio;

const unsigned int pin = 17;


int main() {

    using namespace gpiodwrap;
    
    gpio.configurePin(pin, OUTPUT);

    // 1. Configure and pass a PinFlags packet directly
    PinFlags flags;
    flags.setWorker(PinFlags::RUN)
         .setRunMode(PinFlags::LOOP)
         .setUnitMode(PinFlags::MICROS)
         .setInvertMode(PinFlags::DIRECT)
         .setIdleUnit(PinFlags::MICROS)
         .setSpinMode(PinFlags::NOP)
         .setSpinLatency(PinFlags::BALANCED)
         .setSpinPriority(PinFlags::NONE)
         .setJitterOffset(PinFlags::OFF)
         .setIdleDuration(2000);

    gpio.pulsePin(pin, flags);
    gpio.pulsePin(pin, 500, 500);
    

    // 2. Update individual settings live on a running line (auto-routed to the active worker)
    gpio.setWorker(pin, PinFlags::PAUSE);
    gpio.setRunMode(pin, PinFlags::SEQUENCE);
    gpio.setUnitMode(pin, PinFlags::MILLIS);
    gpio.setInvertMode(pin, PinFlags::INVERT);
    gpio.setIdleUnit(pin, PinFlags::MILLIS);
    gpio.setSpinMode(pin, PinFlags::YIELD);
    gpio.setSpinLatency(pin, PinFlags::INSANE);
    gpio.setSpinPriority(pin, PinFlags::MEDIUM);
    gpio.setJitterOffset(pin, OFF);
    gpio.setIdleDuration(pin, 200);

    return 0;
}
```
