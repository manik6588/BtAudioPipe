#pragma once
#include <iostream>
#include <atomic>
#include <chrono>
#include <thread>

enum class LogLevel : int {
    LOG_TRACE = 0,
    LOG_DEBUG = 1,
    LOG_INFO = 2,
    LOG_WARN = 3,
    LOG_ERROR = 4,
    LOG_FATAL = 5,
    LOG_OFF = 6
};

inline const char* levelToStr(LogLevel lvl)
{
    switch (lvl) {
    case LogLevel::LOG_TRACE: return "TRACE";
    case LogLevel::LOG_DEBUG: return "DEBUG";
    case LogLevel::LOG_INFO:  return "INFO";
    case LogLevel::LOG_WARN:  return "WARN";
    case LogLevel::LOG_ERROR: return "ERROR";
    case LogLevel::LOG_FATAL: return "FATAL";
    default:                  return "OFF";
    }
}

// ?? Runtime log level (thread-safe)
inline std::atomic<LogLevel> g_logLevel{ LogLevel::LOG_INFO };

// Set at runtime
inline void setLogLevel(LogLevel lvl)
{
    g_logLevel.store(lvl, std::memory_order_relaxed);
}

// Get current level
inline LogLevel getLogLevel()
{
    return g_logLevel.load(std::memory_order_relaxed);
}

#define LOG(level, msg)                                                     \
    do {                                                                    \
        if ((int)(level) >= (int)getLogLevel()) {                           \
            auto now = std::chrono::system_clock::now();                   \
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>( \
                now.time_since_epoch()).count();                            \
            std::cout << "[" << ms << "]"                                   \
                      << "[" << levelToStr(level) << "]"                    \
                      << "[T:" << std::this_thread::get_id() << "] "        \
                      << msg << std::endl;                                  \
        }                                                                   \
    } while (0)

#define LOG_ENTER() LOG(LogLevel::LOG_TRACE, "ENTER " << __FUNCTION__)
#define LOG_EXIT()  LOG(LogLevel::LOG_TRACE, "EXIT  " << __FUNCTION__)
