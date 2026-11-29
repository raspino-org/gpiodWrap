/**
 * @file  loop_sequence.cpp
 * @brief PinFlags example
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


/**
 * PinFlags:
 *    run_mode:
 *           LOOP      Jop that are to be repeated.(default)
 *           SEQUENCE  Process the jop and enter the waiting queue.
 *
 */



#include <chrono>
#include <thread>
#include <iostream>

#include "gpiodWrap.hpp"

gpiodWrap gpio;

constexpr int oszi_pin = 17;
int interval = 1200;
int counter  = 1;


int main () {

    using namespace gpiodwrap;

    std::cout << "Example switches from loop mode to sequence mode\n\nExit PinFlags Ctrl+C\n";

    gpio.configurePin(oszi_pin, OUTPUT);

    std::cout << "Worker is running loop in one of interval 1200ms for 2 seconds\n";
    gpio.pulsePin(oszi_pin, 1200, 1200);

    std::this_thread::sleep_for(std::chrono::seconds(2));

    std::cout << "Worker runs through sequence.\n";
    gpio.setRunMode(oszi_pin, PinFlags::SEQUENCE);


    while (true) {

        std::cout << "Step: " << counter << " in one of interval: " << interval << " ms\n";

        gpio.pulsePin(oszi_pin, interval, interval);

        interval -= 100;
        counter++;

        std::this_thread::sleep_for(std::chrono::milliseconds(2000));

        if (interval < 100) break;
    }

    while (true) { std::this_thread::sleep_for(std::chrono::milliseconds(100)); }
}