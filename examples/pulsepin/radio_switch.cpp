/**
 * @file  radio_switch.cpp
 * @breif pulsePin example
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

constexpr int radio_pin = 17;
constexpr int switch_pin = 27;

constexpr int duration = 300;
constexpr int repeat = 8;
bool light_state = true;



void sync() {
    gpio.pulsePin(radio_pin, duration, duration*31);
}


void zero() {
    for (int i=0; i<2; i++)
        gpio.pulsePin(radio_pin, duration, duration*3);
}

void one() {
    for (int i=0; i<2; i++)
        gpio.pulsePin(radio_pin, duration*3, duration);
}

void floating() {
    gpio.pulsePin(radio_pin, duration, duration*3);
    gpio.pulsePin(radio_pin, duration*3, duration);
}


void sendFrames(const char* frame) {

    for(int i=0; i<repeat; i++) {
        for(int i=0; i<12; i++) {
            switch(frame[i]) {
                case '0': zero(); break;
                case '1': one();  break;
                case 'F': floating(); break;
            }
        }
        sync();
    }

}


void lightOn() {
    const char* frame = "0F0F0F0FFF01";
    sendFrames(frame);
}


void lightOff() {
    const char* frame = "0F0F0F0FFF10";
    sendFrames(frame);
}


int main () {

    using namespace gpiodwrap;

    std::cout << "This example sends a 12-bit frame for radio-controlled power outlets (IC PT2262/PT2272 HX2262/2272, SC5272) with the pulse generator.\n"
              << "Additional hardware, such as the FS1000A or similar wireless modules, is required for testing.\n\n"
              << "Exit pulsePin radioswitch Ctrl+C\n";

    gpio.configurePin(switch_pin, PULLUP);
    gpio.configurePin(radio_pin, OUTPUT);

    gpio.pulsePin(radio_pin, PinFlags()
        .setRunMode(PinFlags::SEQUENCE)
        .setUnitMode(PinFlags::MICROS)
        .setJitterOffset(OFFSET_60)
    );


    while (true) { 

        auto change_event = gpio.getPinChange(switch_pin);

        if (change_event == LOW) {

            if (light_state) {
                lightOn();
                std::cout << "Light switch on\n";
            }
            else {
                lightOff();
                std::cout << "Light switch off\n";
            }

            light_state = !light_state;
        }

       std::this_thread::sleep_for(std::chrono::milliseconds{100});
    }
}