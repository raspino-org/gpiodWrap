/**
 * @file  button_debouncing.cpp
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



#include <iostream>
#include <chrono>
#include <thread>

#include "gpiodWrap.hpp"

gpiodWrap gpio;

constexpr int button_1 = 27;
constexpr int button_2 = 22;
constexpr int button_3 = 23;

int main() {

    using namespace gpiodwrap;


    std::cout << "Press button on lines " 
              << button_1 << " or "
              << button_2 << " or "
              << button_3
              << " or exit example Ctrl+C\n";

    gpio.configurePin(button_1, PULLUP, 40);
    gpio.configurePin(button_2, PULLUP, 40);
    int state = gpio.configurePin(button_3, PULLUP, 40);

gpio.getDebugMsg(state);
    while (true) {


        if (gpio.getPinChange(button_1) == LOW) {
            std::cout << "Button 1 pressed\n";
        }else if(gpio.getPinChange(button_1) == ERROR ) {
         std::cerr << "error";
}

        if (gpio.getPinChange(button_2) == LOW) {
            std::cout << "Button 2 pressed\n";
        }

        if (gpio.getPinChange(button_3) == LOW) {
            std::cout << "Button 3 pressed\n";
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    return 0;
}
