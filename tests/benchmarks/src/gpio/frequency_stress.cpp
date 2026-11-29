/**
 * @file  frequency_stress.cpp
 * @brief pulsePin benchmark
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
 * Raspino (TM) is a trademark of the Raspino-Project.
 * https://github.com/raspino-org
 */



#include <chrono>
#include <thread>

#include "gpiodWrap.hpp"

gpiodWrap gpio;

constexpr int oszi_pin = 17;
int interval = 1000;


int main() {

    using namespace gpiodwrap;

    int err = gpio.configurePin(oszi_pin, OUTPUT);
if(err != 0) std::cout << err << " fehler config\n";
    PinFlags flags;
    flags.setUnitMode(PinFlags::UNIT_MICROS);
    flags.setSpinMode(PinFlags::BUSY);
    flags.setSpinPriority(PinFlags::HIGH);

    int test =gpio.pulsePin(oszi_pin, flags);
if (test != 0) {

std::cout << "error\n";
return -1;
}
    for (int i = 0; i < 7; i++) {

   
    int test =gpio.pulsePin(oszi_pin, interval, interval);
if (test != 0) std::cout << test << " error\n";
        float frequency = 1000.0 / (interval * 2); 

        std::cout << "Interval: " << interval << " us | " << frequency << " kHz\n";
        interval /= 2;

        std::this_thread::sleep_for(std::chrono::seconds(4));
    }
}