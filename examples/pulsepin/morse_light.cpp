/**
 * @file  morse_light.cpp
 * @brief pulsePin example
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
unsigned int repeat        =   2;
unsigned int gap           = 100;
unsigned int max_letters   =  27;
unsigned int main_duration = 500; // offset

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

    main_duration += gap*2;
    gpio.pulsePin(pin, gap, gap);
}


void dah() {

    main_duration += gap*4;
    gpio.pulsePin(pin, gap*3, gap);
}


void letter_space() {

    using namespace gpiodwrap;

    main_duration += gap*3;
    PinFlags flags;
        flags.setWorker(PinFlags::PAUSE);
        flags.setIdleDuration(20);

    gpio.pulsePin(pin, flags);
}


void word_space() {

    using namespace gpiodwrap;

    main_duration += gap*7;
    PinFlags flags;
        flags.setWorker(PinFlags::PAUSE);
        flags.setIdleDuration(40);

    gpio.pulsePin(pin, flags);
}


void sendMorseCode(const char* frame) {

    for(unsigned int r=0; r<repeat; r++) {
        for(size_t i=0; i<strlen(frame); i++) {

            auto it = morse_map.find(frame[i]);
            if (it != morse_map.end()) {

                uint8_t byte_val = it->second;
                uint8_t pattern = byte_val & 0x0F;
                int length  = byte_val >> 4;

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
    }
}


int main () {

    std::cout << "Convert text to Morse code.\n\nExit pulsePin morselight Ctrl+C\n";

    gpio.configurePin(pin, gpiodWrap::OutputMode::OUTPUT);

    for (unsigned int i=0; i<max_letters; i++) {
        morse_map[letters[i]] = morse_bytes[i];
    }

    const char* msg = "HELLO WORLD";
    sendMorseCode(msg);

    std::this_thread::sleep_for(std::chrono::milliseconds{main_duration});
}
