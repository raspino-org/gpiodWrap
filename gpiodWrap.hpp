/**
 * @file gpiodWrap.hpp
 * @brief Lightweight C++ wrapper for libgpiod  GPIO access.
 *
 * Simplifies GPIO input/output handling on Linux systems using libgpiod.
 * Supports basic operations such as set/get, toggling, and automatic cleanup.
 *
 * Requires:
 *  - libgpiod (version 2.x recommended)
 *
 * @author Kay Donau
 * @gpiodWrap
 * @version 2.0.1-unstable
 * @date 2026-12-15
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



#ifdef NO_SIGNAL_HANDLING
    constexpr bool EnableSignalHandling = false;
#else
    constexpr bool EnableSignalHandling = true;
#endif


#pragma once


#include <gpiod.h>

#include <mutex>
#include <array>
#include <queue>
#include <string>
#include <cstdio>
#include <atomic>
#include <chrono>
#include <thread>
#include <cstdint>
#include <sched.h>
#include <csignal>
#include <cstring>
#include <sstream>
#include <utility>
#include <iostream>
#include <optional>
#include <pthread.h>
#include <algorithm>
#include <functional>
#include <filesystem>
#include <type_traits>



template<typename>
inline constexpr bool always_false = false;


class gpiodWrap {

public:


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


    static constexpr std::size_t MaxLineEntries{32};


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

        const char *consumer = "gpiodWrap";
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



    explicit gpiodWrap(int chipNum = -1) {

        if constexpr (EnableSignalHandling) watchdog();

        openChip(chipNum);

/*
        PinFlags pwm_default = PinFlags().setUnitMode(PinFlags::MICROS);
        for (uint8_t i=0; i<MaxLineEntries; ++i) {
            pwm_flags[i].applyPacket(pwm_default);
        }
*/
    }


    ~gpiodWrap() {

        if constexpr (EnableSignalHandling) {
            watchdog_running.store(false, std::memory_order_relaxed);
            if (watchdog_thread.joinable()) watchdog_thread.join();
        }

        closeChip();
    }



   /**
    * @brief Opens a GPIO chip device by its index number or via auto-detection.
    *
    * Automatically closes any previously opened chip before opening the new one.
    *
    * @param  num Chip number (e.g., 0 for `/dev/gpiochip0`). If omitted or set to -1,
    *         the appropriate GPIO chip is detected automatically via findChip().
    * @return 0 on success, or -1 on failure.
    */
    int openChip(int num = -1) {

        if (chip) closeChip();

        std::string raw_path = (num == -1) ? findChip() : (num >= 0 ? "/dev/gpiochip" + std::to_string(num) : "");

        if (raw_path.empty()) return -1;

        std::error_code ec;
        std::filesystem::path resolved_path = std::filesystem::canonical(raw_path, ec);

        if (ec) return -1;

        chip = gpiod_chip_open(resolved_path.c_str());
        if (!chip) return -1;

        chip_closing.store(false, std::memory_order_relaxed);
        return 0;
    }



   /**
    * @brief Safely shuts down the GPIO chip, stops all workers, and releases resources.
    *
    * Thread-safe shutdown routine that halts background worker threads, resets all active
    * GPIO lines to a safe state, releases line requests, and closes the chip handle.
    *
    * @note Using the built-in signal handler is recommended so this cleanup runs automatically
    *       on program termination (e.g., SIGINT / SIGTERM).
    */
    void closeChip() {

        bool expected = false;

        if (!chip_closing.compare_exchange_strong(expected, true)) return;

        stopWorkerThreads();

        for (uint8_t line = 0; line < MaxLineEntries; ++line) {

            {
                std::scoped_lock lock(static_line_data[line].mtx);
                auto& data = static_line_data[line];
                if (data.request != nullptr) {
                    safeStateLine(data.request, line);
                    gpiod_line_request_release(data.request);
                    data.request = nullptr;
                }
            }
        }

        if (chip) {
            gpiod_chip_close(chip);
            chip = nullptr;
        }

        for (int i=0; i<MaxLineEntries; i++)
            clearLineState(i, true);

        chip_closing.store(false, std::memory_order_relaxed);
    }



   /**
    * @brief Current GPIO chip info.
    *
    *
    * @return string of chip info.
    */
    std::string getChipInfo() {

        if (readChipInfo() < 0) return "No chip found";

        std::stringstream ss;
        ss << "Chip fd = " << chip_info.fd    << "\n";
        ss << "Lines = "   << chip_info.lines << "\n";
        ss << "Name = "    << chip_info.name  << "\n";
        ss << "Label = "   << chip_info.label << "\n";
        ss << "Path = "    << chip_info.path  << "\n";
        chip_info.reset();

        return ss.str();
    }



    /**
    * @brief  Configures and requests a line in INPUTMODE.
    * @param  pin GPIO line number (BCM numbering).
    * @param  PinMode combines the logical direction (input/output) with the 
    *         physical hardware configurations (pull resistors and output drivers) 
    *         of the libgpiod interface into distinct combinations.
    * @param  Debounce sets the kernel debounce time.
    * @param  PinPolarity can be used to adjust the polarity ACTIVE_HIGH/ACTIVE_LOW.
    * @param  Consumer line entity.
    * @return 0 on success, or a negative error code on failure.
    */
    int configurePin(unsigned int pin,
                      InputMode mode,
                      uint16_t debounce = 0,
                      PinPolarity polarity = PinPolarity::ACTIVE_HIGH,
                      const char *consumer = "gpiodWrap")
    {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;

        PinConfig config;
            config.input    = mode;
            config.debounce = debounce;
            config.polarity = polarity;
            config.consumer = consumer;

        return lineRequest(pin, config);

    }



    /**
    * @brief  Configures and requests a line in OUTPUTMODE line.
    * @param  pin GPIO line number (BCM numbering).
    * @param  PinMode combines the logical direction (input/output) with the 
    *         physical hardware configurations (pull resistors and output drivers) 
    *         of the libgpiod interface into distinct combinations.
    * @param  Debounce sets the kernel debounce time.
    * @param  PinPolarity can be used to adjust the polarity ACTIVE_HIGH/ACTIVE_LOW.
    * @param  Consumer line entity.
    * @return 0 on success, or a negative error code on failure.
    */
    int configurePin(unsigned int pin,
                      OutputMode mode,
                      PinPolarity polarity = PinPolarity::ACTIVE_HIGH,
                      const char *consumer = "gpiodWrap")
    {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;

        PinConfig config;
            config.output   = mode;
            config.polarity = polarity;
            config.consumer = consumer;

        return lineRequest(pin, config);

    }



    /**
    * @brief Configures and requests a EVENT/INTERRUPT line.
    * @param pin GPIO line number (BCM numbering).
    * @param PinMode combines the logical direction (input/output) with the 
    *        physical hardware configurations (pull resistors and output drivers) 
    *        of the libgpiod interface into distinct combinations.
    * @param PinEdge determines the edge of the event.
    * @param Debounce sets the kernel debounce time.
    * @param PinPolarity can be used to adjust the polarity ACTIVE_HIGH/ACTIVE_LOW.
    * @param Consumer line entity.
    * @return 0 on success, or a negative error code on failure.
    */
    int configurePin(unsigned int pin,
                     InputMode mode,
                     PinEdge edge,
                     uint16_t debounce = 0,
                     PinPolarity polarity = PinPolarity::ACTIVE_HIGH,
                     const char* consumer = "gpiodWrap")
    {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;

        PinConfig config;
        config.input    = mode;
        config.edge     = edge;
        config.debounce = debounce;
        config.polarity = polarity;
        config.consumer = consumer;

        return lineRequest(pin, config);

    }



   /**
    * @brief Configures a GPIO line using the specified PinConfig settings.
    *
    * @param  pin GPIO line number (BCM numbering).
    * @param  config Configuration struct defining direction, bias, drive, edge detection, and debounce.
    * @return 0 on success, or a negative error code on failure.
    */
    int configurePin(unsigned int pin, const PinConfig& config) {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;
        return lineRequest(pin, config);

    }




    int reconfigurePin(unsigned int pin, const PinConfig& config, PinValue initial_val = PinValue::LOW) {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;

        PinConfig merged = config;
        if (!merged.consumer || merged.consumer[0] == '\0') {
            std::scoped_lock lock(static_line_data[pin].mtx);
            merged.consumer = static_line_data[pin].consumer.c_str();
        }

        return lineRequest(pin, merged, initial_val);
    }

    int reconfigurePin(unsigned int pin,
                       InputMode mode,
                       uint16_t debounce = 0,
                       PinPolarity polarity = PinPolarity::ACTIVE_HIGH,
                       const char* consumer = nullptr)
    {
        PinConfig config;
        config.input    = mode;
        config.debounce = debounce;
        config.polarity = polarity;
        config.consumer = consumer;
        return reconfigurePin(pin, config);
    }

    int reconfigurePin(unsigned int pin,
                       OutputMode mode,
                       PinPolarity polarity = PinPolarity::ACTIVE_HIGH,
                       const char* consumer = nullptr,
                       PinValue initial_val = PinValue::LOW)
    {
        PinConfig config;
        config.output   = mode;
        config.polarity = polarity;
        config.consumer = consumer;
        return reconfigurePin(pin, config, initial_val);
    }

    int reconfigurePin(unsigned int pin,
                       InputMode mode,
                       PinEdge edge,
                       uint16_t debounce = 0,
                       PinPolarity polarity = PinPolarity::ACTIVE_HIGH,
                       const char* consumer = nullptr)
    {
        PinConfig config;
        config.input    = mode;
        config.edge     = edge;
        config.debounce = debounce;
        config.polarity = polarity;
        config.consumer = consumer;
        return reconfigurePin(pin, config);
    }



   /**
    * @brief Stops active background workers on a pin and resets its output level.
    *
    * Halts any running pulse, PWM, or interrupt worker threads associated with the pin.
    * If the line is configured as an output, sets it to the specified logic level
    * while keeping the line request active for further use.
    *
    * @param  pin GPIO line number (BCM numbering).
    * @param  val Target logic level for output pins after reset (default: PinValue::LOW).
    * @return 0 on success, or a negative error code on failure.
    */
    int resetPin(unsigned int pin, PinValue val = PinValue::LOW, bool full_reset = false) {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;

        stopWorkerThreads(pin);

        clearLineState(pin, full_reset);

        if (static_line_data[pin].is_output) return setPin(pin, val);

        return 0;
    }



   /**
    * @brief Resets a line, sets it to a safe state, and releases its GPIO line request.
    *
    * Stops all background workers via resetPin(), transitions the line into a safe hardware
    * state, and releases the underlying libgpiod line request so the line can be reconfigured
    * or used by other processes.
    *
    * @param  pin GPIO line number (BCM numbering).
    * @return 0 on success, or a negative error code on failure.
    */
    int releasePin(unsigned int pin) {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;

        const int8_t result = resetPin(pin);
        if (result != 0) return result;

        gpiod_line_request* req = nullptr;

        {
            std::scoped_lock lock(static_line_data[pin].mtx);
            req = static_line_data[pin].request;
            static_line_data[pin].request = nullptr;
        }

        if (req != nullptr) {
            const int8_t res = safeStateLine(req, pin);
            gpiod_line_request_release(req);
            if (res != 0) return res;
        }

        return 0;
    }




   /**
    * @brief Sets the logic level of an output line.
    *
    * @param  pin GPIO line number (BCM numbering).
    * @param  value Logic level to set (PinValue::HIGH or PinValue::LOW).
    * @return 0 on success, or a negative error code on failure.
    */
    int setPin(unsigned int pin, PinValue value) {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;

        std::scoped_lock lock(static_line_data[pin].mtx);
        if (static_line_data[pin].request == nullptr) return -3;

        const int8_t res = gpiod_line_request_set_value(static_line_data[pin].request, pin, static_cast<gpiod_line_value>(value));
        if (res != 0) return -4;

        return 0;

    }



   /*
    * @brief Reads the current logic level of a GPIO line.
    *
    * @param  pin GPIO line number (BCM numbering).
    * @return PinValue::HIGH, PinValue::LOW, or PinValue::ERROR on failure.
    */
    PinValue getPin(unsigned int pin) {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return PinValue::ERROR;

        std::scoped_lock lock(static_line_data[pin].mtx);
        if (static_line_data[pin].request == nullptr) return PinValue::ERROR;

        const int8_t value = gpiod_line_request_get_value(static_line_data[pin].request, pin);
        if (value < 0) return PinValue::ERROR;

        return (value) ? PinValue::HIGH : PinValue::LOW;
    }




    /**
    * @brief Reads the logic level of a line.
    *
    * @param  pin GPIO line number (BCM numbering).
    * @return PinValue::HIGH, PinValue::LOW, or PinValue::ERROR on failure.
    */
    std::optional<PinValue> getPinChange(unsigned int pin) {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return PinValue::ERROR;

        int8_t value = -1;
        {
            std::scoped_lock lock(static_line_data[pin].mtx);
            if (static_line_data[pin].request == nullptr) return PinValue::ERROR;
            value = gpiod_line_request_get_value(static_line_data[pin].request, pin);
        }
        if (value < 0) return PinValue::ERROR;

        const bool rawValue = (value != 0);

        if (!line_change[pin].received) {
            line_change[pin].current = rawValue;
            line_change[pin].received = 1;
            return std::nullopt;
        }

        if (line_change[pin].current == rawValue) {
            return std::nullopt; 
        }

        line_change[pin].current = rawValue;

        return (rawValue) ? PinValue::HIGH : PinValue::LOW;
    }




   /**
    * @brief Generates a timed pulse signal on the specified GPIO pin.
    *
    * Supports multiple configuration styles: pass a PinFlags object inline,
    * reuse a pre-configured PinFlags instance, or configure settings via direct
    * member functions beforehand.
    *
    * @param  pin GPIO line number (BCM numbering).
    * @param  flags Configuration object defining worker state, run mode, timing, and spin behavior.
    * @return 0 on success, or a negative error code on failure.
    */
    int pulsePin(unsigned int pin, const PinFlags& flags) {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;

        return setWorkerData(pin, WorkerType::PulseThread, flags);

    }



    /**
    * @brief Starts a pulse signal with specific high and low durations.
    *
    * @param  pin GPIO line number (BCM numbering).
    * @param  high_duration Duration of the HIGH state (in ms or us, depending on UnitMode).
    * @param  low_duration  Duration of the LOW state (in ms or us, depending on UnitMode).
    * @return 0 on success, or a negative error code on failure.
    */
    int pulsePin(unsigned int pin, uint32_t high_duration, uint32_t low_duration) {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;


        pulse_last_high[pin].store(high_duration, std::memory_order_relaxed);
        pulse_last_low[pin].store(low_duration, std::memory_order_relaxed);

        {
            std::scoped_lock lock(pulse_data[pin].mtx);
            pulse_data[pin].queue.push({high_duration, low_duration, pulse_flags[pin].get()});
        }

        if (!line_threads[pin].lock.load(std::memory_order_relaxed)) {
            const int8_t result = pulsePin(pin, PinFlags{});
            if (result != 0) {
                std::scoped_lock lock(pulse_data[pin].mtx);
                if (!pulse_data[pin].queue.empty()) pulse_data[pin].queue.pop();
                line_threads[pin].reset();

                return result;
            }
        }

        return 0;
    }



   /**
    * @brief Generates a software PWM signal on the specified GPIO pin.
    *
    * Timing precision and CPU spin behavior can be fine-tuned using PinFlags
    * (e.g., setSpinMode, setSpinLatency, setJitterOffset).
    *
    * @param  pin GPIO line number (BCM numbering).
    * @param  flags Configuration object controlling PWM execution and timing offsets.
    * @return 0 on success, or a negative error code on failure.
    */
    int pwmPin(unsigned int pin, const PinFlags& flags) {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;

        return setWorkerData(pin, WorkerType::PwmThread, flags);

    }



   /**
    * @brief Starts a software PWM signal on the specified GPIO line.
    *
    * Timing precision, jitter compensation, and worker behavior can be adjusted
    * beforehand or concurrently via PinFlags or direct setter methods.
    *
    * @param pin          GPIO line number (BCM numbering).
    * @param duty_cycle   PWM duty cycle in percent (0.0f to 100.0f).
    * @param frequency_hz Target PWM frequency in Hertz (Hz).
    * @return             0 on success, or a negative error code on failure.
    */
    int pwmPin(unsigned int pin, float duty_cycle, uint32_t frequency_hz) {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;
        if (frequency_hz == 0) return -8;

        duty_cycle = std::clamp(duty_cycle, 0.0f, 100.0f);
        uint32_t period_us = 1000000 / frequency_hz;
        uint32_t high_us   = static_cast<uint32_t>((period_us * duty_cycle) / 100.0f);
        uint32_t low_us    = period_us - high_us;

        pwm_flags[pin].applyPacket(PinFlags().setUnitMode(PinFlags::MICROS));
        pwm_last_high[pin].store(high_us, std::memory_order_relaxed);
        pwm_last_low[pin].store(low_us, std::memory_order_relaxed);

        {
            std::scoped_lock lock(pwm_data[pin].mtx);
            pwm_data[pin].queue.push({high_us, low_us, pwm_flags[pin].get()});
        }

        if (!line_threads[pin].lock.load(std::memory_order_relaxed)) {
            const int8_t result = pwmPin(pin, PinFlags{});
            if (result != 0) {
                std::scoped_lock lock(pwm_data[pin].mtx);
                if (!pwm_data[pin].queue.empty()) pwm_data[pin].queue.pop();
                line_threads[pin].reset();
                return result;
            }
        }

        return 0;
    }


    /**
     * @brief Updates runtime control flags for an active interrupt worker on a pin.
     *
     * Applies a PinFlags packet (such as RUN, PAUSE, STOP, idle duration, run mode,
     * or spin priority) to the pin's InterruptThread without restarting or
     * re-registering the user callback.
     *
     * @param pin   GPIO line offset number.
     * @param flags PinFlags packet containing the worker control settings to apply.
     * @return 0 on success, or a negative error code if the pin request or update fails.
     */
    int interruptPin(unsigned int pin, const PinFlags& flags) {
        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;

        return setWorkerData(pin, WorkerType::InterruptThread, flags);
    }


    /**
     * @brief Starts an interrupt worker thread that invokes a callback on line edge events.
     *
     * Stops any active worker on the pin, sets the interrupt worker flags to RUN,
     * and launches an InterruptThread reading edge events with the configured
     * buffer size, wait timeout, and timestamp unit.
     *
     * @tparam Func          Callable with signature void(), void(int),
     *                       void(int, PinEdgeLevel), void(int, uint64_t),
     *                       or void(int, PinEdgeLevel, uint64_t).
     * @param pin            GPIO line offset number.
     * @param userCallback   Callback invoked for each matching edge event.
     * @param timestamp_unit Unit used to scale event timestamps (default: TimeUnit::MILLIS).
     * @param buffer_size    Number of edge events per buffer; 0 is clamped to 1 (default: 32).
     * @param timeout_ns     Wait timeout per poll cycle in nanoseconds (default: 50000000ULL).
     * @return 0 on success, -3 if the pin has not been requested, or a negative error code on failure.
     */
    template <typename Func,
              typename = std::enable_if_t<!std::is_same_v<std::decay_t<Func>, PinFlags>>>
    int interruptPin(unsigned int pin,
                    Func&& userCallback,
                    TimeUnit timestamp_unit = TimeUnit::MILLIS,
                    uint32_t buffer_size     = 32,
                    uint64_t timeout_ns      = 50000000ULL)
    {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;

        {
            std::scoped_lock lock(static_line_data[pin].mtx);
            if (!static_line_data[pin].request) return -3;
        }

        PinEvent cfg;
        cfg.buffer_size    = (buffer_size == 0) ? 1 : buffer_size;
        cfg.timeout_ns     = timeout_ns;
        cfg.timestamp_unit = timestamp_unit;

        if constexpr (std::is_invocable_v<Func, int, PinEdgeLevel, uint64_t>) {
            cfg.callback = std::forward<Func>(userCallback);
        }
        else if constexpr (std::is_invocable_v<Func, int, PinEdgeLevel>) {
            cfg.callback = [cb = std::forward<Func>(userCallback)](int p, PinEdgeLevel e, uint64_t) { cb(p, e); };
        }
        else if constexpr (std::is_invocable_v<Func, int, uint64_t>) {
            cfg.callback = [cb = std::forward<Func>(userCallback)](int p, PinEdgeLevel, uint64_t t) { cb(p, t); };
        }
        else if constexpr (std::is_invocable_v<Func, int>) {
            cfg.callback = [cb = std::forward<Func>(userCallback)](int p, PinEdgeLevel, uint64_t) { cb(p); };
        }
        else if constexpr (std::is_invocable_v<Func>) {
            cfg.callback = [cb = std::forward<Func>(userCallback)](int, PinEdgeLevel, uint64_t) { cb(); };
        }
        else {
            static_assert(sizeof(Func) == 0,
                "Callback must be void(), void(int), void(int, PinEdgeLevel), void(int, uint64_t) or void(int, PinEdgeLevel, uint64_t)");
        }

        stopWorkerThreads(pin);

        irq_flags[pin].applyPacket(PinFlags().setWorker(PinFlags::RUN));

        const int8_t result = startThreadWorker(pin, WorkerType::InterruptThread, std::move(cfg));
        if (result != 0) return result;

        return 0;

    }



    int setWorker(unsigned int pin, PinFlags::Worker v)             { return applyFlagAuto(pin, PinFlags().setWorker(v)); }
    int setRunMode(unsigned int pin, PinFlags::RunMode v)           { return applyFlagAuto(pin, PinFlags().setRunMode(v)); }
    int setUnitMode(unsigned int pin, PinFlags::UnitMode v)         { return applyFlagAuto(pin, PinFlags().setUnitMode(v)); }
    int setInvertMode(unsigned int pin, PinFlags::InvertMode v)     { return applyFlagAuto(pin, PinFlags().setInvertMode(v)); }
    int setIdleUnit(unsigned int pin, PinFlags::UnitMode v)         { return applyFlagAuto(pin, PinFlags().setIdleUnit(v)); }
    int setSpinMode(unsigned int pin, PinFlags::SpinMode v)         { return applyFlagAuto(pin, PinFlags().setSpinMode(v)); }
    int setSpinLatency(unsigned int pin, PinFlags::SpinLatency v)   { return applyFlagAuto(pin, PinFlags().setSpinLatency(v)); }
    int setSpinPriority(unsigned int pin, PinFlags::SpinPriority v) { return applyFlagAuto(pin, PinFlags().setSpinPriority(v)); }
    int setJitterOffset(unsigned int pin, uint8_t v)                { return applyFlagAuto(pin, PinFlags().setJitterOffset(v)); }
    int setIdleDuration(unsigned int pin, uint16_t v)               { return applyFlagAuto(pin, PinFlags().setIdleDuration(v)); }



   /**
    * @brief Sets the number of execution cycles for a queued pin operation.
    *
    * Defines how many times a pulse or PWM sequence is repeated for the queued task
    * before moving on (in SEQUENCE mode) or before repeating the latest entry (in LOOP mode).
    *
    * @param pin    GPIO line number (BCM numbering).
    * @param count  Number of cycles to execute for the operation.
    * @param target Target worker thread type to apply the cycle count to (default: WorkerType::AutoThread).
    * @return       0 on success, or a negative error code on failure.
    */
    int setCycleCount(unsigned int pin, uint32_t count, WorkerType target = WorkerType::AutoThread) {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;

        WorkerType active = (target == WorkerType::AutoThread)
            ? static_cast<WorkerType>(line_threads[pin].active_type.load(std::memory_order_acquire))
            : target;

        if (active == WorkerType::PulseThread)          pulse_cycles[pin].store(count, std::memory_order_release);
        else if (active == WorkerType::PwmThread)       pwm_cycles[pin].store(count, std::memory_order_release);
        else if (active == WorkerType::InterruptThread) irq_cycles[pin].store(count, std::memory_order_release);
        else {
            pulse_cycles[pin].store(count, std::memory_order_release);
            pwm_cycles[pin].store(count, std::memory_order_release);
            irq_cycles[pin].store(count, std::memory_order_release);
        }

        return 0;
    }



   /**
    * @brief Retrieves the currently configured cycle count for a pin worker.
    *
    * @param pin    GPIO line number (BCM numbering).
    * @param target Target worker thread type to query (default: WorkerType::AutoThread).
    * @return       The configured number of execution cycles, 0 if not set, or a negative error code on failure.
    */
    int getCycleCount(unsigned int pin, WorkerType target = WorkerType::AutoThread) {

        const int8_t valid = validRequest(pin);
        if (valid != 0) return valid;

        WorkerType active = (target == WorkerType::AutoThread)
            ? static_cast<WorkerType>(line_threads[pin].active_type.load(std::memory_order_acquire))
            : target;

        if (active == WorkerType::PulseThread)          return pulse_cycles[pin].load(std::memory_order_acquire);
        else if (active == WorkerType::PwmThread)       return pwm_cycles[pin].load(std::memory_order_acquire);
        else if (active == WorkerType::InterruptThread) return irq_cycles[pin].load(std::memory_order_acquire);

        return 0;
    }



   /**
    * @brief Readable terminal output of API error codes.
    *
    * @param err_num  (int err_num = setPin(line_num, PinValue);)
    */
    void getDebugMsg(int err_num) const {

        std::string_view err_msg;
        switch (err_num) {
            case -22: err_msg = " [GPIOD] Line settings was not successful"; break;
            case -21: err_msg = " [GPIOD] Line request config was not successful"; break;
            case -20: err_msg = " [GPIOD] Line request was not successful"; break;
            case -12: err_msg = " [APP] Thread priority outside the valid range"; break;
            case -11: err_msg = " [APP] Thread not exist"; break;
            case -10: err_msg = " [APP] Thread cannot be joined"; break;
            case  -9: err_msg = " [APP] Thread was not started"; break;
            case  -8: err_msg = " [APP] Passed an invalid value"; break;
            case  -7: err_msg = " [APP] Invalid time unit"; break;
            case  -6: err_msg = " [APP] Line number outside the valid range"; break;
            case  -5: err_msg = " [APP] Line read failed"; break;
            case  -4: err_msg = " [APP] Line write failed"; break;
            case  -3: err_msg = " [APP] Line not requested"; break;
            case  -2: err_msg = " [APP] Chip not opened"; break;
            case  -1: err_msg = " [APP] Chip not found"; break;
            case   0: return;
            default: break;
        }

        std::cerr << "[ERRNUM] " << err_num << err_msg << "\n";

    }


