/**
 * @file  mydefault_pinflags.cpp
 * @brief PinFlags example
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

/********************************************************************************

        PinFlags
            Worker:
                RUN            Start the process immediately.(default)
                PAUSE          In some cases, it is necessary to pause a protocol or something similar.

            RunMode:
                LOOP           Jop that are to be repeated.(default pulsePin)
                SEQUENCE       Process the jop and enter the waiting queue.(default pwmPin)

            UnitMode:
                UNIT_MILLIS    The job is executed in milliseconds.(default pulsePin)
                UINT_MICROS    The job is executed in microseconds.(default pwmPin)

            InvertMode:
                DIRECT         How level-based operations are passed on. (default)
                INVERT         levels operate in an inverted manner.

            IdleUnit:
                IDLE_MILLIS    Time unit for IdleDuration (default)
                IDLE_MICROS    Time unit for IdleDuration.

            SpinMode:         (that is my interpretation ;) )
                OFF            no spinning is being performed. (default)
                YIELD          The kernel has a say, balanced spinning.
                NOP            The kernel has less to say and optimizes doing nothing.
                BUSY           The kernel no longer has any say—a precise yet brutal method, but sometimes necessary.

            SpinLatency:
                BALANCED       For good results and lower CPU load (default)
                INSANE         It’s brutal, but it delivers razor-sharp results.
                REALTIME       This mode only makes sense in combination with PREEMPT_RT-Patch (otherwise it is eco)

            SpinPriority:
                NONE           Normal user-space priority.  (default)
                LOW         10 The thread is given slight preference.
                MEDIUM      50 The thread is preferred more.
                HIGH        80 The thread is given priority.
                MAX         99 Is not recommended.

            IdleDuration:     Duration of the PinFlags::PAUSE 0-65535 in IdleUnit ms or us.

            jitter_offset: (0-7) in increments of ten 0-140us max microsecons schedule wake up latency

            Recommendations for the latency offset in microsecond mode. Verified values Pi1, Pi3, Pi5
            Please adjust the offset to suit your system 0-7.There are also small differences within the family groups..

           OFFSET_NONE =  0;
           OFFSET_20   =  1;
           OFFSET_40   =  2;
           OFFSET_60   =  3;  //  Pi4-5, CM4-5, Pi400-500
           OFFSET_80   =  4;  //  Pi3, CM3
           OFFSET_100  =  5;  //  Pi2, CM2, ZERO2
           OFFSET_120  =  6;  //  Pi1, CM1, ZERO1
           OFFSET_140  =  7;

*********************************************************************************/

#include <thread>
#include <chrono>

#include "gpiodWrap.hpp"


gpiodWrap gpio;

constexpr int myPin = 17;


void setMyDefaultPinFlags() {

    using namespace gpiodwrap;

    PinFlags flags;
        flags.setWorker(PinFlags::RUN);
        flags.setRunMode(PinFlags::LOOP);
        flags.setInvertMode(PinFlags::DIRECT);
        flags.setUnitMode(PinFlags::MICROS);


        flags.setSpinMode(PinFlags::OFF);
        flags.setSpinLatency(PinFlags::BALANCED);
        flags.setSpinPriority(PinFlags::NONE);
        flags.setJitterOffset(PinFlags::OFFSET_60);

    gpio.pwmPin(myPin, flags);

}


int main() {
    using namespace gpiodwrap;

    std::cout << "Configure line " << myPin << " as output & set PinFlags & runnig software pwm\n\nExit example Ctrl+C\n";
    gpio.configurePin(myPin, OUTPUT);

    setMyDefaultPinFlags();

    gpio.pwmPin(myPin, 60, 400);

    std::this_thread::sleep_for(std::chrono::seconds(6));
}