/**
 * @file  flags.cpp
 * @brief benchmark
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
 *
 * @brief Configuration methods for pulsePin and pwmPin.
 *
 * Pin settings can be applied either via direct member functions 
 * (e.g., gpio.setWorker(pin, PinFlags::RUN)) or by passing a PinFlags object.
 *
 * Available PinFlags Methods & Values:
 *
 * - setWorker       [RUN, STOP, PAUSE]                  (PAUSE is required to apply IdleDuration)
 * - setRunMode      [LOOP, SEQUENCE]
 * - setUnitMode     [MILLIS, MICROS]
 * - setInvertMode   [DIRECT, INVERT]
 * - setIdleUnit     [MILLIS, MICROS]
 * - setSpinMode     [OFF, YIELD, NOP, BUSY]
 * - setSpinLatency  [BALANCED, INSANE, REALTIME]        (BALANCED recommended; REALTIME requires PREEMPT_RT patch)
 * - setSpinPriority [NONE, LOW, MEDIUM, HIGH, MAX]      (Priorities: 10, 50, 80, 99. WARNING: MAX can freeze the system)
 * - setIdleDuration [uint16_t: 0 - 65535]               (Duration in ms or us, defined by IdleUnit)
 *
 * - setJitterOffset [uint8_t / OFFSET_XXX]              (Pi 1, Pi 3, and Pi 5 measured at idle via Rigol oscilloscope; other values are estimates)
 *     OFFSET_NONE = 0;
 *     OFFSET_20   = 1;
 *     OFFSET_40   = 2;
 *     OFFSET_60   = 3;  // Pi 4, CM4, Pi 400 & Pi 5, CM5, Pi 500
 *     OFFSET_80   = 4;  // Pi 3, CM3
 *     OFFSET_100  = 5;  // Pi 2, CM2, Zero 2
 *     OFFSET_120  = 6;  // Pi 1, CM1, Zero 1
 *     OFFSET_140  = 7;
 *
 * Usage Example (Named PinFlags Object):
 *
 *   gpiodWrap::PinFlags flags;
 *   flags.setWorker(gpiodWrap::PinFlags::RUN);
 *   flags.setRunMode(gpiodWrap::PinFlags::SEQUENCE);
 *   flags.setUnitMode(gpiodWrap::PinFlags::MILLIS);
 *   flags.setInvertMode(gpiodWrap::PinFlags::DIRECT);
 *   flags.setIdleUnit(gpiodWrap::PinFlags::MILLIS);
 *   flags.setSpinMode(gpiodWrap::PinFlags::OFF);
 *   flags.setSpinLatency(gpiodWrap::PinFlags::BALANCED);
 *   flags.setSpinPriority(gpiodWrap::PinFlags::NONE);
 *   flags.setJitterOffset(OFFSET_60);
 *   flags.setIdleDuration(200);
 *
 *   gpio.pwmPin(linenum, flags);
 */

#include <chrono>
#include <thread>
#include <iostream>

#include "gpiodWrap.hpp"

gpiodWrap gpio;

constexpr int pin = 17;


int main() {

    using namespace gpiodwrap;

    gpio.configurePin(pin, OUTPUT);

    // Pin settings can be configured in three different ways:

    // 1. Inline Builder Pattern (Method Chaining)
    // Creates and passes a temporary PinFlags object directly in the function call.
    gpio.pulsePin(pin, PinFlags()
        .setWorker(PinFlags::RUN)
        .setRunMode(PinFlags::SEQUENCE)
        .setJitterOffset(6)
    );

    //*******************************************

    gpio.pulsePin(pin, 500, 500);

    std::this_thread::sleep_for(std::chrono::milliseconds(2000));


    // 2. Named Configuration Object (Reusable PinFlags)
    // Configures a PinFlags instance first, making it easy to reuse across multiple pins.
    gpiodWrap::PinFlags flags;
    flags.setWorker(PinFlags::PAUSE);
    flags.setRunMode(PinFlags::LOOP);
    flags.setIdleDuration(1000);

    gpio.pulsePin(pin, flags);

    //*******************************************

    gpio.pulsePin(pin, 800, 600);

    std::this_thread::sleep_for(std::chrono::milliseconds(6000));


    // 3. Direct Member Setters (Per-Pin Configuration)
    // Sets each parameter individually on the gpio instance for a specific pin.
    gpio.setWorker(pin, PinFlags::RUN);
    gpio.setRunMode(pin, PinFlags::LOOP);
    gpio.setUnitMode(pin, PinFlags::MILLIS);
    gpio.setInvertMode(pin, PinFlags::DIRECT);
    gpio.setIdleUnit(pin, PinFlags::MILLIS);
    gpio.setSpinMode(pin, PinFlags::OFF);
    gpio.setSpinLatency(pin, PinFlags::BALANCED);
    gpio.setSpinPriority(pin, PinFlags::NONE);
    gpio.setJitterOffset(pin, OFFSET_60);
    gpio.setIdleDuration(pin, 200);


}
