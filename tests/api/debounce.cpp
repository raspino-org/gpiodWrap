/**
 * @file  debounce.cpp
 * @brief api tests
 *
 * @author Kay Donau
 * @date 12.2026
 *
 * @github https://github.com/raspino-org/gpiodWrap
 *
 * gpiodWrap is a part of the Raspino-Project <https://www.raspino.org>
 * @copyright Copyright (c) 2025-2026 Raspino-Projekt <dev@raspino.org>
 * @license MIT
 * 
 * Raspino (TM) is a trademark of the Raspino-Project.
 * https://github.com/raspino-org
 */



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

    std::cout << "Exit getPin buttondebouncing Ctrl+C\n\n";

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