private:

    struct ChipInfo {
        int32_t fd{-1};
        std::string path;
        std::string name;
        std::string label;
        uint32_t lines{0};

        void reset() {
            *this = ChipInfo{};
        }
    };


    struct LineThreads {
        std::mutex mtx;
        std::thread obj;

        std::atomic<bool> lock{false};
        std::atomic<bool> ready{false};
        std::atomic<bool> paused{false};
        std::atomic<uint8_t> timeout{0};
        std::atomic<bool> running{false};
        std::atomic<WorkerType> active_type{WorkerType::NoThread};

        void reset() {
            timeout.store(0, std::memory_order_relaxed);
            lock.store(false, std::memory_order_relaxed);
            ready.store(false, std::memory_order_relaxed);
            paused.store(false, std::memory_order_relaxed);
            running.store(false, std::memory_order_relaxed);
            active_type.store(WorkerType::NoThread, std::memory_order_relaxed);
        }
    };


    struct StaticLineData {
        struct gpiod_line_request* request{nullptr};
        uint32_t line_fd{0};
        bool is_output = false;
        PinConfig active_config{};
        std::string consumer{"gpiodWrap"};
        std::mutex mtx;
    };



    struct LineChange {
        uint8_t current  : 1;
        uint8_t received : 1;
    };


    struct DynamicLineData {
        uint32_t high_t{0};
        uint32_t low_t{0};
        uint32_t flags{0};
    };


    struct DynamicLineControl {
        std::mutex mtx;
        std::queue<DynamicLineData> queue;
    };


    struct UnpackedFlags {
        uint32_t raw{0};

        constexpr PinFlags::Worker       worker()       const { return static_cast<PinFlags::Worker>((raw >> 0) & 0x03u); }
        constexpr PinFlags::RunMode      runMode()      const { return static_cast<PinFlags::RunMode>((raw >> 2) & 0x01u); }
        constexpr PinFlags::UnitMode     unitMode()     const { return static_cast<PinFlags::UnitMode>((raw >> 3) & 0x01u); }
        constexpr PinFlags::InvertMode   invertMode()   const { return static_cast<PinFlags::InvertMode>((raw >> 4) & 0x01u); }
        constexpr PinFlags::UnitMode     idleUnit()     const { return static_cast<PinFlags::UnitMode>((raw >> 5) & 0x01u);}
        constexpr PinFlags::SpinMode     spinMode()     const { return static_cast<PinFlags::SpinMode>((raw >> 6) & 0x03u); }
        constexpr PinFlags::SpinLatency  spinLatency()  const { return static_cast<PinFlags::SpinLatency>((raw >> 8) & 0x03u); }
        constexpr PinFlags::SpinPriority spinPriority() const { return static_cast<PinFlags::SpinPriority>((raw >> 10) & 0x07u); }
        constexpr uint32_t               jitterOffset() const { return (raw >> 13) & 0x07u; }
        constexpr uint32_t               idleDuration() const { return (raw >> 16) & 0xFFFFu; }
    };


    struct LineFlags {
        std::atomic<uint32_t> flags_data{0};

        void applyPacket(const PinFlags& pkt) {
            if (pkt.mask == 0) return;
            uint32_t current = flags_data.load(std::memory_order_relaxed);
            while (!flags_data.compare_exchange_weak(current, (current & ~pkt.mask) | (pkt.values & pkt.mask),
                    std::memory_order_release, std::memory_order_relaxed)) {
            }
        }

        uint32_t get() const { return flags_data.load(std::memory_order_acquire); }
    };


    ChipInfo chip_info;

    gpiod_chip* chip{nullptr};
    std::atomic<bool> chip_closing{false};

    std::atomic<bool> watchdog_running{false};
    std::thread watchdog_thread;

    std::array<LineThreads, MaxLineEntries> line_threads;

    std::array<StaticLineData, MaxLineEntries> static_line_data; 

    std::array<LineChange, MaxLineEntries> line_change{};

    std::array<LineFlags, MaxLineEntries>   pulse_flags;
    std::array<DynamicLineControl, MaxLineEntries> pulse_data;
    std::array<std::atomic<uint32_t>, MaxLineEntries> pulse_last_high{};
    std::array<std::atomic<uint32_t>, MaxLineEntries> pulse_last_low{};

    std::array<LineFlags, MaxLineEntries>   pwm_flags;
    std::array<DynamicLineControl, MaxLineEntries> pwm_data;
    std::array<std::atomic<uint32_t>, MaxLineEntries> pwm_last_high{};
    std::array<std::atomic<uint32_t>, MaxLineEntries> pwm_last_low{};

    std::array<LineFlags, MaxLineEntries> irq_flags;

    std::array<std::atomic<uint32_t>, MaxLineEntries> pulse_cycles{};
    std::array<std::atomic<uint32_t>, MaxLineEntries> pwm_cycles{};
    std::array<std::atomic<uint32_t>, MaxLineEntries> irq_cycles{};



