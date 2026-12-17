/**
 * @file  multi_threads.cpp
 * @brief thread benchmark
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


#include <chrono>
#include <thread>

#include "gpiodWrap.hpp"

gpiodWrap gpio;

constexpr int interval = 500;

int main() {

    using namespace gpiodwrap;

    PinFlags flags;
        flags.setUnitMode(PinFlags::MICROS);
        flags.setSpinMode(PinFlags::BUSY);
     
    for(int i=14; i<19; i++) {
        gpio.configurePin(i, OUTPUT);
        gpio.pulsePin(i, flags);
        gpio.pulsePin(i, interval, interval);
    }
    for(int i=23; i<28; i++) {
        gpio.configurePin(i, OUTPUT);
        gpio.pulsePin(i, flags);
        gpio.pulsePin(i, interval, interval);
    }


    while(true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}
