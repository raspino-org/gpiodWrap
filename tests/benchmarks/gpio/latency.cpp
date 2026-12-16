/**
 * @file benchmarks latency.cpp
 *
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

#include "gpiodWrap.hpp"

gpiodWrap gpio;

constexpr int oszi_pin = 17;
constexpr int interval = 500;
constexpr int latency  =  60;

int main() {
    using namespace gpiodwrap;

    gpio.configurePin(oszi_pin, OUTPUT);

    while (true) {

        gpio.setPin(oszi_pin, HIGH);
        std::this_thread::sleep_for(std::chrono::microseconds(interval-latency));

        gpio.setPin(oszi_pin, LOW);
        std::this_thread::sleep_for(std::chrono::microseconds(interval-latency));
    }
}