/******************************************************************************************

    CHIP INFO & HANDLING

******************************************************************************************/

    int readChipInfo() {

        if (!chip) return -1;

        struct gpiod_chip_info* info = gpiod_chip_get_info(chip);
        if (!info) return -1;

        chip_info.fd    = gpiod_chip_get_fd(chip);
        chip_info.label = gpiod_chip_info_get_label(info);
        chip_info.name  = gpiod_chip_info_get_name(info);
        chip_info.lines = static_cast<uint32_t>(gpiod_chip_info_get_num_lines(info));
        chip_info.path  = gpiod_chip_get_path(chip);
        gpiod_chip_info_free(info);

        return 0;
    }



    bool checkChip(int chip_num) {

        if (chip_num < 0) return false;

        std::error_code ec;
        std::filesystem::path chip_file = "/dev/gpiochip" + std::to_string(chip_num);

        return std::filesystem::exists(chip_file, ec);
    }



    std::string findChip() {
        constexpr const char* targets[] = {
            "pinctrl-rp1",      // Raspberry Pi 5 (40-Pin Header höchste Prio)
            "rp1-gpio",         // Raspberry Pi 5 (älterer Kernel)
            "pinctrl-bcm2711",  // Raspberry Pi 4 / CM4 / Pi 400
            "pinctrl-bcm2835"   // Raspberry Pi 1, 2, 3, Zero
        };

        std::string best_match;
        size_t best_prio = std::size(targets);

        for (const auto& entry : std::filesystem::directory_iterator("/dev")) {
            if (entry.is_symlink()) continue;

            auto name = entry.path().filename().string();
            if (name.rfind("gpiochip", 0) != 0) continue;

            struct gpiod_chip* chip = gpiod_chip_open(entry.path().c_str());
            if (!chip) continue;

            struct gpiod_chip_info* info = gpiod_chip_get_info(chip);
            if (info) {
                const char* label = gpiod_chip_info_get_label(info);
                if (label) {
                    for (size_t i = 0; i < best_prio; ++i) {
                        if (std::strstr(label, targets[i]) != nullptr) {
                            best_prio = i;
                            best_match = entry.path().string();
                            break;
                        }
                    }
                }
                gpiod_chip_info_free(info);
            }

            gpiod_chip_close(chip);

            if (best_prio == 0) break;
        }

        return best_match;
    }



