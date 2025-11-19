/**
 * Feora - Advanced Android Native Hooking Library
 *
 * Config.h - Configuration macros and compile-time options
 *
 * Copyright (c) 2025 Feora Project
 * This is free and unencumbered software released into the public domain.
 */

#ifndef FEORA_CONFIG_H
#define FEORA_CONFIG_H

// ============================================================================
// Version Information
// ============================================================================

#include <stdint.h>

#if defined(__aarch64__) || defined(__arm64__) || defined(_M_ARM64)
#define FEORA_ARCH_ARM64
#define FEORA_ARCH_NAME "ARM64"
typedef uint64_t feora_addr_t;
#elif defined(__arm__) || defined(__ARM_ARCH_7A__) || defined(_ARM_) || \
      defined(__ARM_ARCH_7__) || defined(__ARM_ARCH_7R__) || \
      defined(__ARM_ARCH_7M__) || defined(__ARM_ARCH_7S__)

#define FEORA_ARCH_ARM32
    #define FEORA_ARCH_NAME "ARM32"
    typedef uint32_t feora_addr_t;
#else
    // Android fallback
    #if defined(ANDROID) || defined(__ANDROID__)
        #if defined(__LP64__)
            #define FEORA_ARCH_ARM64
            #define FEORA_ARCH_NAME "ARM64"
            typedef uint64_t feora_addr_t;
            #warning "Architecture detection fallback: Assuming ARM64"
        #else
            #define FEORA_ARCH_ARM32
            #define FEORA_ARCH_NAME "ARM32"
            typedef uint32_t feora_addr_t;
            #warning "Architecture detection fallback: Assuming ARM32"
        #endif
    #else
        #error "Unsupported architecture! Only ARM32 and ARM64 are supported."
    #endif
#endif

#define FEORA_VERSION_MAJOR 1
#define FEORA_VERSION_MINOR 0
#define FEORA_VERSION_PATCH 0
#define FEORA_VERSION "1.0.0"

// ============================================================================
// Build Configuration
// ============================================================================

// Enable debug mode (verbose logging, assertions)
#ifndef FEORA_DEBUG
#ifdef NDEBUG
#define FEORA_DEBUG 0
#else
#define FEORA_DEBUG 1
#endif
#endif

// Enable statistics collection
#ifndef FEORA_ENABLE_STATS
#define FEORA_ENABLE_STATS 1
#endif

// Enable anti-detection features
#ifndef FEORA_ENABLE_ANTI_DETECTION
#define FEORA_ENABLE_ANTI_DETECTION 1
#endif

// Enable hook chaining
#ifndef FEORA_ENABLE_CHAIN
#define FEORA_ENABLE_CHAIN 1
#endif

// ============================================================================
// Memory Configuration
// ============================================================================

// Trampoline allocation preferences
#define FEORA_TRAMPOLINE_SIZE_ARM32_THUMB   16      // Minimum 8, allocate 16 for safety
#define FEORA_TRAMPOLINE_SIZE_ARM32_ARM     16      // Minimum 12, allocate 16
#define FEORA_TRAMPOLINE_SIZE_ARM64         32      // Minimum 16, allocate 32

// Maximum distance untuk nearby allocation (128MB untuk ARM64)
#define FEORA_MAX_NEARBY_DISTANCE   (128 * 1024 * 1024)

// Memory page size (4KB standard)
#define FEORA_PAGE_SIZE 4096

// Maximum number of backup instruction bytes
#define FEORA_MAX_BACKUP_SIZE 32

// ============================================================================
// Hook Configuration
// ============================================================================

// Default timeout untuk waitAndHook (milliseconds)
#define FEORA_DEFAULT_TIMEOUT_MS 5000

// Maximum wait iterations
#define FEORA_MAX_WAIT_ITERATIONS 100

// Sleep interval between wait iterations (ms)
#define FEORA_WAIT_SLEEP_MS 50

// Maximum hook chain length
#define FEORA_MAX_CHAIN_LENGTH 16

// ============================================================================
// ARM32 Configuration
// ============================================================================

#ifdef FEORA_ARCH_ARM32

// Minimum bytes needed untuk hook
#define FEORA_MIN_HOOK_SIZE_THUMB 8
#define FEORA_MIN_HOOK_SIZE_ARM 12
#define FEORA_MIN_HOOK_SIZE 16
// Instruction sizes
#define FEORA_THUMB_INSN_SIZE 2
#define FEORA_ARM_INSN_SIZE 4

// Branch range (ARM32 B instruction: ±32MB)
#define FEORA_ARM32_BRANCH_RANGE (32 * 1024 * 1024)

#endif // FEORA_ARCH_ARM32

// ============================================================================
// ARM64 Configuration
// ============================================================================

#ifdef FEORA_ARCH_ARM64

// Minimum bytes needed untuk hook
#define FEORA_MIN_HOOK_SIZE 16

// Instruction size (fixed 32-bit)
#define FEORA_ARM64_INSN_SIZE 4

// Branch range (ARM64 B instruction: ±128MB)
#define FEORA_ARM64_BRANCH_RANGE (128 * 1024 * 1024)

#endif // FEORA_ARCH_ARM64

// ============================================================================
// Logging Configuration
// ============================================================================

// Log tag untuk Android logcat
#define FEORA_LOG_TAG "Feora"

// Default log level
#ifndef FEORA_LOG_LEVEL
#if FEORA_DEBUG
#define FEORA_LOG_LEVEL LogLevel::DEBUG
#else
#define FEORA_LOG_LEVEL LogLevel::INFO
#endif
#endif

// Enable file logging (in addition to logcat)
#ifndef FEORA_ENABLE_FILE_LOG
#define FEORA_ENABLE_FILE_LOG 0
#endif

