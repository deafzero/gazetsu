/**
 * Feora - Advanced Android Native Hooking Library
 *
 * Types.h - Common type definitions and structures
 *
 * Copyright (c) 2025 Feora Project
 * This is free and unencumbered software released into the public domain.
 */

#ifndef FEORA_TYPES_H
#define FEORA_TYPES_H

#include <cstdint>
#include <cstddef>
#include <functional>
#include <vector>
#include <string>
#include <memory>

namespace feora {

// ============================================================================
// Architecture Detection
// ============================================================================

#if defined(__aarch64__) || defined(__arm64__)
    #define FEORA_ARCH_ARM64
    #define FEORA_ARCH_NAME "ARM64"
    typedef uint64_t feora_addr_t;
#elif defined(__arm__) || defined(__ARM_ARCH_7A__)
    #define FEORA_ARCH_ARM32
    #define FEORA_ARCH_NAME "ARM32"
    typedef uint32_t feora_addr_t;
#else
#error "Unsupported architecture! Only ARM32 and ARM64 are supported."
#endif

// ============================================================================
// Basic Types
// ============================================================================

    using byte_t = uint8_t;
    using word_t = uint32_t;

// Pointer types
    using func_ptr_t = void*;
    using callback_t = std::function<bool()>;

// ============================================================================
// Architecture Info
// ============================================================================

    enum class Architecture {
        ARM32,          // ARMv7-A (32-bit)
        ARM64,          // ARMv8-A (64-bit)
        UNKNOWN
    };

    enum class InstructionSet {
        ARM,            // ARM mode (32-bit instructions)
        THUMB,          // Thumb mode (16-bit instructions)
        AARCH64,        // AArch64 (64-bit)
        UNKNOWN
    };

// ============================================================================
// Hook Status
// ============================================================================

    enum class HookStatus {
        SUCCESS = 0,
        ERROR_INVALID_ADDRESS,
        ERROR_SYMBOL_NOT_FOUND,
        ERROR_LIBRARY_NOT_FOUND,
        ERROR_MEMORY_PROTECTION,
        ERROR_INSUFFICIENT_SPACE,
        ERROR_ALLOCATION_FAILED,
        ERROR_ALREADY_HOOKED,
        ERROR_NOT_HOOKED,
        ERROR_TIMEOUT,
        ERROR_UNKNOWN
    };

// Convert status to string
    inline const char* statusToString(HookStatus status) {
        switch (status) {
            case HookStatus::SUCCESS: return "Success";
            case HookStatus::ERROR_INVALID_ADDRESS: return "Invalid address";
            case HookStatus::ERROR_SYMBOL_NOT_FOUND: return "Symbol not found";
            case HookStatus::ERROR_LIBRARY_NOT_FOUND: return "Library not found";
            case HookStatus::ERROR_MEMORY_PROTECTION: return "Memory protection error";
            case HookStatus::ERROR_INSUFFICIENT_SPACE: return "Insufficient space for hook";
            case HookStatus::ERROR_ALLOCATION_FAILED: return "Memory allocation failed";
            case HookStatus::ERROR_ALREADY_HOOKED: return "Already hooked";
            case HookStatus::ERROR_NOT_HOOKED: return "Not hooked";
            case HookStatus::ERROR_TIMEOUT: return "Operation timeout";
            default: return "Unknown error";
        }
    }

// ============================================================================
// Hook Statistics
// ============================================================================

    struct HookStats {
        uint64_t callCount;         // Total number of calls
        uint64_t lastCallTime;      // Timestamp of last call (ms)
        uint64_t totalExecutionTime; // Total execution time (us)
        bool isActive;              // Is hook currently active

        HookStats()
                : callCount(0)
                , lastCallTime(0)
                , totalExecutionTime(0)
                , isActive(false)
        {}
    };

// ============================================================================
// Hook Configuration
// ============================================================================

    struct HookConfig {
        // Timeout untuk waitAndHook (milliseconds)
        int timeoutMs;

        // Enable statistics collection
        bool enableStats;

        // Enable anti-detection
        bool enableAntiDetection;

        // Randomize trampoline address
        bool randomizeTrampoline;

        // Conditional callback
        callback_t condition;

