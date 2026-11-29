/**
 * @file  long_press.cpp
 * @brief Short-click & long-press button controller using interruptPin, pwmPin, and setCycleCount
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


#include <array>
#include <chrono>
#include <thread>
#include <iostream>

#include "gpiodWrap.hpp"

gpiodWrap gpio;

constexpr unsigned int buttonPin = 27;
constexpr unsigned int ledPin    = 17;

uint64_t pressStartMs = 0;
constexpr uint64_t longPressMs = 800;
uint8_t stepIndex = 0;

constexpr std::array<float, 5> brightnessSteps = {0.0f, 25.0f, 50.0f, 75.0f, 100.0f};



int main() {

    using namespace gpiodwrap;


    gpio.configurePin(buttonPin, PULLUP, BOTH, 30);
    gpio.configurePin(ledPin, OUTPUT);

    std::cout << "Smart Dimmer Controller started (Button: GPIO " << buttonPin
              << ", LED: GPIO " << ledPin << ")\n"
              << " - Short press (< 800 ms): Cycle LED brightness (0% / 25% / 50% / 75% / 100%)\n"
              << " - Long press (>= 800 ms): Trigger 5x alert pulse burst and turn off\n\n\n"
              << " Exit example ctrl + c\n\n";
    gpio.interruptPin(buttonPin, [](int pin, auto level, uint64_t timestamp) {

        if (level == IS_FALLING) {
            pressStartMs = timestamp;
            return;
        }

        if (level == IS_RISING && pressStartMs > 0) {
            const uint64_t holdTime = timestamp - pressStartMs;
            pressStartMs = 0;

            if (holdTime >= longPressMs) {
                std::cout << "[LONG PRESS - " << holdTime << " ms] Triggering 6x alert burst on GPIO "
                          << ledPin << "...\n";
                stepIndex = 0;
                gpio.resetPin(ledPin);
                gpio.setCycleCount(ledPin, 6, PulseThread);
                gpio.pulsePin(ledPin, 250, 250);
            } else {

                int count = gpio.getCycleCount(ledPin);
                if ( count != 0) {

                    std::cout << "[LOCKED] Button is locked, waiting for CycleCount: " << count << "\n";
                }
                else {

                    stepIndex = (stepIndex + 1) % brightnessSteps.size();
                    const float duty = brightnessSteps[stepIndex];

                    std::cout << "[SHORT CLICK - " << holdTime << " ms] Setting LED brightness to "
                              << duty << "%\n";

                    if (duty == 0.0f) {
                        gpio.resetPin(ledPin);
                        gpio.setPin(ledPin, LOW);
                    }
                    else {
                        gpio.pwmPin(ledPin, duty, 500);
                    }
                }
            }
        }
    });

    while (true) {

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

}
