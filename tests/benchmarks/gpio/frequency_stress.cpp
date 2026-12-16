/**
 * @file  frequency_stress.cpp
 * @brief pulsePin benchmark
 *
 * @author Kay Donau
 * @date 12.2026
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
#include <cmath>
#include <iostream>
#include <thread>

#include "gpiodWrap.hpp"

gpiodWrap gpio;
constexpr int led = 17;

int main() {
    using namespace gpiodwrap;

    std::cout << "Exit pulsePin frequency sweep Ctrl+C\n";

    gpio.configurePin(led, OUTPUT);

    PinFlags flags;
    flags.setUnitMode(PinFlags::MICROS);
    flags.setSpinMode(PinFlags::BUSY);
    flags.setSpinPriority(PinFlags::HIGH);
    flags.setSpinLatency(PinFlags::REALTIME);

    gpio.pulsePin(led, flags);

    double interval_us = 1000.0;

    for (int i = 0; i < 11; ++i) {
        const auto half_us = static_cast<uint32_t>(std::lround(interval_us));
        gpio.pulsePin(led, half_us, half_us);

        const double frequency_khz = (half_us > 0) ? 1000.0 / (static_cast<double>(half_us) * 2.0) : 0.0;

        std::cout << "Interval: " << half_us << " us | " << frequency_khz << " kHz\n";

        std::this_thread::sleep_for(std::chrono::seconds(10));
        interval_us /= 2.0;
    }
}