        // Constructor dengan default values
        HookConfig()
                : timeoutMs(5000)
                , enableStats(false)
                , enableAntiDetection(false)
                , randomizeTrampoline(false)
                , condition(nullptr)
        {}
    };

// ============================================================================
// Memory Region Info
// ============================================================================

    struct MemoryRegion {
        feora_addr_t start;
        feora_addr_t end;
        size_t size;
        int protection;     // mmap protection flags
        std::string name;   // library name

        bool contains(feora_addr_t addr) const {
            return addr >= start && addr < end;
        }

        bool isReadable() const {
            return (protection & 0x1) != 0; // PROT_READ
        }

        bool isWritable() const {
            return (protection & 0x2) != 0; // PROT_WRITE
        }

        bool isExecutable() const {
            return (protection & 0x4) != 0; // PROT_EXEC
        }
    };

// ============================================================================
// Symbol Info
// ============================================================================

    struct SymbolInfo {
        std::string name;
        feora_addr_t address;
        size_t size;
        bool isFunction;

        SymbolInfo()
                : address(0)
                , size(0)
                , isFunction(false)
        {}
    };

// ============================================================================
// Trampoline Info
// ============================================================================

    struct TrampolineInfo {
        feora_addr_t address;           // Trampoline address
        size_t size;                     // Trampoline size
        std::vector<byte_t> code;       // Trampoline code

        TrampolineInfo()
                : address(0)
                , size(0)
        {}
    };

// ============================================================================
// Hook Chain Entry
// ============================================================================

    struct HookChainEntry {
        func_ptr_t hookFunction;
        callback_t condition;
        bool enabled;

        HookChainEntry(func_ptr_t hook, callback_t cond = nullptr)
                : hookFunction(hook)
                , condition(cond)
                , enabled(true)
        {}
    };

// ============================================================================
// Backup Info - untuk restore original bytes
// ============================================================================

    struct BackupInfo {
        feora_addr_t targetAddress;
        std::vector<byte_t> originalBytes;
        size_t hookSize;
        InstructionSet instructionSet;

        BackupInfo()
                : targetAddress(0)
                , hookSize(0)
                , instructionSet(InstructionSet::UNKNOWN)
        {}
    };

// ============================================================================
// Log Level
// ============================================================================

    enum class LogLevel {
        NONE = 0,       // No logging
        ERROR = 1,      // Errors only
        WARNING = 2,    // Warnings and errors
        INFO = 3,       // General info
        DEBUG = 4,      // Verbose debug
        TRACE = 5       // Super verbose (instruction level)
    };

// ============================================================================
// Helper Functions
// ============================================================================

// Check if address is aligned
    inline bool isAligned(feora_addr_t addr, size_t alignment) {
        return (addr & (alignment - 1)) == 0;
    }

// Align address up
    inline feora_addr_t alignUp(feora_addr_t addr, size_t alignment) {
        return (addr + alignment - 1) & ~(alignment - 1);
    }

// Align address down
    inline feora_addr_t alignDown(feora_addr_t addr, size_t alignment) {
        return addr & ~(alignment - 1);
    }

// Check if address is Thumb mode (LSB = 1)
    inline bool isThumbAddress(feora_addr_t addr) {
#ifdef FEORA_ARCH_ARM32
        return (addr & 1) != 0;
#else
        return false;
#endif
    }

// Clear Thumb bit from address
    inline feora_addr_t clearThumbBit(feora_addr_t addr) {
#ifdef FEORA_ARCH_ARM32
        return addr & ~1;
#else
        return addr;
#endif
    }

// Set Thumb bit
    inline feora_addr_t setThumbBit(feora_addr_t addr) {
#ifdef FEORA_ARCH_ARM32
        return addr | 1;
#else
        return addr;
#endif
    }

// Calculate distance between addresses
    inline int64_t calculateDistance(feora_addr_t from, feora_addr_t to) {
        return static_cast<int64_t>(to) - static_cast<int64_t>(from);
    }

// Check if jump is in range for ARM64 B instruction (±128MB)
    inline bool isInBranchRange(feora_addr_t from, feora_addr_t to) {
        int64_t distance = calculateDistance(from, to);
        const int64_t maxRange = 128 * 1024 * 1024; // 128MB
        return distance >= -maxRange && distance < maxRange;
    }

} // namespace feora

#endif // FEORA_TYPES_H