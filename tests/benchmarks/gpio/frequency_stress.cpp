/**
 * @file  frequency_stress.cpp
 * @brief pulsePin benchmark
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
#include <cmath>
#include <iostream>
#include <thread>

#include "gpiodWrap.hpp"

gpiodWrap gpio;
constexpr int oszi_pin = 17;

int main() {
    using namespace gpiodwrap;

    std::cout << "Exit pulsePin frequency sweep Ctrl+C\n";

    gpio.configurePin(oszi_pin, OUTPUT);

    PinFlags flags;
    flags.setUnitMode(PinFlags::MICROS);
    flags.setSpinMode(PinFlags::BUSY);
    flags.setSpinPriority(PinFlags::HIGH);
    flags.setSpinLatency(PinFlags::REALTIME);

    gpio.pulsePin(oszi_pin, flags);

    double interval_us = 1000.0;

    for (int i = 0; i < 12; ++i) {
        const auto half_us = static_cast<uint32_t>(std::lround(interval_us));
        gpio.pulsePin(oszi_pin, half_us, half_us);

        const double frequency_khz = (half_us > 0) ? 1000.0 / (static_cast<double>(half_us) * 2.0) : 0.0;

        std::cout << "Interval: " << half_us << " us | " << frequency_khz << " kHz\n";

        std::this_thread::sleep_for(std::chrono::seconds(10));
        interval_us /= 2.0;
    }
}


