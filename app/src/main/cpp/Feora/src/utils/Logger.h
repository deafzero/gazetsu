/**
 * Feora - Advanced Android Native Hooking Library
 *
 * Logger.h - Logging system interface
 *
 * Copyright (c) 2025 Feora Project
 * This is free and unencumbered software released into the public domain.
 */

#ifndef FEORA_LOGGER_H
#define FEORA_LOGGER_H

#include "Types.h"
#include "Config.h"
#include <android/log.h>
#include <cstdarg>
#include <string>
#include <mutex>
#include <fstream>

namespace feora {

/**
 * Logger class - Thread-safe logging ke logcat dan optional file
 */
    class Logger {
    public:
        /**
         * Get singleton instance
         */
        static Logger& getInstance();

        /**
         * Set log level
         */
        void setLogLevel(LogLevel level);

        /**
         * Get current log level
         */
        LogLevel getLogLevel() const;

        /**
         * Enable/disable file logging
         */
        void setFileLogging(bool enable, const char* filePath = FEORA_LOG_FILE);

        /**
         * Log functions untuk berbagai level
         */
        void error(const char* fmt, ...);
        void warning(const char* fmt, ...);
        void info(const char* fmt, ...);
        void debug(const char* fmt, ...);
        void trace(const char* fmt, ...);

        /**
         * Log raw (tanpa format)
         */
        void log(LogLevel level, const char* message);

        /**
         * Flush file buffer
         */
        void flush();

    private:
        Logger();
        ~Logger();

        // Prevent copy
        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;

        // Internal log implementation
        void logInternal(LogLevel level, const char* fmt, va_list args);

        // Convert LogLevel ke Android log priority
        android_LogPriority toAndroidPriority(LogLevel level) const;

        // Format timestamp
        std::string getTimestamp() const;

    private:
        LogLevel m_logLevel;
        bool m_fileLoggingEnabled;
        std::string m_logFilePath;
        std::ofstream m_logFile;
        mutable std::mutex m_mutex;
    };

// ============================================================================
// Convenience Macros
// ============================================================================

#define FEORA_LOG_ERROR(fmt, ...) \
    feora::Logger::getInstance().error("[%s:%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)

#define FEORA_LOG_WARNING(fmt, ...) \
    feora::Logger::getInstance().warning("[%s:%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)

#define FEORA_LOG_INFO(fmt, ...) \
    feora::Logger::getInstance().info(fmt, ##__VA_ARGS__)

#define FEORA_LOG_DEBUG(fmt, ...) \
    feora::Logger::getInstance().debug("[%s:%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)

#define FEORA_LOG_TRACE(fmt, ...) \
    feora::Logger::getInstance().trace("[%s:%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)

// Conditional logging (only if condition is true)
#define FEORA_LOG_ERROR_IF(cond, fmt, ...) \
    do { if (cond) FEORA_LOG_ERROR(fmt, ##__VA_ARGS__); } while(0)

#define FEORA_LOG_WARNING_IF(cond, fmt, ...) \
    do { if (cond) FEORA_LOG_WARNING(fmt, ##__VA_ARGS__); } while(0)

#define FEORA_LOG_INFO_IF(cond, fmt, ...) \
    do { if (cond) FEORA_LOG_INFO(fmt, ##__VA_ARGS__); } while(0)

#define FEORA_LOG_DEBUG_IF(cond, fmt, ...) \
    do { if (cond) FEORA_LOG_DEBUG(fmt, ##__VA_ARGS__); } while(0)

// Log hexdump (untuk debugging)
#define FEORA_LOG_HEXDUMP(data, size) \
    feora::Logger::getInstance().logHexdump((const uint8_t*)(data), (size))

} // namespace feora

#endif // FEORA_LOGGER_H