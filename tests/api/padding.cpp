#include <iostream>
#include <atomic>
#include <cstdint>
#include <cassert>


    enum class PinValue : int8_t {
        ERROR   = -1,
        LOW     = 0,
        HIGH    = 1
    };

    enum class PinLevel : uint8_t {
        IS_INACTIVE = 0,
        IS_ACTIVE = 1
    };

    enum class PinMode : uint8_t {
        AS_IS = 0,
        INPUT,
        PULLUP,
        PULLDOWN,
        BIAS_DISABLE,

        OUTPUT,
        PUSH_PULL,
        OUTPUT_PULLUP,
        OPEN_DRAIN,
        OPEN_SOURCE
    };

    enum class PinDirection : uint8_t {
        AS_IS = 0,
        INPUT,
        OUTPUT
    };

    enum class PinBias : uint8_t {
        AS_IS = 0,
        DISABLE,
        PULLUP,
        PULLDOWN
    };

    enum class PinDrive : uint8_t {
        PUSH_PULL = 0,
        OPEN_DRAIN,
        OPEN_SOURCE
    };

    enum class PinPolarity : uint8_t {
        ACTIVE_LOW = 0,
        ACTIVE_HIGH
    };

    enum class PinEdge : uint8_t {
        EDGE_NONE = 0,
        AS_IS,
        RISING,
        FALLING,
        BOTH
    };

    enum class PinEdgeLevel : uint8_t {
       NO_EVENTS = 0,
       IS_RISING,
       IS_FALLING
    };

    enum class EventClock : uint8_t {
        MONOTONIC = 0,
        REALTIME,
        HTE
    };

    enum class TimeUnit : uint8_t {
        MILLIS = 0,
        MICROS,
        NANOS
    };

    struct PinConfig {
        const char *consumer = "gpiodWrap";
        uint64_t event_wait_timeout{50000000ULL};
        uint32_t event_buffer_size{32};
        uint16_t debounce{0};

        PinMode      mode     = PinMode::AS_IS;
        PinDirection dir      = PinDirection::INPUT;
        PinBias      bias     = PinBias::DISABLE;
        PinDrive     drive    = PinDrive::PUSH_PULL;
        PinPolarity  polarity = PinPolarity::ACTIVE_HIGH;
        PinEdge      edge     = PinEdge::EDGE_NONE;
        TimeUnit     unit     = TimeUnit::MILLIS;
        EventClock   clock    = EventClock::MONOTONIC;

    };

    struct PinFlags {

        enum Worker      : uint8_t { RUN = 0, STOP = 1, PAUSE = 2};
        enum RunMode     : uint8_t { LOOP = 0, SEQUENCE  = 1 };
        enum UnitMode    : uint8_t { MILLIS = 0, MICROS = 1 };
        enum InvertMode  : uint8_t { DIRECT = 0, INVERT = 1 };

        enum SpinMode     : uint8_t { OFF = 0, YIELD = 1, NOP = 2, BUSY = 3};
        enum SpinLatency  : uint8_t { BALANCED = 0, INSANE = 1, REALTIME = 2 };
        enum SpinPriority : uint8_t { NONE = 0, LOW = 1, MEDIUM = 2,HIGH = 3};


        static constexpr uint8_t OFFSET_NONE = 0;

        static constexpr uint8_t OFFSET_PI5 = 6;    // Pi5, CM5, Pi500
        static constexpr uint8_t OFFSET_PI4 = 7;    // Pi4, CM4, Pi400
        static constexpr uint8_t OFFSET_PI3 = 8;    // Pi3, CM3
        static constexpr uint8_t OFFSET_PI2 = 11;   // Pi2, CM2, ZERO2
        static constexpr uint8_t OFFSET_PI1 = 12;   // Pi1, CM1, ZERO1

        Worker      worker        : 2;
        RunMode     run_mode      : 1;
        UnitMode    unit_mode     : 1;
        InvertMode  invert_mode   : 1;
        SpinMode    spin_mode     : 2;
        SpinLatency spin_lat      : 2;
        SpinPriority  spin_prio   : 2;
        uint32_t    jitter_offset : 5;
        uint32_t    idle_duration : 16;

        PinFlags() :
            worker(RUN),
            run_mode(LOOP),
            unit_mode(MILLIS),
            invert_mode(DIRECT),
            spin_mode(OFF),
            spin_lat(BALANCED),
            spin_prio(NONE),
            jitter_offset(OFFSET_NONE),
            idle_duration(0)
            { }

        constexpr PinFlags& setWorker(Worker w)             { worker        = w; return *this; }
        constexpr PinFlags& setRunMode(RunMode r)           { run_mode      = r; return *this; }
        constexpr PinFlags& setUnitMode(UnitMode u)         { unit_mode     = u; return *this; }
        constexpr PinFlags& setInverMode(InvertMode i)      { invert_mode   = i; return *this; }
        constexpr PinFlags& setSpinMode(SpinMode s)         { spin_mode     = s; return *this; }
        constexpr PinFlags& setSpinLatency(SpinLatency s)   { spin_lat      = s; return *this; }
        constexpr PinFlags& setSpinPriority(SpinPriority s) { spin_prio     = s; return *this; }
        constexpr PinFlags& setJitterOffset(uint8_t j)      { (j > 31)?31:j; jitter_offset = j; return *this; }
        constexpr PinFlags& setIdleDuration(uint16_t d)     { idle_duration = d; return *this; }

    };


int main() {

    std::cout << "Größe: " << sizeof(PinConfig) << " Bytes.\n";
    std::cout << "Alignment: " << alignof(PinConfig) << " Bytes.\n";

    std::cout << "Größe: " << sizeof(PinFlags) << " Bytes.\n";
    std::cout << "Alignment: " << alignof(PinFlags) << " Bytes.\n";
    return 0;
}