/******************************************************************************************

   LINE REQUEST

******************************************************************************************/
    int lineRequest(uint8_t line, const PinConfig& config, PinValue initial_val = PinValue::LOW) {

        int8_t valid = validRequest(line);
        if (valid != 0) return valid;

        stopWorkerThreads(line);

        clearLineState(line, true);

        const char* consumer_name = (config.consumer && config.consumer[0] != '\0')
            ? config.consumer
            : "gpiodWrap";

        {
            std::scoped_lock lock(static_line_data[line].mtx);
            if (static_line_data[line].request != nullptr) {
                safeStateLine(static_line_data[line].request, line);
                gpiod_line_request_release(static_line_data[line].request);
                static_line_data[line].request = nullptr;
            }
            static_line_data[line].consumer = consumer_name;
        }

        gpiod_line_settings* settings = gpiod_line_settings_new();
        if (!settings) return -20;

        gpiod_line_config* lcfg = gpiod_line_config_new();
        if (!lcfg) {
            gpiod_line_settings_free(settings);
            return -20;
        }

        unsigned int offset = line;

        if (config.input != InputMode::AS_IS) {
            gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_INPUT);
            switch (config.input) {
                case InputMode::INPUT:
                case InputMode::BIAS_DISABLE:
                    gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_DISABLED);
                    break;
                case InputMode::PULLUP:
                    gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_PULL_UP);
                    break;
                case InputMode::PULLDOWN:
                    gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_PULL_DOWN);
                    break;
                default: break;
            }
        }
        else if (config.output != OutputMode::AS_IS) {
            gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
            switch (config.output) {
                case OutputMode::OUTPUT:
                case OutputMode::PUSH_PULL:
                    gpiod_line_settings_set_drive(settings, GPIOD_LINE_DRIVE_PUSH_PULL);
                    gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_DISABLED);
                    break;
                case OutputMode::OUTPUT_PULLUP:
                    gpiod_line_settings_set_drive(settings, GPIOD_LINE_DRIVE_PUSH_PULL);
                        gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_PULL_UP);
                    break;
                case OutputMode::OPEN_DRAIN:
                    gpiod_line_settings_set_drive(settings, GPIOD_LINE_DRIVE_OPEN_DRAIN);
                    break;
                case OutputMode::OPEN_SOURCE:
                    gpiod_line_settings_set_drive(settings, GPIOD_LINE_DRIVE_OPEN_SOURCE);
                    break;
                default: break;
            }
        }
        else {
            if (config.edge != PinEdge::EDGE_NONE || config.dir == PinDirection::INPUT) {
                gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_INPUT);
            }
            else if (config.dir == PinDirection::OUTPUT) {
                gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
                if (config.drive == PinDrive::OPEN_DRAIN)       gpiod_line_settings_set_drive(settings, GPIOD_LINE_DRIVE_OPEN_DRAIN);
                else if (config.drive == PinDrive::OPEN_SOURCE) gpiod_line_settings_set_drive(settings, GPIOD_LINE_DRIVE_OPEN_SOURCE);
                else                                            gpiod_line_settings_set_drive(settings, GPIOD_LINE_DRIVE_PUSH_PULL);
            }
            else {
                gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_AS_IS);
            }

            switch (config.bias) {
                case PinBias::AS_IS:    gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_AS_IS); break;
                case PinBias::DISABLE:  gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_DISABLED); break;
                case PinBias::PULLUP:   gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_PULL_UP); break;
                case PinBias::PULLDOWN: gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_PULL_DOWN); break;
                default: break;
            }
        }

        if (config.edge != PinEdge::EDGE_NONE) {
            switch (config.edge) {
                case PinEdge::RISING:  gpiod_line_settings_set_edge_detection(settings, GPIOD_LINE_EDGE_RISING); break;
                case PinEdge::FALLING: gpiod_line_settings_set_edge_detection(settings, GPIOD_LINE_EDGE_FALLING); break;
                case PinEdge::BOTH:    gpiod_line_settings_set_edge_detection(settings, GPIOD_LINE_EDGE_BOTH); break;
                default: break;
            }
        }

        gpiod_line_settings_set_active_low(settings, config.polarity == PinPolarity::ACTIVE_LOW);

        if (config.clock == EventClock::REALTIME)
            gpiod_line_settings_set_event_clock(settings, GPIOD_LINE_CLOCK_REALTIME);
        else if (config.clock == EventClock::HTE)
            gpiod_line_settings_set_event_clock(settings, GPIOD_LINE_CLOCK_HTE);
        else
            gpiod_line_settings_set_event_clock(settings, GPIOD_LINE_CLOCK_MONOTONIC);

        if (config.debounce > 0) {
            gpiod_line_settings_set_debounce_period_us(settings, static_cast<unsigned long>(config.debounce) * 1000UL);
        }

        const bool is_out = (gpiod_line_settings_get_direction(settings) == GPIOD_LINE_DIRECTION_OUTPUT);
        if (is_out) {
            gpiod_line_settings_set_output_value(
                settings,
                (initial_val == PinValue::HIGH) ? GPIOD_LINE_VALUE_ACTIVE : GPIOD_LINE_VALUE_INACTIVE
            );
        }

        gpiod_line_config_add_line_settings(lcfg, &offset, 1, settings);

        gpiod_request_config* rcfg = gpiod_request_config_new();
        if (!rcfg) {
            gpiod_line_config_free(lcfg);
            gpiod_line_settings_free(settings);
            return -21;
        }

        {
            std::scoped_lock lock(static_line_data[line].mtx);
            gpiod_request_config_set_consumer(rcfg, static_line_data[line].consumer.c_str());
        }

        gpiod_line_request* req = gpiod_chip_request_lines(chip, rcfg, lcfg);

        gpiod_line_config_free(lcfg);
        gpiod_line_settings_free(settings);
        gpiod_request_config_free(rcfg);

        if (!req) return -20;

        {
            std::scoped_lock lock(static_line_data[line].mtx);
            static_line_data[line].is_output              = is_out;
            static_line_data[line].active_config          = config;
            static_line_data[line].active_config.consumer = static_line_data[line].consumer.c_str();
            static_line_data[line].request                = req;
        }

        return 0;
    }

    int lineRequest(uint8_t line, const PinConfig& config) {

        int8_t valid = validRequest(line);
        if (valid != 0) return valid;

        stopWorkerThreads(line);

        {
            std::scoped_lock lock(static_line_data[line].mtx);
            if (static_line_data[line].request != nullptr) {
                gpiod_line_request_release(static_line_data[line].request);
                static_line_data[line].request = nullptr;
            }
        }

        gpiod_line_settings* settings = gpiod_line_settings_new();
        if (!settings) return -20;

        gpiod_line_config* lcfg = gpiod_line_config_new();
        if (!lcfg) {
            gpiod_line_settings_free(settings);
            return -20;
        }

        unsigned int offset = line;

        if (config.input != InputMode::AS_IS) {
            gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_INPUT);
            switch (config.input) {
                case InputMode::INPUT:
                case InputMode::BIAS_DISABLE:
                    gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_DISABLED);
                    break;
                case InputMode::PULLUP:
                    gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_PULL_UP);
                    break;
                case InputMode::PULLDOWN:
                    gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_PULL_DOWN);
                    break;
                default: break;
            }
        }
        else if (config.output != OutputMode::AS_IS) {
            gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
            switch (config.output) {
                case OutputMode::OUTPUT:
                case OutputMode::PUSH_PULL:
                    gpiod_line_settings_set_drive(settings, GPIOD_LINE_DRIVE_PUSH_PULL);
                    gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_DISABLED);
                    break;
                case OutputMode::OUTPUT_PULLUP:
                    gpiod_line_settings_set_drive(settings, GPIOD_LINE_DRIVE_PUSH_PULL);
                        gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_PULL_UP);
                    break;
                case OutputMode::OPEN_DRAIN:
                    gpiod_line_settings_set_drive(settings, GPIOD_LINE_DRIVE_OPEN_DRAIN);
                    break;
                case OutputMode::OPEN_SOURCE:
                    gpiod_line_settings_set_drive(settings, GPIOD_LINE_DRIVE_OPEN_SOURCE);
                    break;
                default: break;
            }
        }
        else {
            if (config.edge != PinEdge::EDGE_NONE || config.dir == PinDirection::INPUT) {
                gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_INPUT);
            }
            else if (config.dir == PinDirection::OUTPUT) {
                gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
                if (config.drive == PinDrive::OPEN_DRAIN)       gpiod_line_settings_set_drive(settings, GPIOD_LINE_DRIVE_OPEN_DRAIN);
                else if (config.drive == PinDrive::OPEN_SOURCE) gpiod_line_settings_set_drive(settings, GPIOD_LINE_DRIVE_OPEN_SOURCE);
                else                                            gpiod_line_settings_set_drive(settings, GPIOD_LINE_DRIVE_PUSH_PULL);
            }
            else {
                gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_AS_IS);
            }

            switch (config.bias) {
                case PinBias::AS_IS:    gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_AS_IS); break;
                case PinBias::DISABLE:  gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_DISABLED); break;
                case PinBias::PULLUP:   gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_PULL_UP); break;
                case PinBias::PULLDOWN: gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_PULL_DOWN); break;
                default: break;
            }
        }

        if (config.edge != PinEdge::EDGE_NONE) {
            switch (config.edge) {
                case PinEdge::RISING:  gpiod_line_settings_set_edge_detection(settings, GPIOD_LINE_EDGE_RISING); break;
                case PinEdge::FALLING: gpiod_line_settings_set_edge_detection(settings, GPIOD_LINE_EDGE_FALLING); break;
                case PinEdge::BOTH:    gpiod_line_settings_set_edge_detection(settings, GPIOD_LINE_EDGE_BOTH); break;
                default: break;
            }
        }

        gpiod_line_settings_set_active_low(settings, config.polarity == PinPolarity::ACTIVE_LOW);

        if (config.clock == EventClock::REALTIME)
            gpiod_line_settings_set_event_clock(settings, GPIOD_LINE_CLOCK_REALTIME);
        else if (config.clock == EventClock::HTE)
            gpiod_line_settings_set_event_clock(settings, GPIOD_LINE_CLOCK_HTE);
        else
            gpiod_line_settings_set_event_clock(settings, GPIOD_LINE_CLOCK_MONOTONIC);

        if (config.debounce > 0) {
            gpiod_line_settings_set_debounce_period_us(settings, static_cast<unsigned long>(config.debounce) * 1000UL);
        }

        gpiod_line_direction dir = gpiod_line_settings_get_direction(settings);
        static_line_data[line].is_output = (dir == GPIOD_LINE_DIRECTION_OUTPUT)? true:false;

        gpiod_line_config_add_line_settings(lcfg, &offset, 1, settings);

        gpiod_request_config* rcfg = gpiod_request_config_new();
        if (!rcfg) {
            gpiod_line_config_free(lcfg);
            gpiod_line_settings_free(settings);
            return -21;
        }

        gpiod_request_config_set_consumer(rcfg, config.consumer);
        gpiod_line_request* req = gpiod_chip_request_lines(chip, rcfg, lcfg);

        gpiod_line_config_free(lcfg);
        gpiod_line_settings_free(settings);
        gpiod_request_config_free(rcfg);

        if (!req) return -20;

        static_line_data[line].request = req;

        return 0;
    }



