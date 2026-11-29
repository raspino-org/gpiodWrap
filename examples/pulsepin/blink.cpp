/**
 * @file  blink.cpp
 * @brief pulsePin example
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


void blink(unsigned int interval_ms) {
    gpio.pulsePin(led, interval_ms, interval_ms);
}


int main() {

    std::cout << "Configure line " << led << " as output and start pulsePin with a 1-second interval.\n\n Exit example Ctrl+C\n";

    gpio.configurePin(led, gpiodWrap::OutputMode::OUTPUT);

    blink(1000);

    std::this_thread::sleep_for(std::chrono::seconds(10));
}