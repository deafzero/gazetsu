/**
 * Feora - Advanced Android Native Hooking Library
 *
 * Feora.h - Main public API
 *
 * Copyright (c) 2025 Feora Project
 * This is free and unencumbered software released into the public domain.
 *
 * Usage Example:
 *
 *   #include <feora/Feora.h>
 *
 *   void* myFunction(int arg) {
 *       // Your hook logic
 *       auto original = reinterpret_cast<void*(*)(int)>(
 *           hook.getOriginalPointer()
 *       );
 *       return original(arg);
 *   }
 *
 *   feora::Feora hook;
 *   hook.hookSymbol("libgame.so", "targetFunction", (void*)myFunction);
 */

#ifndef FEORA_H
#define FEORA_H

#include "Types.h"
#include "Config.h"
#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace feora {

// Forward declarations
    class FeoraImpl;

/**
 * Feora - Main hooking class
 *
 * This is the main user-facing API for Android native hooking.
 * Supports both ARM32 (Thumb/ARM) and ARM64 architectures.
 */
    class Feora {
    public:
        /**
         * Constructor
         */
        Feora();

        /**
         * Destructor - automatically removes hook
         */
        ~Feora();

        // ========================================================================
        // Hook Installation
        // ========================================================================

        /**
         * Hook function by symbol name
         *
         * @param libName Library name (e.g., "libil2cpp.so")
         * @param symbolName Symbol name
         * @param hookFunction Your hook function pointer
         * @return HookStatus indicating success or error
         *
         * Example:
         *   hook.hookSymbol("libgame.so", "buyItem", (void*)myBuyItem);
         */
        HookStatus hookSymbol(
                const char* libName,
                const char* symbolName,
                void* hookFunction
        );

        /**
         * Hook function by address (for stripped libraries)
         *
         * @param targetAddress Target function address
         * @param hookFunction Your hook function pointer
         * @return HookStatus indicating success or error
         *
         * Example:
         *   hook.hookAddress((void*)0x12345678, (void*)myFunction);
         */
        HookStatus hookAddress(
                void* targetAddress,
                void* hookFunction
        );

        /**
         * Wait for library to load, then hook symbol
         *
         * This function will wait (asynchronously in a thread) for the library
         * to be loaded, then automatically install the hook.
         *
         * @param libName Library name
         * @param symbolName Symbol name
         * @param hookFunction Your hook function pointer
         * @param timeoutMs Timeout in milliseconds (default: 5000)
         * @return HookStatus indicating success or error
         *
         * Example:
         *   hook.waitAndHookSymbol("libil2cpp.so", "Update",
         *                          (void*)myUpdate, 10000);
         */
        HookStatus waitAndHookSymbol(
                const char* libName,
                const char* symbolName,
                void* hookFunction,
                int timeoutMs = FEORA_DEFAULT_TIMEOUT_MS
        );

        /**
         * Remove hook and restore original function
         *
         * @return HookStatus indicating success or error
         */
        HookStatus unhook();

        // ========================================================================
        // Calling Original Function
        // ========================================================================

        /**
         * Call original function (type-safe template version)
         *
         * @tparam Ret Return type
         * @tparam Args Argument types
         * @param args Arguments to pass
         * @return Return value from original function
         *
         * Example:
         *   int result = hook.callOriginal<int, int, float>(10, 3.14f);
         */
        template<typename Ret, typename... Args>
        Ret callOriginal(Args... args) {
            using FuncType = Ret(*)(Args...);
            FuncType original = reinterpret_cast<FuncType>(getOriginalPointer());
            return original(args...);
        }

        /**
         * Get pointer to original function (for manual calling)
         *
         * @return Pointer to original function (trampoline address)
         *
         * Example:
         *   auto original = reinterpret_cast<void*(*)(int)>(
         *       hook.getOriginalPointer()
         *   );
         *   original(42);
         */
        void* getOriginalPointer() const;

        // ========================================================================
        // Symbol Resolution
        // ========================================================================

        /**
         * Get symbol address without hooking
         *
         * @param libName Library name
         * @param symbolName Symbol name
         * @return Symbol address or nullptr if not found
         *
         * Example:
         *   void* addr = hook.getSymbolAddress("libgame.so", "playerHealth");
         */
        void* getSymbolAddress(const char* libName, const char* symbolName);

        /**
         * Get library base address
         *
         * @param libName Library name
         * @return Base address or 0 if not loaded
         */
        feora_addr_t getLibraryBase(const char* libName);

        /**
         * Check if library is loaded
         *
         * @param libName Library name
         * @return true if loaded
         */
        bool isLibraryLoaded(const char* libName);

        // ========================================================================
        // Hook Chaining
        // ========================================================================

        /**
         * Add another hook to the chain
         *
         * Allows multiple hooks on the same function. They will be called
         * in the order they were added.
         *
         * @param hookFunction Additional hook function
         * @return HookStatus indicating success or error
         *
         * Example:
         *   hook.hookSymbol("libgame.so", "attack", (void*)myAttack1);
         *   hook.addChainedHook((void*)myAttack2); // Called after myAttack1
         */
        HookStatus addChainedHook(void* hookFunction);

        /**
         * Remove hook from chain
         *
         * @param hookFunction Hook function to remove
         * @return HookStatus indicating success or error
         */
        HookStatus removeChainedHook(void* hookFunction);

        /**
         * Get number of chained hooks
         */
        size_t getChainLength() const;

        // ========================================================================
        // Conditional Hooking
        // ========================================================================

        /**
         * Set condition for hook execution
         *
         * The hook will only execute if the condition returns true.
         *
         * @param condition Callback function returning bool
         * @return HookStatus indicating success or error
         *
         * Example:
         *   hook.setCondition([]() { return getPlayerHP() < 50; });
         *   hook.hookSymbol("libgame.so", "takeDamage", (void*)myTakeDamage);
         *   // Hook only active when HP < 50
         */
        HookStatus setCondition(std::function<bool()> condition);

        /**
         * Clear condition (hook always active)
         */
        void clearCondition();

        // ========================================================================
        // Statistics
        // ========================================================================

        /**
         * Get hook statistics
         *
         * @return HookStats structure with call count, timing, etc.
         */
        HookStats getStats() const;

        /**
         * Reset statistics
         */
        void resetStats();

        /**
         * Enable/disable statistics collection
         *
         * @param enabled true to enable
         */
        void setStatsEnabled(bool enabled);

        // ========================================================================
        // Configuration
        // ========================================================================

        /**
         * Set hook configuration
         *
         * @param config HookConfig structure
         */
        void setConfig(const HookConfig& config);

        /**
         * Get current configuration
         */
        HookConfig getConfig() const;

        // ========================================================================
        // Status & Info
        // ========================================================================

        /**
         * Check if hook is currently installed
         */
        bool isInstalled() const;

        /**
         * Get target address
         */
        feora_addr_t getTargetAddress() const;

        /**
         * Get hook address
         */
        feora_addr_t getHookAddress() const;

        /**
         * Get last error status
         */
        HookStatus getLastError() const;

        /**
         * Toggle flag - Check this in your hook function
         * Default: true (enabled)
         *
         * Usage:
         *   if (!hook.enabled) return hook.callOriginal<Ret, Args...>(args...);
         */
        bool enabled = false;

        /**
         * Set hook enabled/disabled
         * @param e true to enable, false to disable
         */
        void setEnabled(bool e) { enabled = e; }

        /**
         * Check if hook is enabled
         * @return true if enabled
         */
        bool isEnabled() const { return enabled; }


        /**
         * Get error message for status code
         */
        static const char* getErrorMessage(HookStatus status);

    private:
        std::unique_ptr<FeoraImpl> m_impl;

        // Prevent copy (hooks are not copyable)
        Feora(const Feora&) = delete;
        Feora& operator=(const Feora&) = delete;

        // Allow move
        Feora(Feora&&) noexcept;
        Feora& operator=(Feora&&) noexcept;
    };

// ============================================================================
// Global Utility Functions
// ============================================================================

/**
 * Get Feora version string
 */
    const char* getVersion();

/**
 * Get current architecture name
 */
    const char* getArchitecture();

/**
 * Initialize Feora (optional - called automatically)
 */
    void initialize();

/**
 * Cleanup Feora resources
 */
    void cleanup();

/**
 * Set global log level
 */
    void setLogLevel(LogLevel level);

/**
 * Enable/disable file logging
 */
    void setFileLogging(bool enabled, const char* path = nullptr);

} // namespace feora

#endif // FEORA_H