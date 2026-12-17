/**
 * @file  buzzer_alert.cpp
 * @brief pwmPin example
 *
 * @author Kay Donau
 * @date 12.2026
 *
 * @github https://github.com/raspino-org/gpiodWrap
 *
 * gpiodWrap is a part of the Raspino-Project <https://raspino.org>
 * @copyright Copyright (c) 2025-2026 Raspino-Projekt <dev@raspino.org>
 * @license GNU General Public License v3.0 (GPL-3.0-or-later)
 */



#include <thread>
#include <chrono>
#include <iostream>


#include "gpiodWrap.hpp"

gpiodWrap gpio;

constexpr int buzzer = 17;

bool change = true;
unsigned long alert_interval = 800;
unsigned long last_time = 0;


unsigned long now_ms() {
    using namespace std::chrono;

    static const auto start = std::chrono::steady_clock::now();

    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start
    ).count();
}


bool timer(unsigned long interval) {
    unsigned long now = now_ms();

    if (last_time == 0) last_time = now;

    if (now - last_time >= interval) {
        last_time = 0;
        return true;
    }
    return false;
}


void alert() {

    using namespace gpiodwrap;

    if(change) gpio.setWorker(buzzer, PinFlags::RUN);
    else gpio.setWorker(buzzer, PinFlags::PAUSE);

}


int main(int argc, char* argv[]) {

    using namespace gpiodwrap;

    std::cout << "For this test, you need a passive piezo buzzer on line " << buzzer << ".\n"
              << "Launch sudo buzzer_alert which parameters low, medium, or high for thread priority—and you will hear a difference.\n"
              << "sudo buzzer_alert medium\n\n"
              << "Exit pwmPin buzzeralert Ctrl+C\n";

    gpio.configurePin(buzzer, OUTPUT);

    PinFlags flags;

        if (argc > 1) {
            if (std::string(argv[1]) == "low") flags.setSpinPriority(PinFlags::LOW);
            else if (std::string(argv[1]) == "medium") flags.setSpinPriority(PinFlags::MEDIUM);
            else if (std::string(argv[1]) == "high") flags.setSpinPriority(PinFlags::HIGH);
            else flags.setSpinPriority(PinFlags::NONE);
        }

        flags.setIdleUnit(PinFlags::MILLIS);
        flags.setIdleDuration(200);

    gpio.pwmPin(buzzer, flags);

    gpio.pwmPin(buzzer, 80, 600);


    while (true) { 

        if (timer(alert_interval)) {
            alert();
            change = !change;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
}
