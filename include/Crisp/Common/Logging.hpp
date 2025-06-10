#pragma once

#include <iostream>
#include <string>
#include <string_view>
#include <chrono>
#include <iomanip>
#include <sstream>

class Log {
public:
    // Get current time as a string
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

    static void info(const std::string_view& backbone, const std::string_view& message) {
        std::cout << "[" << getCurrentTime() << "] [INFO] ["<<backbone<<"] " << message << std::endl;
    }

    static void warn(const std::string_view& backbone, const std::string_view& message) {
        std::cout << "\033[33m[" << getCurrentTime() << "] [WARN] ["<<backbone<<"] " << message << "\033[0m" << std::endl;
    }

    static void error(const std::string_view& backbone, const std::string_view& message) {
        std::cerr << "\033[31m[" << getCurrentTime() << "] [ERROR] ["<<backbone<<"] " << message << "\033[0m" << std::endl;
    }

    static void info(const std::string_view& message) {
        std::cout << "[" << getCurrentTime() << "] [INFO] " << message << std::endl;
    }

    static void warn(const std::string_view& message) {
        std::cout << "\033[33m[" << getCurrentTime() << "] [WARN] " << message << "\033[0m" << std::endl;
    }

    static void error(const std::string_view& message) {
        std::cerr << "\033[31m[" << getCurrentTime() << "] [ERROR] " << message << "\033[0m" << std::endl;
    }
};

// Logging macros for convenience
#define LOG_INFO(msg)  Log::info(msg)
#define LOG_WARN(msg)  Log::warn(msg)
#define LOG_ERROR(msg) Log::error(msg)
