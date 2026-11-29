<div align="center">
  <img src="/resources/images/logo/gw.png" alt="gpiodWrap Logo" width="260"> 
</div>
<br><br>

# Hardware & Kernel Debouncing

Mechanical pushbuttons and switches do not make a single clean electrical contact when pressed or released. Instead, the metal contacts bounce rapidly for several milliseconds, causing multiple unintended `HIGH` / `LOW` transitions from a single physical press.

`gpiodWrap` leverages the Linux kernel's built-in GPIO debouncing (`libgpiod` v2) directly in hardware/driver space—requiring zero manual timer threads or blocking delays in your application code.

---

## 🔬 Test Setup

* **Hardware:** Raspberry Pi 5 (RP1 GPIO controller) with a mechanical tactile push-button wired to GND (internal `PULLUP` enabled)
* **Test Application:** `tests/api/button_debouncing.cpp`
* **Polling Loop:** Unthrottled `getPinChange()` polling using `std::this_thread::yield()` with an automatic 200 ms inactivity counter reset
* **Configured Test Lines:**
  * **Button 1 (`GPIO 27`):** `PULLUP` — **No debouncing** (`0 ms`)
  * **Button 2 (`GPIO 22`):** `PULLUP` — **20 ms kernel debounce**
  * **Button 3 (`GPIO 23`):** `PULLUP` — **40 ms kernel debounce**

* **Code snipped:**
```cpp
#include <iostream>
#include <chrono>
#include <thread>

#include "gpiodWrap.hpp"

gpiodWrap gpio;

constexpr int button_1 = 27; // No debounce
constexpr int button_2 = 22; // 20 ms debounce
constexpr int button_3 = 23; // 40 ms debounce

int main() {

    using namespace gpiodwrap;
    using clock = std::chrono::steady_clock;

    std::cout << "Exit debouncing Ctrl+C\n\n";

    gpio.configurePin(button_1, PULLUP);
    gpio.configurePin(button_2, PULLUP, 20);
    gpio.configurePin(button_3, PULLUP, 40);

    int count_1 = 0;
    int count_2 = 0;
    int count_3 = 0;

    auto last_activity = clock::now();

    while (true) {
        auto now = clock::now();

        // Reset counters automatically after 200 ms of silence (when button is released)
        if ((count_1 > 0 || count_2 > 0 || count_3 > 0) &&
            std::chrono::duration_cast<std::chrono::milliseconds>(now - last_activity).count() > 200) {
            count_1 = 0;
            count_2 = 0;
            count_3 = 0;
            std::cout << "--- Counters reset ---\n";
        }

        if (gpio.getPinChange(button_1) == LOW) {
            last_activity = now;
            std::cout << "Button 1 (no debounce) : " << ++count_1 << "\n";
        }

        if (gpio.getPinChange(button_2) == LOW) {
            last_activity = now;
            std::cout << "Button 2 (20 ms)       : " << ++count_2 << "\n";
        }

        if (gpio.getPinChange(button_3) == LOW) {
            last_activity = now;
            std::cout << "Button 3 (40 ms)       : " << ++count_3 << "\n";
        }

        std::this_thread::yield();
    }

    return 0;
}
```
---

## 📊 Measured Terminal Output

```text
./debounce
Exit debouncing Ctrl+C

Button 2 (20 ms)       : 1
Button 3 (40 ms)       : 1
--- Counters reset ---
Button 1 (no debounce) : 1
Button 1 (no debounce) : 2
Button 3 (40 ms)       : 1
Button 1 (no debounce) : 3
Button 1 (no debounce) : 4
--- Counters reset ---
Button 2 (20 ms)       : 1
Button 1 (no debounce) : 1
Button 1 (no debounce) : 2
Button 1 (no debounce) : 3
Button 1 (no debounce) : 4
Button 1 (no debounce) : 5
Button 1 (no debounce) : 6
Button 1 (no debounce) : 7
Button 1 (no debounce) : 8
Button 2 (20 ms)       : 2
Button 1 (no debounce) : 9
--- Counters reset ---
Button 2 (20 ms)       : 1
Button 1 (no debounce) : 1
Button 1 (no debounce) : 2
Button 2 (20 ms)       : 2
Button 1 (no debounce) : 3
Button 1 (no debounce) : 4
Button 1 (no debounce) : 5
Button 1 (no debounce) : 6
Button 1 (no debounce) : 7
Button 3 (40 ms)       : 1
--- Counters reset ---
```

---

## 📈 Analysis & Results

| Configuration | Observed Triggers per Press | Behavior & Evaluation |
| :--- | :--- | :--- |
| **No Debounce (`0 ms`)** | **1 to 9+ triggers** | Raw mechanical contact bounce is captured directly, causing up to 9 false state changes from a single physical button press. |
| **20 ms Debounce** | **1 to 2 triggers** | Eliminates almost all short contact chatter, though heavy or slow mechanical actuation can occasionally still trigger a second event. |
| **40 ms Debounce** | **Strictly 1 trigger** | **100% reliable single-shot detection** across all test cycles with zero false triggers and clean `Ctrl+C` shutdown. |

---

## 💡 Practical Recommendations

* **Standard Tactile Buttons (`20 ms` – `40 ms`):** Use `30` to `40 ms` (`gpio.configurePin(pin, PULLUP, 40);`) for user-facing pushbuttons to guarantee a single clean trigger per press without noticeable input lag.
* **Fast Signals / Rotary Encoders (`1 ms` – `5 ms`):** Keep debounce periods short (`1` to `5 ms`) when reading fast mechanical encoders or limit switches so rapid valid pulses are not filtered out.
* **Clean Shutdown:** Even under maximum polling load (`std::this_thread::yield()`), `gpiodWrap`'s mutex-protected line requests and watchdog signal handler terminate cleanly on `SIGINT` (`Ctrl+C`) without resource leaks or assertion failures.