/******************************************************************************************

    GUARD CLAUSE

******************************************************************************************/

    int validRequest(int16_t line = -1) {

        if (chip_closing.load(std::memory_order_acquire)) return -2;
        if (!chip) return -1;
        if (line == -1) return 0;
        if (line < 0 || line >= MaxLineEntries) return -6;

        return 0;
    }



/******************************************************************************************

    JitterOffset

******************************************************************************************/

    static constexpr uint8_t resolveJitterOffset(uint8_t level) {

        switch (level) {
            case  0: return    0;
            case  1: return   20;
            case  2: return   40;
            case  3: return   60;
            case  4: return   80;
            case  5: return  100;
            case  6: return  120;
            case  7: return  140;
            default: return   0;
         }
    }



/******************************************************************************************

    Assignment of PinFlag to database

******************************************************************************************/

    int applyFlagAuto(uint8_t line, const PinFlags& flags) {
    
        const int8_t valid = validRequest(line);
        if (valid != 0) return valid;

       const WorkerType type = static_cast<WorkerType>(line_threads[line].active_type.load(std::memory_order_acquire));

       if (type == WorkerType::PulseThread) return pulsePin(line, flags);
       if (type == WorkerType::PwmThread)   return pwmPin(line, flags);

       if (type == WorkerType::InterruptThread) {
            irq_flags[line].applyPacket(flags);

            UnpackedFlags current{irq_flags[line].get()};
            if (current.worker() == PinFlags::STOP) {
                stopWorkerThreads(line);
            }
        }
        /* optional
        pulse_flags[line].applyPacket(flags);
        pwm_flags[line].applyPacket(flags);
        irq_flags[line].applyPacket(flags);
        */
        return 0;
    }



/******************************************************************************************

    QUEUE DEBUG

******************************************************************************************/

    void getPinFlags(UnpackedFlags flags) {

        std::string_view worker;
        switch (flags.worker()) {
            case PinFlags::STOP:  worker = "STOP";  break;
            case PinFlags::PAUSE: worker = "PAUSE"; break;
            default:              worker = "RUN";   break;
        }

        std::string_view priority;
        switch (flags.spinPriority()) {
            case PinFlags::LOW:    priority = "LOW";    break;
            case PinFlags::MEDIUM: priority = "MEDIUM"; break;
            case PinFlags::HIGH:   priority = "HIGH";   break;
            case PinFlags::MAX:    priority = "MAX";    break;
            default:               priority = "NONE";   break;
        }

        std::string_view latency;
        switch (flags.spinLatency()) {
            case PinFlags::INSANE:   latency = "INSANE";   break;
            case PinFlags::REALTIME: latency = "REALTIME"; break;
            default:                 latency = "BALANCED"; break;
        }

        std::string_view spin;
        switch (flags.spinMode()) {
            case PinFlags::YIELD: spin = "YIELD"; break;
            case PinFlags::NOP:   spin = "NOP";   break;
            case PinFlags::BUSY:  spin = "BUSY";  break;
            default:              spin = "OFF";   break;
        }

        std::cout << "[PinFlags]:"
                  << "\n   Worker:       " << worker
                  << "\n   RunMode:      " << (flags.runMode()    == PinFlags::SEQUENCE   ? "SEQUENCE"    : "LOOP")
                  << "\n   Timestamp:    " << (flags.unitMode()   == PinFlags::MICROS? "MICROS"      : "MILLIS")
                  << "\n   Invert:       " << (flags.invertMode() == PinFlags::INVERT     ? "INVERT"      : "DIRECT")
                  << "\n   IdleUnit:     " << (flags.idleUnit()   == PinFlags::MICROS  ? "IDLE_MICROS" : "IDLE_MILLIS")
                  << "\n   SpinMode:     " << spin
                  << "\n   Latency:      " << latency
                  << "\n   Priority:     " << priority
                  << "\n   JitterOffset: " << flags.jitterOffset()
                  << "\n   IdleDuration: " << flags.idleDuration()
                  << "\n" << std::flush;
    }

    void getPinFlags(uint32_t raw_flags) {
        getPinFlags(UnpackedFlags{raw_flags});
    }



