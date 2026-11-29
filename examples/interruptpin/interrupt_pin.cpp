/**
 * @file  interrupt_edge.cpp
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

constexpr int pin = 27;
int event_count = 1;


int main() {

    using namespace gpiodwrap;

    std::cout << "Interrupts test, press button on line " << pin << "\n";

    gpio.configurePin(pin, PULLUP, BOTH, 40);

    gpio.interruptPin(pin, [&](int pin, auto val) { 
        std::cout << event_count << ((val == IS_RISING)? " Rising event ":" Falling event ")<< "of line " << pin << "\n";
        event_count++;
    });

    while (true) {

        if (event_count > 20) {
            std::cout << "Interrupts test end...\n";
            break;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }

    return 0;
}