// Log file path
#define FEORA_LOG_FILE "/data/local/tmp/feora.log"

// ============================================================================
// Symbol Resolution Configuration
// ============================================================================

// Maximum symbol name length
#define FEORA_MAX_SYMBOL_NAME_LENGTH 256

// Enable symbol caching
#ifndef FEORA_ENABLE_SYMBOL_CACHE
#define FEORA_ENABLE_SYMBOL_CACHE 1
#endif

// Symbol cache size (number of entries)
#define FEORA_SYMBOL_CACHE_SIZE 128

// ============================================================================
// Security & Anti-Detection Configuration
// ============================================================================

// Randomize trampoline location (for anti-detection)
#ifndef FEORA_RANDOMIZE_TRAMPOLINE
#define FEORA_RANDOMIZE_TRAMPOLINE 0
#endif

// Hide hooks from /proc/self/maps
#ifndef FEORA_HIDE_FROM_MAPS
#define FEORA_HIDE_FROM_MAPS 0
#endif

// Use indirect jumps (harder to detect)
#ifndef FEORA_USE_INDIRECT_JUMPS
#define FEORA_USE_INDIRECT_JUMPS 1
#endif

// ============================================================================
// Performance Configuration
// ============================================================================

// Enable inline hook (faster but less compatible)
#ifndef FEORA_ENABLE_INLINE_HOOK
#define FEORA_ENABLE_INLINE_HOOK 1
#endif

// Use memory pools untuk trampoline allocation (faster)
#ifndef FEORA_USE_MEMORY_POOL
#define FEORA_USE_MEMORY_POOL 1
#endif

// Memory pool size (number of trampolines to pre-allocate)
#define FEORA_MEMORY_POOL_SIZE 32

// ============================================================================
// Compatibility Configuration
// ============================================================================

// Minimum Android API level
#define FEORA_MIN_API_LEVEL 28  // Android 9

// Support stripped libraries (no symbols)
#define FEORA_SUPPORT_STRIPPED_LIBS 1

// Support PIE (Position Independent Executable)
#define FEORA_SUPPORT_PIE 1

// ============================================================================
// Debugging Macros
// ============================================================================

#if FEORA_DEBUG
#define FEORA_ASSERT(condition, message) \
        do { \
            if (!(condition)) { \
                FEORA_LOG_ERROR("Assertion failed: %s at %s:%d", \
                    message, __FILE__, __LINE__); \
                __builtin_trap(); \
            } \
        } while(0)

#define FEORA_TRACE(fmt, ...) \
        FEORA_LOG_TRACE(fmt, ##__VA_ARGS__)
#else
#define FEORA_ASSERT(condition, message) ((void)0)
    #define FEORA_TRACE(fmt, ...) ((void)0)
#endif

// ============================================================================
// Compiler Attributes
// ============================================================================

// Force inline
#define FEORA_INLINE __attribute__((always_inline)) inline

// No inline
#define FEORA_NOINLINE __attribute__((noinline))

// Visibility (hidden by default)
#define FEORA_HIDDEN __attribute__((visibility("hidden")))
#define FEORA_VISIBLE __attribute__((visibility("default")))

// Packed structure
#define FEORA_PACKED __attribute__((packed))

// Aligned
#define FEORA_ALIGNED(x) __attribute__((aligned(x)))

// Likely/Unlikely branch prediction
#define FEORA_LIKELY(x) __builtin_expect(!!(x), 1)
#define FEORA_UNLIKELY(x) __builtin_expect(!!(x), 0)

// ============================================================================
// Memory Barriers & Cache Management
// ============================================================================

// Memory barrier
#define FEORA_MEMORY_BARRIER() __sync_synchronize()

// Instruction cache flush
#define FEORA_CLEAR_CACHE(start, end) \
    __builtin___clear_cache((char*)(start), (char*)(end))

// Data memory barrier
#define FEORA_DMB() __asm__ __volatile__("dmb sy" ::: "memory")

// Data synchronization barrier
#define FEORA_DSB() __asm__ __volatile__("dsb sy" ::: "memory")

// Instruction synchronization barrier
#define FEORA_ISB() __asm__ __volatile__("isb" ::: "memory")

// ============================================================================
// Platform Detection
// ============================================================================

// Android version detection
#include <android/api-level.h>

#define FEORA_ANDROID_API __ANDROID_API__

// Check minimum API level
#if FEORA_ANDROID_API < FEORA_MIN_API_LEVEL
#warning "Feora requires Android API 28 or higher"
#endif

// ============================================================================
// Feature Checks
// ============================================================================

// Check if all required features are available
#if !defined(FEORA_ARCH_ARM32) && !defined(FEORA_ARCH_ARM64)
#error "Unsupported architecture"
#endif

// Validate configuration
#if FEORA_MAX_CHAIN_LENGTH < 1
#error "FEORA_MAX_CHAIN_LENGTH must be at least 1"
#endif

#if FEORA_DEFAULT_TIMEOUT_MS < 0
#error "FEORA_DEFAULT_TIMEOUT_MS must be non-negative"
#endif

// ============================================================================
// Utility Macros
// ============================================================================

// Array size
#define FEORA_ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

// Unused parameter
#define FEORA_UNUSED(x) ((void)(x))

// Stringify
#define FEORA_STRINGIFY(x) #x
#define FEORA_TOSTRING(x) FEORA_STRINGIFY(x)

// Concatenate
#define FEORA_CONCAT(a, b) a ## b

// Unique name generator (untuk temporary variables)
#define FEORA_UNIQUE_NAME(prefix) FEORA_CONCAT(prefix, __LINE__)

#endif // FEORA_CONFIG_H