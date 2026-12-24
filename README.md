<div style="display: flex; gap: 16px;" align="center">
<img src="https://www.raspino.org/views/view_status.php?rp=gpiodWrap&type=release" alt="Release">
<img src="https://www.raspino.org/views/view_status.php?rp=gpiodWrap&type=stars" alt="Stars">
<img src="https://www.raspino.org/views/view_status.php?rp=gpiodWrap" alt="Views">
</div>  

<div align="center">
  <img src="/resources/images/logo/gw.png" alt="gpiodWrap Logo" width="260">
  <br><br>
  Modern C++ on the Raspberry Pi, as easy as Arduino. 
  <br>Engineered for real-time determinism designed to make GPIO access on Linux and Raspberry Pi simple, readable, and intuitive.  
</div>
<br>
<br>

##### Now also available for libgpiod v1.6.x <a href="https://github.com/raspino-org/gpiodWrapV1">gpiodWrapV1</a>  

---
`gpiodWrap` is a header-only C++17 wrapper built on top of Linux `libgpiod` (v2) and part of the **[Raspino Initiative](https://www.raspino.org)** (External link). It replaces the complexity of raw kernel character device APIs with clean, Arduino inspired functions while offering multi threaded pulse generation, software PWM, hardware edge interrupts, and oscilloscope calibrated jitter compensation.

📖 **[Read the Full HTML Documentation](https://www.raspino.org/projects/gpiodwrap/index.php)**  (External link) *(or open `docs/...`)*  

📊 **[Explore benchmarks & measurement results](https://www.raspino.org/projects/gpiodwrap/benchmarks.php)**  (External link)  

---

## ✨ Highlights

* **Arduino-Style Simplicity:** Familiar, readable calls (`configurePin`, `setPin`, `getPin`, `pulsePin`, `pwmPin`, `interruptPin`) with sensible defaults.
* **Header-Only & Lightweight:** No heavy external frameworks just include `gpiodWrap.hpp`.
* **Non-Blocking Background Workers:** Dedicated per pin worker threads handle pulse queues, software PWM, and asynchronous edge interrupts without blocking `main()`.
* **Real-Time Fine-Tuning (`PinFlags`):** Control spin wait strategies (`OFF`, `YIELD`, `NOP`, `BUSY`), Linux real time thread priorities (`SCHED_FIFO`), and board specific jitter offsets measured with a Rigol oscilloscope.
* **Safe-Signal & Watchdog-Handling:** Builtin lock-free POSIX signal handling (`SIGINT` / `SIGTERM`) ensures worker threads stop and GPIO lines return to a safe state on exit.

---

## 🚀 Quick Start: Button & LED

```cpp

#include <chrono>
#include <thread>

#include "gpiodWrap.hpp"

gpiodWrap gpio; // Chip auto detection active

constexpr int button = 27;
constexpr int led    = 17;

int main() {
    // Recommended: import convenience aliases inside local function scope
    using namespace gpiodwrap;

    gpio.configurePin(button, PULLUP);
    gpio.configurePin(led, OUTPUT);

    while (true) {
        if (gpio.getPin(button) == LOW) {
            gpio.setPin(led, HIGH);
        } else {
            gpio.setPin(led, LOW);
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}
```
**Important Note:** All public functions expect the **BCM GPIO line number** (e.g., `17` for GPIO17).

---

## 📦 Dependencies

| Requirement | Version |
|-------------|---------|
| libgpiod    | ≥ 2.0   |
| C++         | ≥ C++17 |
| CMake       | optional for building |

Install libgpiod-dev build-essential cmake:

```bash
sudo apt update && sudo apt install libgpiod-dev build-essential cmake


# CMake Build (output directory bin)
cd gpiodWrap
mkdir build && cd build
cmake ..
make -j4


# Or Compile in a shared folder
g++ -std=c++17 -O2 main.cpp -o app -lgpiod -pthread

# Run
./app
```
---

## 👮🏼‍♂️ No Root Required

```bash
//Check the gpio group
  groups 

//if it doesn't show up, keep going (don't forget the 'a').
  sudo usermod -aG gpio username

//Log in again
  exit

```

---

## 📚 Documentation Overview

The complete API reference, parameter tables, and code examples are available in the [`docs/`](docs/) directory:

1. **[Overview & Architecture](docs/api.md)** - Namespace design, BCM numbering, and module overview.
2. **[Quick Start & Basic I/O](docs/api.md#1-chip-initialization--lifecycle)** - `openChip`, `closeChip`, `PinConfig`, `setPin`, `getPin`, `getPinChange`.
3. **[Pulse & Software PWM](docs/api.md#4-asynchronous-pulse--software-pwm)** - `pulsePin`, `pwmPin`, command queues (`LOOP` vs. `SEQUENCE`), and `setCycleCount`.
4. **[Asynchronous Interrupts](docs/api.md#5-asynchronous-edge-interrupts)** - `interruptPin`, lambda callbacks, kernel debouncing, and clock sources.
5. **[PinFlags & Real-Time Tuning](docs/pinflags.md)** - All 3 configuration styles, spin modes, thread priorities, and Raspberry Pi jitter offset table.
6. **[CycleCount](docs/api.md#6-cycle-counters--live-runtime-control-pinflags)** - `setCycleCount` `getCycleCount` Sets the number of execution cycles (`0` = infinite) for all worker types per line.
7. **[JitterOffset](docs/pinflags.md#7-idle-duration--jitter-offset-setidleduration-setjitteroffset)** - Compensates kernel wakeup latency in microsecond mode (`0` to `140 µs` in `20 µs` steps).
8. **[Return & Error Codes](docs/api.md#8-return--error-codes).** - Readable terminal output of API error codes.

---

## 🚨 Hardware Safety & Signal Handling (Safe-by-Default)

Uncontrolled program termination (e.g., via `Ctrl + C` / `SIGINT or SIGTERM`) can be hazardous in hardware control applications if outputs connected to motors, relays, or heating elements remain active in an undefined state.

`gpiodWrap` addresses this by adhering to the **Safe-by-Default** principle:

* **Automatic Fail-Safe:**

    Upon receiving `SIGINT or SIGTERM`, all active output pins are automatically reverted to a safe, high-impedance input state (`INPUT`) before the GPIO chip is released.

* **Decoupled Watchdog Thread:**

    The POSIX signal handler exclusively modifies atomic flags (100% `async-signal-safe`). Hardware cleanup is executed asynchronously in a separate watchdog thread—completely free from C library locks or deadlock risks.

---
  
## 🛠️ Disabling Signal Handling
If your application logic manages OS signals independently, the built-in signal interception mechanism and its watchdog thread can be disabled entirely with zero runtime overhead via CMake:

```bash
cmake -DNO_SIGNAL_HANDLING=ON ..
```
In C++ Source Code:
```
#define NO_SIGNAL_HANDLING
#include "gpiodWrapV1.hpp"
```

---

## 🤝 Contributions

Pull requests and improvements are welcome.  
Feel free to fork, enhance, or suggest features.  


⭐ If this wrapper helps your project consider starring it on GitHub!  

---
  
## 📄 License: MIT

You are free to use, modify, and distribute this project.  

---

### ⚖️ Legal & Disclaimer

Copyright (C) 2025-2026 Raspino is a trademark of Raspino Projekt <dev@raspino.org>  


*Raspino is an independent open-source project and is not affiliated with, sponsored, or endorsed by the Raspberry Pi Foundation or Arduino AG. All trademarks belong to their respective owners. Software is provided "as is" without warranty of any kind. More information at [www.raspino.org](https://www.raspino.org).*