/******************************************************************************************

    THREAD MANAGEMENT & WORKERS

******************************************************************************************/

    /******************************************************************************************

        THREAD START

    ******************************************************************************************/

    int startThreadWorker(uint8_t line, WorkerType type, PinEvent cfg) {

        try {

            if (!line_threads[line].lock.load(std::memory_order_relaxed)) {
                bool expected = false;

                if (line_threads[line].lock.compare_exchange_strong(expected, true, std::memory_order_acquire, std::memory_order_relaxed)) {

                    {
                        std::scoped_lock lock(line_threads[line].mtx);
                        if (line_threads[line].obj.joinable()) {
                            line_threads[line].obj.join();
                        }

                        line_threads[line].running.store(true, std::memory_order_relaxed);
                        line_threads[line].active_type.store(type, std::memory_order_release);
                    }

                    std::thread local_thread([this, line, type, cfg = std::move(cfg)]() mutable {

                        char name[16];
                        std::snprintf(name, sizeof(name), "%s_%u",
                                      (type == WorkerType::InterruptThread) ? "irqPin" :
                                      (type == WorkerType::PulseThread)     ? "pulsePin" : "pwmPin", line);
                        pthread_setname_np(pthread_self(), name);

                        if (type == WorkerType::InterruptThread) this->interruptWorker(line, std::move(cfg));
                        else this->dynamicWorker(line, type);

                    });

                    {
                        std::scoped_lock lock(line_threads[line].mtx);
                        line_threads[line].obj = std::move(local_thread);
                    }

                    while (!line_threads[line].ready.load(std::memory_order_relaxed)) {
                        if (line_threads[line].timeout.load(std::memory_order_relaxed) >= 200) {
                            line_threads[line].running.store(false, std::memory_order_relaxed);
                            std::scoped_lock lock(line_threads[line].mtx);
                            line_threads[line].reset();
                            return -9;
                       }
                        std::this_thread::sleep_for(std::chrono::milliseconds(20));
                        line_threads[line].timeout++;
                    }
                }
            }
        }
        catch (const std::system_error& e) {
            std::scoped_lock lock(line_threads[line].mtx);
            line_threads[line].reset();
            return e.code().value();
        }

        return 0;
    }


    int startThreadWorker(uint8_t line, WorkerType type) {
        return startThreadWorker(line, type, PinEvent{});
    }



    /******************************************************************************************

        THREAD STOP multiple / single 

    ******************************************************************************************/

    void stopWorkerThreads(int8_t line = -1) {

        const uint8_t count = (line == -1) ? MaxLineEntries : 1;

        for (uint8_t i = 0; i < count; ++i) {
            const uint8_t idx = (line == -1) ? i : static_cast<uint8_t>(line);
            std::scoped_lock lock(line_threads[idx].mtx);
            line_threads[idx].running.store(false, std::memory_order_relaxed);
        }

        for (uint8_t i = 0; i < count; ++i) {
            const uint8_t idx = (line == -1) ? i : static_cast<uint8_t>(line);
            std::thread to_join;

            {
                std::scoped_lock lock(line_threads[idx].mtx);
                to_join = std::move(line_threads[idx].obj);
            }

            if (to_join.joinable()) {
                if (to_join.get_id() != std::this_thread::get_id()) to_join.join();
                else to_join.detach();
            }

            line_threads[idx].reset();

            pulse_cycles[idx].store(0, std::memory_order_relaxed);
            pwm_cycles[idx].store(0, std::memory_order_relaxed);
            irq_cycles[idx].store(0, std::memory_order_relaxed);

           // pulse_flags[idx].reset();
           // pwm_flags[idx].reset();
           // irq_flags[idx].reset();

            {
                std::scoped_lock lock(pulse_data[idx].mtx);
                std::queue<DynamicLineData> empty;
                std::swap(pulse_data[idx].queue, empty);
            }
            {
                std::scoped_lock lock(pwm_data[idx].mtx);
                std::queue<DynamicLineData> empty;
                std::swap(pwm_data[idx].queue, empty);
            }
        }
    }



    /******************************************************************************************

        

    ******************************************************************************************/

    int setWorkerData(uint8_t line, WorkerType type, const PinFlags& flags) {

        LineFlags&             target_flags = (type == WorkerType::PulseThread) ? pulse_flags[line]     : pwm_flags[line];
        DynamicLineControl&    target_data  = (type == WorkerType::PulseThread) ? pulse_data[line]      : pwm_data[line];
        std::atomic<uint32_t>& last_high    = (type == WorkerType::PulseThread) ? pulse_last_high[line] : pwm_last_high[line];
        std::atomic<uint32_t>& last_low     = (type == WorkerType::PulseThread) ? pulse_last_low[line]  : pwm_last_low[line];

        target_flags.applyPacket(flags);
        uint32_t current_flags = target_flags.get();

        if (!line_threads[line].lock.load(std::memory_order_relaxed)) {
            const int8_t result = startThreadWorker(line, type);
            if (result != 0) return result;
        }

        if (flags.mask != 0) {
            std::scoped_lock lock(target_data.mtx);
            target_data.queue.push({
                last_high.load(std::memory_order_relaxed),
                last_low.load(std::memory_order_relaxed),
                current_flags
            });
        }

        return 0;
    }



/******************************************************************************************

    interruptPin WORKER

******************************************************************************************/
    void interruptWorker(uint8_t line, PinEvent event_settings) {

        gpiod_line_request* req = nullptr;
        {
            std::scoped_lock lock(static_line_data[line].mtx);
            req = static_line_data[line].request;
        }

        if (!req) {
            line_threads[line].reset();
            return;
        }

        gpiod_edge_event_buffer* buffer = gpiod_edge_event_buffer_new(event_settings.buffer_size);
        if (!buffer) {
            line_threads[line].reset();
            return;
        }

        auto drainEvents = [&]() {
            while (gpiod_line_request_wait_edge_events(req, 0) > 0) {
                if (gpiod_line_request_read_edge_events(req, buffer, event_settings.buffer_size) <= 0) break;
            }
        };

        uint64_t divisor = 1ULL;
        if (event_settings.timestamp_unit == TimeUnit::MICROS)      divisor = 1000ULL;
        else if (event_settings.timestamp_unit == TimeUnit::MILLIS) divisor = 1000000ULL;

        drainEvents();

        UnpackedFlags flags{irq_flags[line].get()};
        uint8_t last_prio = 255;
        bool was_paused = false;

        line_threads[line].ready.store(true, std::memory_order_relaxed);

        while (line_threads[line].running.load(std::memory_order_relaxed)) {

            flags.raw = irq_flags[line].get();

            if (flags.spinPriority() != last_prio) {
                last_prio = flags.spinPriority();
                setThreadPriority(line, static_cast<PinFlags::SpinPriority>(last_prio));
            }

            if (flags.worker() == PinFlags::STOP) break;

            if (flags.worker() == PinFlags::PAUSE) {
                uint32_t idle = flags.idleDuration();
                if (idle > 0) {
                    if (flags.idleUnit() == PinFlags::MICROS)
                        std::this_thread::sleep_for(std::chrono::microseconds(idle));
                    else
                        std::this_thread::sleep_for(std::chrono::milliseconds(idle));

                    drainEvents();
                    was_paused = false;

                    irq_flags[line].applyPacket(PinFlags().setWorker(PinFlags::RUN));
                    flags.raw = irq_flags[line].get();
                }
                else {
                    was_paused = true;
                    std::this_thread::sleep_for(std::chrono::milliseconds(20));
                    continue;
                }
            }
            else if (was_paused) {
                drainEvents();
                was_paused = false;
            }

            const int waitRes = gpiod_line_request_wait_edge_events(req, static_cast<int64_t>(event_settings.timeout_ns));
            if (waitRes < 0) {
                if (errno == EINTR) continue;
                break;
            }
            if (waitRes == 0) continue;

            const int eventCount = gpiod_line_request_read_edge_events(req, buffer, event_settings.buffer_size);
            if (eventCount < 0) break;

            for (int i = 0; i < eventCount; ++i) {
                if (!line_threads[line].running.load(std::memory_order_relaxed)) break;

                gpiod_edge_event* event = gpiod_edge_event_buffer_get_event(buffer, i);
                if (!event) continue;

                const auto eventType = gpiod_edge_event_get_event_type(event);
                const uint64_t timestamp = gpiod_edge_event_get_timestamp_ns(event) / divisor;

                if (eventType == GPIOD_EDGE_EVENT_RISING_EDGE) {
                    event_settings.callback(line, PinEdgeLevel::IS_RISING, timestamp);
                }
                else if (eventType == GPIOD_EDGE_EVENT_FALLING_EDGE) {
                    event_settings.callback(line, PinEdgeLevel::IS_FALLING, timestamp);
                }

                uint32_t rem = irq_cycles[line].load(std::memory_order_relaxed);
                if (rem > 0) {
                    if (irq_cycles[line].fetch_sub(1, std::memory_order_acq_rel) == 1) {
                        line_threads[line].running.store(false, std::memory_order_relaxed);
                        break;
                    }
                }

                if (flags.runMode() == PinFlags::SEQUENCE) {
                    line_threads[line].running.store(false, std::memory_order_relaxed);
                    break;
                }
            }
        }

        drainEvents();
        gpiod_edge_event_buffer_free(buffer);
        line_threads[line].reset();
    }

    void interruptWorker(uint8_t line, PinEvent event_settings) {

        gpiod_line_request* req = nullptr;
        {
            std::scoped_lock lock(static_line_data[line].mtx);
            req = static_line_data[line].request;
        }

        if (!req) {
            line_threads[line].reset();
            return;
        }

        gpiod_edge_event_buffer* buffer = gpiod_edge_event_buffer_new(event_settings.buffer_size);
        if (!buffer) {
            line_threads[line].reset();
            return;
        }

        uint64_t divisor = 1ULL;
        if (event_settings.timestamp_unit == TimeUnit::MICROS)      divisor = 1000ULL;
        else if (event_settings.timestamp_unit == TimeUnit::MILLIS) divisor = 1000000ULL;

        while (gpiod_line_request_wait_edge_events(req, 0) > 0) {
            if (gpiod_line_request_read_edge_events(req, buffer, event_settings.buffer_size) <= 0) break;
        }

        UnpackedFlags flags{irq_flags[line].get()};
        uint8_t last_prio = 255;

        line_threads[line].ready.store(true, std::memory_order_relaxed);

        while (line_threads[line].running.load(std::memory_order_relaxed)) {

            flags.raw = irq_flags[line].get();

            if (flags.spinPriority() != last_prio) {
                last_prio = flags.spinPriority();
                setThreadPriority(line, static_cast<PinFlags::SpinPriority>(last_prio));
            }

            if (flags.worker() == PinFlags::STOP) break;

            if (flags.worker() == PinFlags::PAUSE) {
                uint32_t idle = flags.idleDuration();
                if (idle > 0) {
                    if (flags.idleUnit() == PinFlags::MICROS)
                        std::this_thread::sleep_for(std::chrono::microseconds(idle));
                    else
                        std::this_thread::sleep_for(std::chrono::milliseconds(idle));

                    while (gpiod_line_request_wait_edge_events(req, 0) > 0) {
                        if (gpiod_line_request_read_edge_events(req, buffer, event_settings.buffer_size) <= 0) break;
                    }

                    irq_flags[line].applyPacket(PinFlags().setWorker(PinFlags::RUN));
                    flags.raw = irq_flags[line].get();
                }
                else {
                    std::this_thread::sleep_for(std::chrono::milliseconds(20));
                    continue;
                }
            }

            const int waitRes = gpiod_line_request_wait_edge_events(req, static_cast<int64_t>(event_settings.timeout_ns));
            if (waitRes < 0) {
                if (errno == EINTR) continue;
                break;
            }
            if (waitRes == 0) continue;

            const int eventCount = gpiod_line_request_read_edge_events(req, buffer, event_settings.buffer_size);
            if (eventCount < 0) break;

            for (int i = 0; i < eventCount; ++i) {
                if (!line_threads[line].running.load(std::memory_order_relaxed)) break;

                gpiod_edge_event* event = gpiod_edge_event_buffer_get_event(buffer, i);
                if (!event) continue;

                const auto eventType = gpiod_edge_event_get_event_type(event);
                const uint64_t timestamp = gpiod_edge_event_get_timestamp_ns(event) / divisor;

                if (eventType == GPIOD_EDGE_EVENT_RISING_EDGE) {
                    event_settings.callback(line, PinEdgeLevel::IS_RISING, timestamp);
                }
                else if (eventType == GPIOD_EDGE_EVENT_FALLING_EDGE) {
                    event_settings.callback(line, PinEdgeLevel::IS_FALLING, timestamp);
                }

                uint32_t rem = irq_cycles[line].load(std::memory_order_relaxed);
                if (rem > 0) {
                    if (irq_cycles[line].fetch_sub(1, std::memory_order_acq_rel) == 1) {
                        line_threads[line].running.store(false, std::memory_order_relaxed);
                        break;
                    }
                }

                if (flags.runMode() == PinFlags::SEQUENCE) {
                    line_threads[line].running.store(false, std::memory_order_relaxed);
                    break;
                }
            }
        }

        gpiod_edge_event_buffer_free(buffer);
        line_threads[line].reset();
    }


