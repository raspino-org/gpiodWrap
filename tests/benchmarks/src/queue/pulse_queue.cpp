/**
 * @file pulse_queue.cpp
 * @brief tests queue & databases
 *
 * @author Kay Donau
 * @date 11.2026
 *
 * @github https://github.com/raspino-org/gpiodWrap
 *
 * gpiodWrap is a part of the Raspino-Project <https://raspino.org>
 * @copyright Copyright (c) 2025-2026 Raspino-Projekt <dev@raspino.org>
 * @license GNU General Public License v3.0 (GPL-3.0-or-later)
 *
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 * 
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 * 
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://gnu.org>.
 * 
 * Raspino (TM) is a trademark of the Raspino-Project and belongs to the community.
 * https://github.com/raspino-org
 */



#include <chrono>
#include <thread>
#include <iostream>

#include "gpiodWrap.hpp"

gpiodWrap gpio;

constexpr int pin = 17;
bool change = true;
int counter = 1;

int main() {

    using namespace gpiodwrap;

    gpio.configurePin(pin, OUTPUT);

    PinFlags flags;

    while (true) {

        if (counter <=12){

            std::cout << counter << ": MAIN WRITE FLAGS\n";

            if (change) {

                flags.setWorker(PinFlags::RUN);
                flags.setRunMode(PinFlags::SEQUENCE);
                flags.setInvertMode(PinFlags::DIRECT);
                flags.setSpinMode(PinFlags::OFF);
                flags.setSpinPriority(PinFlags::NONE);
                flags.setIdleDuration(10);

                gpio.pulsePin(pin, flags);
            }
            else {

                flags.setWorker(PinFlags::PAUSE);
                flags.setRunMode(PinFlags::SEQUENCE);
                flags.setInvertMode(PinFlags::INVERT);
                flags.setSpinMode(PinFlags::NOP);
                flags.setSpinPriority(PinFlags::LOW);
                flags.setIdleDuration(1000);

                gpio.pulsePin(pin, flags);

            }

            gpio.pulsePin(pin, 400, 400);

            change = !change;
            counter++;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }
}