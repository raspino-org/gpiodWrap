/**
 * @file  fade_light.cpp
 * @brief pwmPin example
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


#include <thread>
#include <iostream>
#include <chrono>

#include "gpiodWrap.hpp"

gpiodWrap gpio;

constexpr int ledPin = 17;

int fade_min = 2;
int fade_max = 100;

int fade = fade_min;
bool change = true;


int main() {
    using namespace gpiodwrap;

    std::cout << "Software pwm fade an LED\n\nExit pwmPin fadelight Ctrl+C\n";

    gpio.configurePin(ledPin, OUTPUT);

    while (true) {

        if (change && fade <= fade_max) {
            fade++;
        }
        else if (fade >= fade_min) {
            fade--;
        }

        gpio.pwmPin(ledPin, fade, 400);  // 400 Hz

        if (fade >= fade_max) change = false;
        else if (fade <= fade_min) change = true;

        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
}