/******************************************************************************************

    pulsePin & pwmPin WORKERS

******************************************************************************************/

    void dynamicWorker(uint8_t line, WorkerType type) {

        DynamicLineData data;

        DynamicLineControl& line_data = (type == WorkerType::PulseThread) ? pulse_data[line] : pwm_data[line];
        LineFlags& line_flags = (type == WorkerType::PulseThread) ? pulse_flags[line] : pwm_flags[line];

        UnpackedFlags flags{line_flags.get()};
        bool has_data = false;
        uint8_t last_prio = 255;

        line_threads[line].ready.store(true, std::memory_order_relaxed);

        while (line_threads[line].running.load(std::memory_order_relaxed)) {

            {
                std::scoped_lock lock(line_data.mtx);
                if (!line_data.queue.empty()) {
                    data = line_data.queue.front();
                    line_data.queue.pop();
                    flags.raw = data.flags;
                    has_data = true;
                }
            }

            if (flags.spinPriority() != last_prio) {
                last_prio = flags.spinPriority();
                setThreadPriority(line, static_cast<PinFlags::SpinPriority>(last_prio));
            }

            if (flags.worker() == PinFlags::STOP) {
                line_flags.applyPacket(PinFlags().setWorker(PinFlags::RUN));
                line_threads[line].running.store(false, std::memory_order_relaxed);
                break;
            }

            if (flags.worker() == PinFlags::PAUSE) {

                setPin(line, (flags.invertMode() == PinFlags::INVERT) ? PinValue::HIGH : PinValue::LOW);

                uint32_t idle = flags.idleDuration();

                if (idle > 0) {
                    if (flags.idleUnit() == PinFlags::MICROS) std::this_thread::sleep_for(std::chrono::microseconds(idle));
                    else std::this_thread::sleep_for(std::chrono::milliseconds(idle));

                    line_flags.applyPacket(PinFlags().setWorker(PinFlags::RUN));
                    flags.raw  = line_flags.get();
                    data.flags = flags.raw;
                }
                else {
                    std::this_thread::sleep_for(std::chrono::milliseconds(20));
                    continue;
                }
            }

            if (!has_data) {
                setPin(line, (flags.invertMode() == PinFlags::INVERT) ? PinValue::HIGH : PinValue::LOW);
                std::this_thread::sleep_for(std::chrono::milliseconds(40));
                continue;
            }

            uint8_t offset = (flags.spinMode() == PinFlags::OFF) ? resolveJitterOffset(flags.jitterOffset()) : 0;

            if (data.high_t > 0) {
                uint32_t high_t = (data.high_t > offset) ? (data.high_t - offset) : data.high_t;

                setPin(line, (flags.invertMode() == PinFlags::INVERT) ? PinValue::LOW : PinValue::HIGH);

                if (flags.unitMode() == PinFlags::MICROS) {
                    if (flags.spinMode() != PinFlags::OFF) spinHybrid(high_t, flags);
                    else std::this_thread::sleep_for(std::chrono::microseconds(high_t));
                }
                else {
                    std::this_thread::sleep_for(std::chrono::milliseconds(data.high_t));
                }
            }

            if (!line_threads[line].running.load(std::memory_order_relaxed)) break;

            if (data.low_t > 0) {
                uint32_t low_t = (data.low_t > offset) ? (data.low_t - offset) : data.low_t;

                setPin(line, (flags.invertMode() == PinFlags::INVERT) ? PinValue::HIGH : PinValue::LOW);

                if (flags.unitMode() == PinFlags::MICROS) {
                    if (flags.spinMode() != PinFlags::OFF) spinHybrid(low_t, flags);
                    else std::this_thread::sleep_for(std::chrono::microseconds(low_t));
                }
                else {
                    std::this_thread::sleep_for(std::chrono::milliseconds(data.low_t));
                }
            }

            has_data = (flags.runMode() == PinFlags::LOOP);

            std::atomic<uint32_t>& cycles = (type == WorkerType::PulseThread) ? pulse_cycles[line] : pwm_cycles[line];
            uint32_t rem = cycles.load(std::memory_order_relaxed);
            if (rem > 0) {
               if (cycles.fetch_sub(1, std::memory_order_acq_rel) == 1) break;
            }

        }

        setPin(line, (flags.invertMode() == PinFlags::INVERT) ? PinValue::HIGH : PinValue::LOW);

        line_threads[line].reset();
    }


/******************************************************************************************

   RESET ALL DATA

******************************************************************************************/

    void clearLineState(uint8_t line, bool full_reset = false) {

        {
            std::scoped_lock lock(pulse_data[line].mtx);
            while (!pulse_data[line].queue.empty()) pulse_data[line].queue.pop();
        }

        {
            std::scoped_lock lock(pwm_data[line].mtx);
            while (!pwm_data[line].queue.empty()) pwm_data[line].queue.pop();
        }

        pulse_last_high[line].store(0, std::memory_order_relaxed);
        pulse_last_low[line].store(0, std::memory_order_relaxed);

        pwm_last_high[line].store(0, std::memory_order_relaxed);
        pwm_last_low[line].store(0, std::memory_order_relaxed);

        pulse_cycles[line].store(0, std::memory_order_relaxed);
        pwm_cycles[line].store(0, std::memory_order_relaxed);
        irq_cycles[line].store(0, std::memory_order_relaxed);

        pulse_flags[line].flags_data.store(0, std::memory_order_relaxed);
        pwm_flags[line].flags_data.store(0, std::memory_order_relaxed);
        irq_flags[line].flags_data.store(0, std::memory_order_relaxed);
        line_change[line] = {};

        if (full_reset) {
            line_debounce[line] = {};
        }
        else {
            line_debounce[line].timestamp   = 0;
            line_debounce[line].last_type   = 0;
            line_debounce[line].last_val    = 0;
            line_debounce[line].line_locked = 0;
        }
    }



