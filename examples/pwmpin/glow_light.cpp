/**
 * @file  glow_light.cpp
 * @brief pwmPin example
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


#include <iostream>
#include <chrono>
#include <thread>
#include <random>
#include <algorithm>

#include "gpiodWrap.hpp"


gpiodWrap gpio;

constexpr int ledPin = 17;
constexpr int pwmFrequency = 250;

int main() {
    using namespace gpiodwrap;

    gpio.configurePin(ledPin, OUTPUT);

    std::random_device rd;
    std::mt19937 gen(rd());

    std::uniform_int_distribution<> brightnessDist(15, 90);
    std::uniform_int_distribution<> durationDist(30, 150);

    std::cout << "Glowing LED using software PWM\n\nExit pwmPin glowlight Ctrl+C\n";

    int currentPercent = 50;

    while (true) {

        int targetPercent = brightnessDist(gen);
        int holdDuration = durationDist(gen);

        while (currentPercent != targetPercent) {
            if (currentPercent < targetPercent) {
                currentPercent += 2;
                if (currentPercent > targetPercent) currentPercent = targetPercent;
            } else {
                currentPercent -= 1;
                if (currentPercent < targetPercent) currentPercent = targetPercent;
            }

            gpio.pwmPin(ledPin, currentPercent, pwmFrequency);

            std::this_thread::sleep_for(std::chrono::milliseconds(4));
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(holdDuration));
    }

    return 0;
}

