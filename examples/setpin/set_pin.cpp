/**
 * @file  set_pin.cpp
 * @brief setPin example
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

constexpr int led = 17;

int main() {
    using namespace gpiodwrap;

    std::cout << "Set a one-time interval for the LED.\n\nExit example Ctrl+C\n";

    gpio.configurePin(led, OUTPUT);

    while(true) {

        gpio.setPin(led, HIGH);
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));

        gpio.setPin(led, LOW);
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));

    }
}