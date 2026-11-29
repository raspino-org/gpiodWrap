/**
 * @file  morse_buzzer.cpp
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


/**
• A: · —     (dot dash)
• B: — · · · (dash dot dot dot)
• C: — · — · (dash dot dash dot)
• D: — · ·   (dash dot dot)
• E: ·       (dot)
• F: · · — · (dot dot dash dot)
• G: — — ·   (dash dash dot)
• H: · · · · (dot dot dot dot)
• I: · ·     (dot dot)
• J: · — — — (dot dash dash dash)
• K: — · —   (dash dot dash)
• L: · — · · (dot dash dot dot)
• M: — —     (dash dash)
• N: — ·     (dash dot)
• O: — — —   (dash dash dash)
• P: · — — · (dot dash dash dot)
• Q: — — · — (dash dash dot dash)
• R: · — ·   (dot dash dot)
• S: · · ·   (dot dot dot)
• T: —       (dash)
• U: · · —   (dot dot dash)
• V: · · · — (dot dot dot dash)
• W: · — —   (dot dash dash)
• X: — · · — (dash dot dot dash)
• Y: — · — — (dash dot dash dash)
• Z: — — · · (dash dash dot dot)
*/


#include <map>
#include <array>
#include <chrono>
#include <thread>
#include <cstring>
#include <iostream>

#include <gpiodWrap.hpp>

gpiodWrap gpio;


unsigned int pin           =  17;
unsigned int repeat        =   1;
unsigned int gap           = 100;
unsigned int max_letters   =  27;

std::map<char, uint8_t> morse_map;

const std::array<char, 27> letters = {' ', 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K','L', 'M',
                                      'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z'
};

/**
    0 = dot | 1 = dash
    bit 7-4 number of characters
    bit 3-0 characters

    Morse code read from zero upwards
*/
const std::array<uint8_t, 27> morse_bytes = {
                                            0x00,  // space
                                            0x22,  // A
                                            0x41,  // B
                                            0x45,  // C
                                            0x31,  // D
                                            0x10,  // E
                                            0x44,  // F
                                            0x33,  // G
                                            0x40,  // H
                                            0x20,  // I
                                            0x4E,  // J
                                            0x35,  // K
                                            0x42,  // L
                                            0x23,  // M
                                            0x21,  // N
                                            0x37,  // O
                                            0x46,  // P
                                            0x4B,  // Q
                                            0x32,  // R
                                            0x30,  // S
                                            0x11,  // T
                                            0x34,  // U
                                            0x48,  // V
                                            0x36,  // W
                                            0x49,  // X
                                            0x4D,  // Y
                                            0x43   // Z
};


void dit() {

    using namespace gpiodwrap;

    gpio.pwmPin(pin, PinFlags().setWorker(PinFlags::RUN));
    std::this_thread::sleep_for(std::chrono::milliseconds{gap});
    gpio.pwmPin(pin, PinFlags().setWorker(PinFlags::PAUSE));
}


void dah() {

    using namespace gpiodwrap;

    gpio.pwmPin(pin, PinFlags().setWorker(PinFlags::RUN));
    std::this_thread::sleep_for(std::chrono::milliseconds{gap*3});
    gpio.pwmPin(pin, PinFlags().setWorker(PinFlags::PAUSE));
}


void letter_space() {

    using namespace gpiodwrap;

    gpio.pwmPin(pin, PinFlags().setWorker(PinFlags::PAUSE));
    std::this_thread::sleep_for(std::chrono::milliseconds{gap*3});
}


void word_space() {

    using namespace gpiodwrap;

    gpio.pwmPin(pin, PinFlags().setWorker(PinFlags::PAUSE));
    std::this_thread::sleep_for(std::chrono::milliseconds{gap*7});
}


void sendMorseCode(const char* frame) {

    for(unsigned int r=0; r<repeat; r++) {
        for(size_t i=0; i<strlen(frame); i++) {

            auto it = morse_map.find(frame[i]);
            if (it != morse_map.end()) {

                uint8_t byte_val = it->second;
                uint8_t pattern = byte_val & 0x0F;
                int length  = byte_val >> 4;
                std::cout << it->first << std::flush;
                if (length == 0) {
                   word_space();
                   continue;
                }

                for (int e=0; e<length; e++) {
                    uint8_t bit = pattern >> e & 1;
                    (bit)? dah():dit();
                }
                letter_space();

            }
        }
        std::cout << "\n";
    }
}


int main () {

    using namespace gpiodwrap;

    std::cout << "Convert text to Morse code & buzzer sounds on the line " << pin
              << ".\n A higher priority is required for clean audio. Root privileges are necessary."
              << "\n\nExit pwmPin morse_buzzer Ctrl+C\n";

    gpio.configurePin(pin, OUTPUT);


    for (unsigned int i=0; i<max_letters; i++) {
        morse_map[letters[i]] = morse_bytes[i];
    }

    PinFlags flags;
        flags.setIdleUnit(PinFlags::MICROS);
        flags.setSpinPriority(PinFlags::MEDIUM);
    gpio.pwmPin(pin, flags);

    gpio.pwmPin(pin, 10, 800);


    const char* msg = "HELLO WORLD";
    sendMorseCode(msg);

    gpio.pwmPin(pin, PinFlags().setWorker(PinFlags::STOP));

    return 0;
}
