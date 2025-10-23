#pragma once

#include <chrono>
#include <memory>
// #include "Crisp/Backbone/BackboneManager.hpp"
#include "Crisp/Common/Logging.hpp"
#include <atomic>
#include "Time.pb.h"

using namespace std::chrono;
using namespace vrsim::msgs;
/**
 * @struct Timer
 * @brief Hybrid timing utility that switches between system and simulation time.
 *
 * The `Timer` class provides an interface to get the current timestamp. 
 * When a physics engine is running it uses the simulation time, otherwise it used the system time. 
 * This allows other components to use consistent time functions regardless of whether
 * a simulation is running or not.
 *
 */
struct Timer {

    /**
     * @internal
     */
    Timer() {
        start_time = steady_clock::now();
    }

    /**
     * @brief Updates the current simulation time from a physics engine message.
     *
     * This method is typically called when receiving a `Time` message from
     * the physics engine. If this is the first time update, it also records
     * the starting simulation time.
     *
     * @param t Simulation timestamp in microseconds.
     */
    static void SetTime(uint64_t t) {
        std::shared_ptr<Timer> instance = Timer::Get();
        instance->lastSimTime = t;
        if (instance->startSimTime == 0) {
            instance->startSimTime = instance->lastSimTime;
        }
    }

    /**
     * @brief Get the singleton instance of the Timer.
     *
     * @return Shared pointer to the static Timer instance.
     *
     * The timer is shared across all components
     */
    static const std::shared_ptr<Timer> Get() {
        static std::shared_ptr<Timer> instance = std::make_shared<Timer>();
        return instance;
    }

    /**
     * @brief Get the current time in microseconds.
     *
     * - If a physics engine is connected, returns the
     *   latest simulation time from the `Time` endpoint.
     * - Otherwise, returns the current system time in microseconds since epoch.
     *
     * @return Current time in microseconds.
     *
     * @see dtime(), SetTime()
     */
    static uint64_t time() {
        auto t = Timer::Get();
        if (t->connected) {
            return t->lastSimTime;
        } else {
            auto now = std::chrono::steady_clock::now();
            return duration_cast<microseconds>(
                time_point_cast<microseconds>(now).time_since_epoch()
            ).count();
        }
    }

    /**
     * @brief Get the elapsed time (delta) in microseconds.
     *
     * - If a physics engine is connected, returns the time difference between
     * - Otherwise, returns the elapsed system time since the timer was created or reset.
     *
     * @return Elapsed time (Δt) in microseconds.
     *
     * @see time(), reset(), setStart()
     */
    static uint64_t dtime() {
        auto t = Timer::Get();
        if (t->connected) {
            return t->lastSimTime - t->startSimTime;
        } else {
            auto now = steady_clock::now();
            return duration_cast<microseconds>(now - t->start_time).count();
        }
    }

    /**
     * @brief Resets the timer reference points.
     *
     * Logs a reset event and resets both the simulation and system time origins:
     * - Simulation start time = last simulation time.
     * - System start time = current system time.
     *
     * @see Log::info(), setStart()
     */
    static void reset() {
        Log::info("Timer", "resetting");
        auto t = Timer::Get();
        t->startSimTime = t->lastSimTime;
        t->start_time = steady_clock::now();
    }

    /**
     * @brief Sets the starting simulation time manually.
     *
     * Used to synchronize the internal timer to a known simulation start time.
     *
     * @param start Simulation start timestamp in microseconds.
     */
    static void setStart(uint64_t start) {
        auto t = Timer::Get();
        t->startSimTime = start;
    }

    /** @internal
     * @brief Indicates whether the timer is synchronized with a physics engine.
     *
     * When `true`, time and delta calculations are based on simulation time
     * received via `Time` endpoint messages.
     */
    std::atomic_bool connected = false;

private:
    // === Simulation time handling ===
    uint64_t lastSimTime;       ///< Last simulation timestamp in microseconds.
    uint64_t startSimTime = 0;  ///< Initial simulation timestamp in microseconds.

    // === System time handling ===
    steady_clock::time_point start_time; ///< System start time reference.
};
