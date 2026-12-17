/**
 * @file  padding.cpp
 * @brief api tests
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

#include <iostream>
#include <atomic>
#include <cstdint>
#include <cassert>
#include <functional>


    enum class PinValue     : int8_t { ERROR = -1, LOW = 0, HIGH = 1 };
    enum class PinLevel     : uint8_t { IS_INACTIVE = 0, IS_ACTIVE = 1 };
    enum class InputMode    : uint8_t { AS_IS = 0, INPUT, PULLUP, PULLDOWN, BIAS_DISABLE };
    enum class OutputMode   : uint8_t { AS_IS = 0, OUTPUT, PUSH_PULL, OUTPUT_PULLUP, OPEN_DRAIN, OPEN_SOURCE };
    enum class PinDirection : uint8_t { AS_IS = 0, INPUT, OUTPUT };
    enum class PinBias      : uint8_t { AS_IS = 0, DISABLE, PULLUP, PULLDOWN };
    enum class PinDrive     : uint8_t { PUSH_PULL = 0, OPEN_DRAIN, OPEN_SOURCE };
    enum class PinPolarity  : uint8_t { ACTIVE_LOW = 0, ACTIVE_HIGH };
    enum class PinEdge      : uint8_t { EDGE_NONE = 0, RISING, FALLING, BOTH };
    enum class PinEdgeLevel : uint8_t { NO_EVENTS = 0, IS_RISING, IS_FALLING };
    enum class EventClock   : uint8_t { MONOTONIC = 0, REALTIME, HTE };
    enum class TimeUnit     : uint8_t { MILLIS = 0, MICROS, NANOS };
    enum class WorkerType   : uint32_t { NoThread = 0, AutoThread = 1, PulseThread = 2, PwmThread = 3, InterruptThread = 4 };


    static constexpr std::size_t MaxLineEntries{30};

    struct PinConfig {

        struct DirBridge {
            PinDirection value = PinDirection::AS_IS;
            constexpr DirBridge() = default;
            constexpr DirBridge(PinDirection v) : value(v) {}
            constexpr DirBridge(InputMode)      : value(PinDirection::INPUT) {}
            constexpr DirBridge(OutputMode)     : value(PinDirection::OUTPUT) {}
            constexpr operator PinDirection() const { return value; }
        };

        struct BiasBridge {
            PinBias value = PinBias::DISABLE;
            constexpr BiasBridge() = default;
            constexpr BiasBridge(PinBias v) : value(v) {}
            constexpr BiasBridge(InputMode v) {
                if (v == InputMode::PULLUP)        value = PinBias::PULLUP;
                else if (v == InputMode::PULLDOWN) value = PinBias::PULLDOWN;
                else                               value = PinBias::DISABLE;
            }
            constexpr BiasBridge(OutputMode v) {
                value = (v == OutputMode::OUTPUT_PULLUP) ? PinBias::PULLUP : PinBias::DISABLE;
            }
            constexpr operator PinBias() const { return value; }
        };

        struct DriveBridge {
            PinDrive value = PinDrive::PUSH_PULL;
            constexpr DriveBridge() = default;
            constexpr DriveBridge(PinDrive v) : value(v) {}
            constexpr DriveBridge(OutputMode v) {
                if (v == OutputMode::OPEN_DRAIN)        value = PinDrive::OPEN_DRAIN;
                else if (v == OutputMode::OPEN_SOURCE) value = PinDrive::OPEN_SOURCE;
                else                                   value = PinDrive::PUSH_PULL;
            }
            constexpr operator PinDrive() const { return value; }
        };

        const char *consumer = "gpiodWrapV1";
        uint16_t debounce{0};

        InputMode     input    = InputMode::AS_IS;
        OutputMode    output   = OutputMode::AS_IS;
        DirBridge     dir      = PinDirection::AS_IS;
        BiasBridge    bias     = PinBias::DISABLE;
        DriveBridge   drive    = PinDrive::PUSH_PULL;
        PinPolarity   polarity = PinPolarity::ACTIVE_HIGH;
        PinEdge       edge     = PinEdge::EDGE_NONE;
        TimeUnit      unit     = TimeUnit::MILLIS;
        EventClock    clock    = EventClock::MONOTONIC;

    };


    struct PinEvent {
        uint32_t buffer_size     = 16;
        uint64_t timeout_ns      = 100000000ULL;
        TimeUnit timestamp_unit = TimeUnit::MILLIS;
        std::function<void(int, PinEdgeLevel, uint64_t)> callback;
    };


    struct PinFlags {
        enum Worker       : uint8_t { RUN = 0, STOP = 1, PAUSE = 2 };
        enum RunMode      : uint8_t { LOOP = 0, SEQUENCE = 1 };
        enum UnitMode     : uint8_t { MILLIS = 0, MICROS = 1 };
        enum InvertMode   : uint8_t { DIRECT = 0, INVERT = 1 };

        enum SpinMode     : uint8_t { OFF = 0, YIELD = 1, NOP = 2, BUSY = 3 };
        enum SpinLatency  : uint8_t { BALANCED = 0, INSANE = 1, REALTIME = 2 };
        enum SpinPriority : uint8_t { NONE = 0, LOW = 1, MEDIUM = 2, HIGH = 3, MAX = 4 };

        static constexpr uint8_t OFFSET_NONE =  0;
        static constexpr uint8_t OFFSET_20   =  1;
        static constexpr uint8_t OFFSET_40   =  2;
        static constexpr uint8_t OFFSET_60   =  3;
        static constexpr uint8_t OFFSET_80   =  4;
        static constexpr uint8_t OFFSET_100  =  5;
        static constexpr uint8_t OFFSET_120  =  6;
        static constexpr uint8_t OFFSET_140  =  7;

        uint32_t values{0};
        uint32_t mask{0};

        PinFlags& setWorker(Worker v)             { apply( 0, 0x03u,   v); return *this; }
        PinFlags& setRunMode(RunMode v)           { apply( 2, 0x01u,   v); return *this; }
        PinFlags& setUnitMode(UnitMode v)         { apply( 3, 0x01u,   v); return *this; }
        PinFlags& setInvertMode(InvertMode v)     { apply( 4, 0x01u,   v); return *this; }
        PinFlags& setIdleUnit(UnitMode v)         { apply( 5, 0x01u,   v); return *this; }
        PinFlags& setSpinMode(SpinMode v)         { apply( 6, 0x03u,   v); return *this; }
        PinFlags& setSpinLatency(SpinLatency v)   { apply( 8, 0x03u,   v); return *this; }
        PinFlags& setSpinPriority(SpinPriority v) { apply(10, 0x07u,   v); return *this; }
        PinFlags& setJitterOffset(uint8_t v)      { apply(13, 0x07u,   v); return *this; }
        PinFlags& setIdleDuration(uint16_t v)     { apply(16, 0xFFFFu, v); return *this; }

        struct UnitBridge {
            TimeUnit unit = TimeUnit::MILLIS;
            constexpr UnitBridge() = default;
            constexpr UnitBridge(TimeUnit u) : unit(u) {}
            constexpr UnitBridge(UnitMode)   : unit(TimeUnit::MILLIS) {}
            constexpr operator TimeUnit() const { return unit; }
        };

        void clear() { values = 0; mask = 0; }

    private:

        void apply(uint8_t shift, uint32_t field_mask, uint32_t val) {
            uint32_t shifted_mask = field_mask << shift;
            values = (values & ~shifted_mask) | ((val & field_mask) << shift);
            mask  |= shifted_mask;
        }
    };

int main() {

    std::cout << "Size of PinEvent:  " << sizeof(PinEvent) << " Bytes. "
              << "Alignment: " << alignof(PinEvent) << " Bytes.\n";

    std::cout << "Size of PinValue:   " << sizeof(PinValue) << " Bytes. "
              << "Alignment: " << alignof(PinValue) << " Bytes.\n";

    std::cout << "Size of PinConfig: " << sizeof(PinConfig) << " Bytes. "
              << "Alignment: " << alignof(PinConfig) << " Bytes.\n";

    std::cout << "Size of PinFlags:   " << sizeof(PinFlags) << " Bytes. "
              << "Alignment: " << alignof(PinFlags) << " Bytes.\n";
    return 0;
}
