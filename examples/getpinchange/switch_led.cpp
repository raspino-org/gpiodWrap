/**
 * @file  switch_led.cpp
 * @brief getPinChange example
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
bool change = true;

int main() {
    using namespace gpiodwrap;

    std::cout << "Wait for getPinChange event. Press button on line " << button << "\n\n Exit example Ctrl+C\n";

    gpio.configurePin(button, PULLUP, 30);
    gpio.configurePin(led, OUTPUT);

    while(true) {

        auto change_event = gpio.getPinChange(button);

        if (change_event == ERROR) {
            std::cerr << "Line read failed!\n";
        }
        else if (change_event == HIGH) {
            change = !change;
        }
        else if (change_event == LOW) {
            if (change) {
                std::cout << "LED turns on\n";
                gpio.setPin(led, HIGH);
            }
            else {
                std::cout << "LED turns off\n";
                gpio.setPin(led, LOW);
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}
