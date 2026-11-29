/**
 * @file  change_pin_type.cpp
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
 */



#include <chrono>
#include <thread>
#include <iostream>

#include "gpiodWrap.hpp"

gpiodWrap gpio;

constexpr int  pin = 17;
uint8_t     change =  0;
uint8_t      count =  8;
uint8_t last_count =  0;


int main() {

    using namespace gpiodwrap;


    std::cout << "Configure GPIO 17 as output\n";
    gpio.configurePin(pin, OUTPUT);

    std::cout << "Set CycleCount " << static_cast<int>(count) << "\n";
    gpio.setCycleCount(pin, count, WorkerType::AutoThread);

    std::cout << "Start pulse generator\n";
    gpio.pulsePin(pin, 400, 600);

    while (true) {

        if (count == 0) break;

        count = gpio.getCycleCount(pin, WorkerType::AutoThread);
        if (count != last_count) std::cout << "Cycle count " << static_cast<int>(count) << "\n";

        last_count = count;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    std::cout << "Reset worker and change type to software pwm\n";
    gpio.resetPin(pin);
    gpio.pwmPin(pin, 40, 400);

    std::cout << "Wait for a period of 4 seconds.\n";
    std::this_thread::sleep_for(std::chrono::seconds(4));

    std::cout << "Reset worker and set line to high level\n";
    gpio.resetPin(pin);
    gpio.setPin(pin, HIGH);

    std::cout << "Wait for a period of 4 seconds.\n";
    std::this_thread::sleep_for(std::chrono::seconds(4));

    std::cout << "Reset worker and set to low level, change line type ends.\n";
    gpio.setPin(pin, LOW);

    return 0;
}
