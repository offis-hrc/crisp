#pragma once

#include <iostream>
#include <string>
#include <string_view>
#include <chrono>
#include <iomanip>
#include <sstream>

/**
 * @class Log
 * @brief Lightweight static logging utility with optional namespace labeling.
 *
 * The `Log` class provides static methods for console logging with
 * timestamps and severity levels (INFO, WARN, ERROR).  
 * Each message can optionally include a *namespace* (e.g., a module or
 * class name) for context.
 *
 * Example usage:
 * @code
 * Log::info("Physics", "Engine initialized");
 * Log::warn("Network", "Connection timeout");
 * Log::error("Failed to open configuration file");
 * @endcode
 *
 * Output format:
 * @verbatim
 * [12:34:56] [INFO] [Physics] Engine initialized
 * [12:34:56] [WARN] [Network] Connection timeout
 * [12:34:56] [ERROR] Failed to open configuration file
 * @endverbatim
 *
 * Logging macros are provided for convenience:
 * @code
 * LOG_INFO("System started");
 * LOG_WARN("Low memory");
 * LOG_ERROR("File not found");
 * @endcode
 */
class Log {
public:
    /**
     * @brief Get the current local time as a formatted string.
     * @return Current time in "HH:MM:SS" format.
     *
     * This helper is used internally by all logging methods to timestamp messages.
     */
    static std::string getCurrentTime() {
        auto now = std::chrono::system_clock::now();
        auto in_time = std::chrono::system_clock::to_time_t(now);
        std::tm buf;
#ifdef _WIN32
        localtime_s(&buf, &in_time);
#else
        localtime_r(&in_time, &buf);
#endif
        std::ostringstream oss;
        oss << std::put_time(&buf, "%H:%M:%S");
        return oss.str();
    }

    /**
     * @brief Log an informational message with a namespace.
     * @param backbone Namespace or component name (e.g., "Physics").
     * @param message Message text to log.
     */
    static void info(const std::string_view& backbone, const std::string_view& message) {
        std::cout << "[" << getCurrentTime() << "] [INFO] [" << backbone << "] " << message << std::endl;
    }

    /**
     * @brief Log a warning message with a namespace.
     * @param backbone Namespace or component name (e.g., "Network").
     * @param message Message text to log.
     */
    static void warn(const std::string_view& backbone, const std::string_view& message) {
        std::cout << "\033[33m[" << getCurrentTime() << "] [WARN] [" << backbone << "] " << message << "\033[0m" << std::endl;
    }

    /**
     * @brief Log an error message with a namespace.
     * @param backbone Namespace or component name (e.g., "IO").
     * @param message Message text to log.
     */
    static void error(const std::string_view& backbone, const std::string_view& message) {
        std::cerr << "\033[31m[" << getCurrentTime() << "] [ERROR] [" << backbone << "] " << message << "\033[0m" << std::endl;
    }

    /**
     * @brief Log an informational message without a namespace.
     * @param message Message text to log.
     */
    static void info(const std::string_view& message) {
        std::cout << "[" << getCurrentTime() << "] [INFO] " << message << std::endl;
    }

    /**
     * @brief Log a warning message without a namespace.
     * @param message Message text to log.
     */
    static void warn(const std::string_view& message) {
        std::cout << "\033[33m[" << getCurrentTime() << "] [WARN] " << message << "\033[0m" << std::endl;
    }

    /**
     * @brief Log an error message without a namespace.
     * @param message Message text to log.
     */
    static void error(const std::string_view& message) {
        std::cerr << "\033[31m[" << getCurrentTime() << "] [ERROR] " << message << "\033[0m" << std::endl;
    }
};

// === Convenience Macros ===

/**
 * @def LOG_INFO(msg)
 * @brief Logs an informational message without a namespace.
 */
#define LOG_INFO(msg)  Log::info(msg)

/**
 * @def LOG_WARN(msg)
 * @brief Logs a warning message without a namespace.
 */
#define LOG_WARN(msg)  Log::warn(msg)

/**
 * @def LOG_ERROR(msg)
 * @brief Logs an error message without a namespace.
 */
#define LOG_ERROR(msg) Log::error(msg)