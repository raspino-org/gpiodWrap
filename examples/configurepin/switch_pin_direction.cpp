/**
 * @file  switch_pin_direction.cpp
 * @brief configurePin example
 *
 * @author Kay Donau
 * @date 11.2026
 *
 * @github https://github.com/raspino-org/gpiodWrap
 *
 * gpiodWrap is a part of the Raspino-Project <https://raspino.org>
 * @copyright Copyright (c) 2025-2026 Raspino-Projekt <dev@raspino.org>
 * @license GNU General Public License v3.0 (GPL-3.0-or-later)
 *
 *
 *
 * HARDWARE SAFETY NOTE:
 * When switching a pin dynamically from INPUT to OUTPUT on the same physical wire,
 * ALWAYS use OPEN_DRAIN (or place a 330 Ohm - 1 kOhm current-limiting resistor in series).
 * In PUSH_PULL mode, pressing a button connected directly to GND while the output
 * is driven HIGH would cause a direct short circuit and can damage the Raspberry Pi!
 */

#include <chrono>
#include <thread>
#include <string>
#include <iostream>

#include "gpiodWrap.hpp"

gpiodWrap gpio;

constexpr int pin = 17;

int main() {

    using namespace gpiodwrap;

    std::string ans;

    std::string_view note;
    note = " This example switches the configuration from input to an OPEN_DRAIN output.\n The line thus becomes high-impedance; low only resulting in a less intense blinking of the LED.";
    std::cout << note << "\n\n";

    std::cout << " Start example? (y/n) and press Enter :";
    std::cin >> ans;

    if (ans != "y" && ans != "Y") return 0;

    std::cout << " Exit example CTRL+C\n\n";
    gpio.configurePin(pin, PULLUP);
    std::cout << " Pin " << pin << " configured as INPUT (PULLUP). Pull pin LOW to switch mode\n";

    while (true) {

        if (gpio.getPinChange(pin) == LOW) {
            std::cout << " Trigger detected! Switching pin " << pin << " to OPEN_DRAIN output\n";


            gpio.releasePin(pin);
            gpio.configurePin(pin, OPEN_DRAIN);

            for (int i = 0; i < 3; ++i) {
                gpio.setPin(pin, LOW);
                std::this_thread::sleep_for(std::chrono::milliseconds(300));
                gpio.setPin(pin, HIGH);
                std::this_thread::sleep_for(std::chrono::milliseconds(300));
            }

            gpio.releasePin(pin);
            gpio.configurePin(pin, PULLUP);
            std::cout << " Pin " << pin << " switched back to INPUT (PULLUP).\n";
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }

    return 0;
}
