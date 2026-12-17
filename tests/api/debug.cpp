/**
 * @file  debug.cpp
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

gpiodWrap gpio(30);


int main() {

    using namespace gpiodwrap;

    auto state = gpio.configurePin(17, INPUT);
    if (state != 0) {
        gpio.getDebugMsg(state);
        std::cout << "Open vaild chip /dev/gpiochip0\n";
        if (state == -1) gpio.openChip(0);
    }

    auto status = gpio.configurePin(48, OUTPUT);
    if (status != 0) {
        gpio.getDebugMsg(status);
        std::cout << "Configure vaild line GPIO17\n";
        if (state == -7) gpio.configurePin(17, INPUT);
    }

    std::cout << "gpiodWrap ready to use!\n";

}