/**
 * @file  change_pin_config.cpp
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

gpiodWrap gpio;



int main() {

    using namespace gpiodwrap;

    int out = gpio.configurePin(17, OUTPUT);
    if (out != 0) std::cerr << "Line configuration to output has triggered an error.\n";
    else std::cout << "pin is output\n";

    std::this_thread::sleep_for(std::chrono::seconds(12));

    int res = gpio.resetPin(17);
    if (res != 0) std::cerr << "Line reset has triggered an error.\n";


    int in = gpio.configurePin(17, PULLUP);
    if (in != 0) std::cerr << "Line configuration to input has triggered an error.\n";
    else std::cout << "pin is input\n";

    std::this_thread::sleep_for(std::chrono::seconds(12));
}