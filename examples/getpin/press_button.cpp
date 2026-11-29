/**
 * @file  press_button.cpp
 * @brief getPin example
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
constexpr int button = 27;

int main() {
    using namespace gpiodwrap;

    std::cout << "Press button on line " << button << " or exit example Ctrl+C\n";

    gpio.configurePin(button, PULLUP, 30);
    gpio.configurePin(led, OUTPUT);

    while(true) {

        auto line_event = gpio.getPin(button);

        if (line_event == ERROR) {
            std::cerr << "Line read failed!\n";
        }
        else if (line_event == HIGH) {
            gpio.setPin(led, LOW);
        }
        else if (line_event == LOW) {
            gpio.setPin(led, HIGH);
        }


        std::this_thread::sleep_for(std::chrono::milliseconds{200});

    }
}