/******************************************************************************************

   SAFE-BY-DEFAULT 

   @brief Put lines into a high-resistance state

******************************************************************************************/

    int safeStateLine(gpiod_line_request* request, uint8_t line) {

        gpiod_line_settings* settings = gpiod_line_settings_new();
        if (!settings) return -22;

        gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_INPUT);

        gpiod_line_config* config = gpiod_line_config_new();
        if (!config) {
            gpiod_line_settings_free(settings);
            return -21;
        }

        unsigned int offset = line;
        int ret = gpiod_line_config_add_line_settings(config, &offset, 1, settings);
        if (ret == 0) ret = gpiod_line_request_reconfigure_lines(request, config);

        gpiod_line_config_free(config);
        gpiod_line_settings_free(settings);

        return 0;
    }



/******************************************************************************************

   THREAD REALTIME PRIORITY

******************************************************************************************/

    int setThreadPriority(uint8_t line, PinFlags::SpinPriority prio) {

        sched_param param{};
        int policy = SCHED_OTHER;

        switch (prio) {
            case PinFlags::NONE:   policy = SCHED_OTHER; param.sched_priority =  0; break;
            case PinFlags::LOW:    policy = SCHED_FIFO;  param.sched_priority = 10; break;
            case PinFlags::MEDIUM: policy = SCHED_FIFO;  param.sched_priority = 50; break;
            case PinFlags::HIGH:   policy = SCHED_FIFO;  param.sched_priority = 80; break;
            case PinFlags::MAX:    policy = SCHED_FIFO;  param.sched_priority = 99; break;
            default:               return -12;
        }

        int result = pthread_setschedparam(pthread_self(), policy, &param);
        if (result != 0) {
            std::cerr << "[gpiodWrap] Warning (line " << static_cast<int>(line)
                      << "): Could not set realtime priority (error " << result
                      << "). Root/sudo privileges required.\n";
        }

        return 0;
    }



/******************************************************************************************

   SPINNING

******************************************************************************************/

    void spinHybrid(uint32_t us, UnpackedFlags flags) {

            const auto end = std::chrono::steady_clock::now() + std::chrono::microseconds(us);

        uint32_t wakeup_latency = 100;

        switch (flags.spinLatency()) {
            case PinFlags::BALANCED: wakeup_latency = 100; break;
            case PinFlags::INSANE:   wakeup_latency = 200; break;
            case PinFlags::REALTIME: wakeup_latency = 25;  break;
            default:                    wakeup_latency = 100; break;
        }

        if (us > (wakeup_latency + 50)) {
            std::this_thread::sleep_until(end - std::chrono::microseconds(wakeup_latency));
        }

        while (std::chrono::steady_clock::now() < end) {
            switch (flags.spinMode()) {
                case PinFlags::YIELD: std::this_thread::yield(); break;
                case PinFlags::NOP: asm volatile("nop" ::: "memory"); break;
                case PinFlags::BUSY: asm volatile("" ::: "memory"); break;
                default: break;
            }
        }
    }



/******************************************************************************************

   SIGNAL-HANDLING

******************************************************************************************/

    static_assert(std::atomic<uint32_t>::is_always_lock_free, "Error: std::atomic<uint32_t> is not lock-free on this platform!");

    struct sigaction oldSigInt_{};
    struct sigaction oldSigTerm_{};

    static inline std::atomic<uint32_t> shutdown_requested_ {0};
    static inline std::atomic<uint32_t> caught_signal_{0};

    static void signalHandler(int signum) {
        caught_signal_.store(static_cast<std::uint32_t>(signum), std::memory_order_relaxed);   
        shutdown_requested_.store(1, std::memory_order_relaxed);
    }



/******************************************************************************************

   WATCHDOG

******************************************************************************************/

    void watchdog() {

        if (watchdog_running.exchange(true)) return;

        if constexpr (EnableSignalHandling) {
            struct sigaction sa {};
            sa.sa_handler = &gpiodWrap::signalHandler;
            sigemptyset(&sa.sa_mask);
            sa.sa_flags = 0;

            ::sigaction(SIGINT, &sa, &oldSigInt_);
            ::sigaction(SIGTERM, &sa, &oldSigTerm_);
        }

        watchdog_thread = std::thread([this]() {

        pthread_setname_np(pthread_self(), "watchdog");

            while (watchdog_running.load(std::memory_order_relaxed) && !shutdown_requested_.load(std::memory_order_relaxed)) {       
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }

            if constexpr (EnableSignalHandling) {

                if (shutdown_requested_.load(std::memory_order_relaxed)) {

                    closeChip();

                    uint32_t sig = caught_signal_.load(std::memory_order_relaxed);
                    if (sig != 0) {
                        ::sigaction(SIGINT, &oldSigInt_, nullptr);
                        ::sigaction(SIGTERM, &oldSigTerm_, nullptr);

                        struct sigaction sa_dfl{};
                        sa_dfl.sa_handler = SIG_DFL;
                        ::sigemptyset(&sa_dfl.sa_mask);
                        ::sigaction(sig, &sa_dfl, nullptr);
                        ::raise(sig);
                    }
                }
            }
        });
    }

};



/**
 * @brief Convenience namespace providing short aliases for common constants and flags.
 *
 * Exposes frequently used enums (e.g., HIGH, LOW, INPUT, OUTPUT, RISING) without
 * requiring the `gpiodWrap::` class prefix.
 *
 * @note Using `using namespace gpiodwrap;` in the global scope is not recommended
 *       to avoid name collisions with common macros or constants (such as HIGH/LOW/INPUT/OUTPUT).
 *       Prefer placing it inside a local function scope (e.g., inside `main()`).
 */
namespace gpiodwrap {

    using PinConfig  = gpiodWrap::PinConfig;
    using PinFlags   = gpiodWrap::PinFlags;
    using WorkerType = gpiodWrap::WorkerType;

    constexpr auto ERROR           = gpiodWrap::PinValue::ERROR;
    constexpr auto HIGH            = gpiodWrap::PinValue::HIGH;
    constexpr auto LOW             = gpiodWrap::PinValue::LOW;

    constexpr auto AS_IS           = gpiodWrap::InputMode::AS_IS;
    constexpr auto INPUT           = gpiodWrap::InputMode::INPUT;
    constexpr auto PULLUP          = gpiodWrap::InputMode::PULLUP;
    constexpr auto PULLDOWN        = gpiodWrap::InputMode::PULLDOWN;
    constexpr auto BIAS_DISABLE    = gpiodWrap::InputMode::BIAS_DISABLE;

    constexpr auto OUTPUT          = gpiodWrap::OutputMode::OUTPUT;
    constexpr auto PUSH_PULL       = gpiodWrap::OutputMode::PUSH_PULL;
    constexpr auto OUTPUT_PULLUP   = gpiodWrap::OutputMode::OUTPUT_PULLUP;
    constexpr auto OPEN_DRAIN      = gpiodWrap::OutputMode::OPEN_DRAIN;
    constexpr auto OPEN_SOURCE     = gpiodWrap::OutputMode::OPEN_SOURCE;

    constexpr auto RISING          = gpiodWrap::PinEdge::RISING;
    constexpr auto FALLING         = gpiodWrap::PinEdge::FALLING;
    constexpr auto BOTH            = gpiodWrap::PinEdge::BOTH;

    constexpr auto ACTIVE_LOW      = gpiodWrap::PinPolarity::ACTIVE_LOW;
    constexpr auto ACTIVE_HIGH     = gpiodWrap::PinPolarity::ACTIVE_HIGH;

    constexpr auto IS_INACTIVE     = gpiodWrap::PinLevel::IS_INACTIVE;
    constexpr auto IS_ACTIVE       = gpiodWrap::PinLevel::IS_ACTIVE;

    constexpr auto NO_EVENTS       = gpiodWrap::PinEdgeLevel::NO_EVENTS;
    constexpr auto IS_RISING       = gpiodWrap::PinEdgeLevel::IS_RISING;
    constexpr auto IS_FALLING      = gpiodWrap::PinEdgeLevel::IS_FALLING;

    constexpr auto NoThread        = gpiodWrap::WorkerType::NoThread;
    constexpr auto AutoThread      = gpiodWrap::WorkerType::AutoThread;
    constexpr auto PulseThread     = gpiodWrap::WorkerType::PulseThread;
    constexpr auto PwmThread       = gpiodWrap::WorkerType::PwmThread;
    constexpr auto InterruptThread = gpiodWrap::WorkerType::InterruptThread;

    constexpr auto NANOS           = gpiodWrap::TimeUnit::NANOS;
    constexpr auto MICROS          = gpiodWrap::TimeUnit::MICROS;
    constexpr auto MILLIS          = gpiodWrap::TimeUnit::MILLIS;

    constexpr auto MONOTONIC       = gpiodWrap::EventClock::MONOTONIC;
    constexpr auto REALTIME        = gpiodWrap::EventClock::REALTIME;
    constexpr auto HTE             = gpiodWrap::EventClock::HTE;

    constexpr auto OFFSET_NONE     = gpiodWrap::PinFlags::OFFSET_NONE;
    constexpr auto OFFSET_20       = gpiodWrap::PinFlags::OFFSET_20;
    constexpr auto OFFSET_40       = gpiodWrap::PinFlags::OFFSET_40;
    constexpr auto OFFSET_60       = gpiodWrap::PinFlags::OFFSET_60;   //  Pi4 & 5, CM4 & 5, Pi400 & 500
    constexpr auto OFFSET_80       = gpiodWrap::PinFlags::OFFSET_80;   //  Pi3, CM3
    constexpr auto OFFSET_100      = gpiodWrap::PinFlags::OFFSET_100;  //  Pi2, CM2, ZERO2
    constexpr auto OFFSET_120      = gpiodWrap::PinFlags::OFFSET_120;  //  Pi1, CM1, ZERO1
    constexpr auto OFFSET_140      = gpiodWrap::PinFlags::OFFSET_140;

} //namespace gpiodwrap
