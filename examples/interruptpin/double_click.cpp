/**
 * @file  double_click.cpp
 * @brief interruptPin example
 *
 * @author Kay Donau
 * @date 11.2026
 *
 * @github https://github.com/raspino-org/gpiodWrap
 *
 * gpiodWrap is a part of the Raspino-Project <https://raspino.org>
 * @copyright Copyright (c) 2025-2026 Raspino-Projekt <dev@raspino.org>
 * @license GNU General Public License v3.0 (GPL-3.0-or-later)
 */



#include <chrono>
#include <thread>
#include <iostream>
#include "gpiodWrap.hpp"

gpiodWrap gpio;


constexpr int button = 27;
constexpr int led = 17;

uint64_t lastClickTimestamp = 0;
constexpr uint64_t doubleClickMs = 500;


int main() {
    using namespace gpiodwrap;

    gpio.configurePin(button, PULLUP, FALLING, 20);
    gpio.configurePin(led, OUTPUT);

    std::cout << "Start button test with double-click detection on line " << button << "...\n";

    gpio.interruptPin(button, [](int pin, auto val, uint64_t timestamp) {

        if (lastClickTimestamp > 0) {
            const uint64_t delta = timestamp - lastClickTimestamp;

            if (delta <= doubleClickMs) {
                std::cout << " [EVENT] Double-click on pin " << pin
                          << " detected! (Delta: " << delta << " ms)\n";
                lastClickTimestamp = 0;
                gpio.pwmPin(led, 100, 400);
                return;
            }
        }

        std::cout << " [EVENT] Single-click on pin " << pin
                  << " (Uptime: " << (timestamp / 1000ULL) << " s)\n";

        lastClickTimestamp = timestamp;
        gpio.pwmPin(led, 60, 10);
    });

    std::this_thread::sleep_for(std::chrono::seconds(60));
    return 0;
}
