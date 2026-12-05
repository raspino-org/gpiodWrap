<div align="center">
  <img src="/resources/images/logo/gw.png" alt="gpiodWrap Logo" width="260">
  <br><br>
  Modern C++ on the Raspberry Pi, as easy as Arduino. Engineered for real-time determinism—designed to make GPIO access on Linux and Raspberry Pi simple, readable, and intuitive.  
</div>
<br>
<br>

##### Now also available for libgpiod-V1 (v1.6.x) <a href="https://github.com/raspino-org/gpiodWrapV1">gpiodWrapV1</a>
---
`gpiodWrap` is a header-only C++17 wrapper built on top of Linux `libgpiod` (v2) and part of the **[Raspino Initiative](https:www.//raspino.org)** (External link). It replaces the complexity of raw kernel character device APIs with clean, Arduino inspired functions while offering multi threaded pulse generation, software PWM, hardware edge interrupts, and oscilloscope calibrated jitter compensation.

📖 **[Read the Full HTML Documentation](https://www.raspino.org/projects/gpiodwrap/index.php)**  (External link) *(or open `docs/...`)*  

📊 **[Explore benchmarks & measurement results](https://www.raspino.org/projects/gpiodwrap/benchmarks.php))**  (External link)  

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

//Sign up again
  exit

```

---

## 📚 Documentation Overview

The complete API reference, parameter tables, and code examples are available in the [`docs/`](docs/) directory:

1. **[Overview & Architecture](docs/api.md)** - Namespace design, BCM numbering, and module overview.
2. **[Quick Start & Basic I/O](docs/api.md#1-chip-initialization--lifecycle)** - `openChip`, `closeChip`, Watchdog/Signal handling, `PinConfig`, `setPin`, `getPin`, `getPinChange`.
3. **[Pulse & Software PWM](docs/api.md#4-asynchronous-pulse--software-pwm)** - `pulsePin`, `pwmPin`, command queues (`LOOP` vs. `SEQUENCE`), and `setCycleCount`.
4. **[Asynchronous Interrupts](docs/api.md#5-asynchronous-edge-interrupts)** - `interruptPin`, lambda callbacks, kernel debouncing, and clock sources.
5. **[PinFlags & Real-Time Tuning](docs/pinflags.md)** - All 3 configuration styles, spin modes, thread priorities, and Raspberry Pi jitter offset table.
6. **[CycleCount](docs/api.md#6-cycle-counters--live-runtime-control-pinflags)** - `setCycleCount` `getCycleCount` Sets the number of execution cycles (`0` = infinite) for all worker types per line.
7. **[JitterOffset](docs/pinflags.md#7-idle-duration--jitter-offset-setidleduration-setjitteroffset)** - Compensates kernel wakeup latency in microsecond mode (`0` to `140 µs` in `20 µs` steps).
8. **[Return & Error Codes](docs/api.md#8-return--error-codes).** - Readable terminal output of API error codes.
---

## 📄 License: GNU GPLv3
gpiodWrap is 100% free and open-source software. You are welcome to use, modify, and share it in your personal, educational, and open-source projects. Under the GPLv3, any distributed software that incorporates gpiodWrap must also remain free and open-source under the same license keeping improvements open for the entire Raspberry Pi community.

## What does GPLv3 actually mean and why was it chosen for this api & Raspino Initiative?

#### Protection Against Exploitation & Fairness for the Community

* **Protection Against "OneWay Commercialization":**
  Under permissive licenses like MIT or Apache 2.0, any vendor can take open-source code, embed it into a proprietary commercial product, sell it for profit, and never contribute a single improvement back to the community.

* **Fairness Through Copyleft:**
  With **GPLv3**, every **maker**, **student**, **hobbyist**, and **open-source project** is completely free to use, modify, and share these sources at zero cost. However, anyone who integrates this code into distributed software must also release their software under the GPLv3, ensuring that enhancements remain open for the entire **community**.

* **Flexibility via Dual Licensing:**
  Because full copyright remains with the author, legitimate commercial partners can still request an individual proprietary license (dual licensing) when needed a proven model used by major open-source projects such as Qt and My
  SQL.

---

## 🤝 Contributions

Pull requests and improvements are welcome.  
Feel free to fork, enhance, or suggest features.

---

⭐ If this wrapper helps your project consider starring it on GitHub!

Copyright (C) 2025-2026 Raspino Projekt <dev@raspino.org>

*Raspberry Pi is a trademark of the Raspberry Pi Foundation. Arduino is a trademark of Arduino AG. This project is an independent open-source development and is not affiliated with, endorsed, or sponsored by the Raspberry Pi Foundation or Arduino AG.*
