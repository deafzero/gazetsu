/**
 * Feora - Advanced Android Native Hooking Library
 *
 * Logger.cpp - Logging system implementation
 *
 * Copyright (c) 2025 Feora Project
 * This is free and unencumbered software released into the public domain.
 */

#include "Config.h"   // ← TAMBAHKAN INI
#include "Logger.h"
#include <ctime>
#include <cstring>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace feora {

// ============================================================================
// Singleton Implementation
// ============================================================================

    Logger& Logger::getInstance() {
        static Logger instance;
        return instance;
    }

// ============================================================================
// Constructor / Destructor
// ============================================================================

    Logger::Logger()
            : m_logLevel(FEORA_LOG_LEVEL)
            , m_fileLoggingEnabled(FEORA_ENABLE_FILE_LOG)
            , m_logFilePath(FEORA_LOG_FILE)
    {
#if FEORA_ENABLE_FILE_LOG
        if (m_fileLoggingEnabled) {
        m_logFile.open(m_logFilePath, std::ios::app);
        if (m_logFile.is_open()) {
            m_logFile << "\n========================================\n";
            m_logFile << "Feora Logger Started - " << getTimestamp() << "\n";
            m_logFile << "Version: " << FEORA_VERSION << "\n";
            m_logFile << "Architecture: " << FEORA_ARCH_NAME << "\n";
            m_logFile << "========================================\n";
            m_logFile.flush();
        }
    }
#endif
    }

    Logger::~Logger() {
        if (m_logFile.is_open()) {
            m_logFile << "\nFeora Logger Stopped - " << getTimestamp() << "\n";
            m_logFile.close();
        }
    }

// ============================================================================
// Configuration
// ============================================================================

    void Logger::setLogLevel(LogLevel level) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_logLevel = level;
    }

    LogLevel Logger::getLogLevel() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_logLevel;
    }

    void Logger::setFileLogging(bool enable, const char* filePath) {
        std::lock_guard<std::mutex> lock(m_mutex);

        // Close existing file
        if (m_logFile.is_open()) {
            m_logFile.close();
        }

        m_fileLoggingEnabled = enable;

        if (enable && filePath) {
            m_logFilePath = filePath;
            m_logFile.open(m_logFilePath, std::ios::app);
        }
    }

// ============================================================================
// Public Logging Functions
// ============================================================================

    void Logger::error(const char* fmt, ...) {
        if (m_logLevel < LogLevel::ERROR) return;

        va_list args;
        va_start(args, fmt);
        logInternal(LogLevel::ERROR, fmt, args);
        va_end(args);
    }

    void Logger::warning(const char* fmt, ...) {
        if (m_logLevel < LogLevel::WARNING) return;

        va_list args;
        va_start(args, fmt);
        logInternal(LogLevel::WARNING, fmt, args);
        va_end(args);
    }

    void Logger::info(const char* fmt, ...) {
        if (m_logLevel < LogLevel::INFO) return;

        va_list args;
        va_start(args, fmt);
        logInternal(LogLevel::INFO, fmt, args);
        va_end(args);
    }

    void Logger::debug(const char* fmt, ...) {
        if (m_logLevel < LogLevel::DEBUG) return;

        va_list args;
        va_start(args, fmt);
        logInternal(LogLevel::DEBUG, fmt, args);
        va_end(args);
    }

    void Logger::trace(const char* fmt, ...) {
        if (m_logLevel < LogLevel::TRACE) return;

        va_list args;
        va_start(args, fmt);
        logInternal(LogLevel::TRACE, fmt, args);
        va_end(args);
    }

    void Logger::log(LogLevel level, const char* message) {
        if (m_logLevel < level) return;

        std::lock_guard<std::mutex> lock(m_mutex);

        // Log ke logcat
        __android_log_print(toAndroidPriority(level), FEORA_LOG_TAG, "%s", message);

        // Log ke file jika enabled
        if (m_fileLoggingEnabled && m_logFile.is_open()) {
            m_logFile << "[" << getTimestamp() << "] " << message << "\n";
        }
    }

    void Logger::flush() {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_logFile.is_open()) {
            m_logFile.flush();
        }
    }

// ============================================================================
// Internal Implementation
// ============================================================================

    void Logger::logInternal(LogLevel level, const char* fmt, va_list args) {
        if (m_logLevel < level) return;

        // Format message
        char buffer[2048];
        vsnprintf(buffer, sizeof(buffer), fmt, args);

        std::lock_guard<std::mutex> lock(m_mutex);

        // Log ke logcat
        __android_log_print(toAndroidPriority(level), FEORA_LOG_TAG, "%s", buffer);

        // Log ke file jika enabled
        if (m_fileLoggingEnabled && m_logFile.is_open()) {
            const char* levelStr = "";
            switch (level) {
                case LogLevel::ERROR:   levelStr = "ERROR  "; break;
                case LogLevel::WARNING: levelStr = "WARNING"; break;
                case LogLevel::INFO:    levelStr = "INFO   "; break;
                case LogLevel::DEBUG:   levelStr = "DEBUG  "; break;
                case LogLevel::TRACE:   levelStr = "TRACE  "; break;
                default: levelStr = "UNKNOWN"; break;
            }

            m_logFile << "[" << getTimestamp() << "] "
                      << "[" << levelStr << "] "
                      << buffer << "\n";
        }
    }

    android_LogPriority Logger::toAndroidPriority(LogLevel level) const {
        switch (level) {
            case LogLevel::ERROR:   return ANDROID_LOG_ERROR;
            case LogLevel::WARNING: return ANDROID_LOG_WARN;
            case LogLevel::INFO:    return ANDROID_LOG_INFO;
            case LogLevel::DEBUG:   return ANDROID_LOG_DEBUG;
            case LogLevel::TRACE:   return ANDROID_LOG_VERBOSE;
            default:                return ANDROID_LOG_UNKNOWN;
        }
    }

    std::string Logger::getTimestamp() const {
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()) % 1000;

        std::stringstream ss;
        ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
        ss << '.' << std::setfill('0') << std::setw(3) << ms.count();

        return ss.str();
    }

} // namespace feora