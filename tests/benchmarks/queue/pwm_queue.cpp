#include <iostream>
#include <chrono>
#include <thread>

#include "gpiodWrap.hpp"

gpiodWrap gpio;

constexpr int pin = 17;
bool change = true;
int counter = 1;

int main() {

    using namespace gpiodwrap;

    gpio.configurePin(pin, OUTPUT);

    gpiodWrap::PinFlags flags;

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

            gpio.pwmPin(pin, 60, 400);

            change = !change;
            counter++;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }
}