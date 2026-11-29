/**
 * @file  configure_pin.cpp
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

// Check configuration using "gpioinfo -c 0"  chip number 0 or 4


#include <chrono>
#include <thread>
#include <iostream>

#include "gpiodWrap.hpp"

gpiodWrap gpio;


int main() {

    using namespace gpiodwrap;

    std::cout << "Check configuration using 'gpioinfo -c 0'  chip number 0 or 4\n"
              << "Exit CTRL + C\n";

    gpio.configurePin(17, OUTPUT);        // PinOutputMode:: OUTPUT, PUSH_PULL, OUTPUT_PULLUP, OPEN_DRAIN, OPEN_SOURCE 

    gpio.configurePin(18, INPUT);         // PinInputMode:: PULLUP, PULLDOWN, BIAS_DISABLE

    gpio.configurePin(27, INPUT, 40);     // uint16_t Integer debounce time 

                                          // Event line example
    gpio.configurePin(22, INPUT, FALLING, 40, ACTIVE_LOW, "myGPIO");


    PinConfig conf;
        conf.dir      = INPUT;             // INPUT, OUTPUT
        conf.bias     = PULLUP;            // PULLUP, PULLDOWN, BIAS_DISABLE
        conf.edge     = RISING;            // RISING, FALLING, BOTH
        conf.unit     = MILLIS;            // MILLIS, MICROS
        conf.consumer = "myGPIO";          // Name of consumer
        conf.debounce = 40;                // Kernel debounce

    gpio.configurePin(23, conf);


    PinConfig cfg;
        cfg.dir      = OUTPUT;            // INPUT, OUTPUT
        cfg.drive    = OPEN_DRAIN;        // PUSH_PULL, OPEN_DRAIN, OPEN_SOURCE
        cfg.consumer = "myGPIO";          // Name of consumer

    gpio.configurePin(17, cfg);


    while (true) { std::this_thread::sleep_for(std::chrono::milliseconds(400)); }
}