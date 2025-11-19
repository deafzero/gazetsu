/**
 * Feora - Advanced Android Native Hooking Library
 *
 * Feora.cpp - Main API implementation
 *
 * Copyright (c) 2025 Feora Project
 * This is free and unencumbered software released into the public domain.
 */

#include "Feora.h"
#include "SymbolResolver.h"
#include "TrampolineManager.h"
#include "Logger.h"
#include "ArmAssembler.h"
#include <thread>
#include <chrono>

// Include architecture-specific backends
#ifdef FEORA_ARCH_ARM32
#include "../arch/Arm32Hook.cpp"
#endif

#ifdef FEORA_ARCH_ARM64
#include "../arch/Arm64Hook.cpp"
#endif

namespace feora {

/**
 * Internal implementation class
 */
    class FeoraImpl {
    public:
        FeoraImpl()
                : m_targetAddress(0)
                , m_hookAddress(0)
                , m_isInstalled(false)
                , m_lastError(HookStatus::SUCCESS)
                , m_statsEnabled(FEORA_ENABLE_STATS)
        {
            m_stats = HookStats();
        }

        ~FeoraImpl() {
            if (m_isInstalled) {
                unhook();
            }
        }

        HookStatus hookSymbol(const char* libName, const char* symbolName, void* hookFunc) {
            FEORA_LOG_INFO("Hooking symbol: %s::%s", libName, symbolName);

            // Resolve symbol
            auto& resolver = SymbolResolver::getInstance();
            feora_addr_t targetAddr = resolver.findSymbol(libName, symbolName);

            if (targetAddr == 0) {
                m_lastError = HookStatus::ERROR_SYMBOL_NOT_FOUND;
                FEORA_LOG_ERROR("Symbol not found: %s::%s", libName, symbolName);
                return m_lastError;
            }

            return hookAddress(reinterpret_cast<void*>(targetAddr), hookFunc);
        }

        HookStatus hookAddress(void* targetAddr, void* hookFunc) {
            if (!targetAddr || !hookFunc) {
                m_lastError = HookStatus::ERROR_INVALID_ADDRESS;
                return m_lastError;
            }

            if (m_isInstalled) {
                m_lastError = HookStatus::ERROR_ALREADY_HOOKED;
                FEORA_LOG_ERROR("Hook already installed");
                return m_lastError;
            }

            m_targetAddress = reinterpret_cast<feora_addr_t>(targetAddr);
            m_hookAddress = reinterpret_cast<feora_addr_t>(hookFunc);

            FEORA_LOG_INFO("Installing hook: target=0x%lx, hook=0x%lx",
                           (unsigned long)m_targetAddress, (unsigned long)m_hookAddress);

            // Create appropriate backend
#ifdef FEORA_ARCH_ARM64
            m_backend = std::make_unique<Arm64HookBackend>();
#else
            m_backend = std::make_unique<Arm32HookBackend>();
#endif

            // Install hook
            m_lastError = m_backend->install(m_targetAddress, m_hookAddress);

            if (m_lastError == HookStatus::SUCCESS) {
                m_isInstalled = true;
                m_stats.isActive = true;
            }

            return m_lastError;
        }

        HookStatus waitAndHookSymbol(
                const char* libName,
                const char* symbolName,
                void* hookFunc,
                int timeoutMs
        ) {
            FEORA_LOG_INFO("Waiting for library: %s (timeout: %dms)", libName, timeoutMs);

            // Wait in separate thread
            auto& resolver = SymbolResolver::getInstance();

            if (!resolver.waitForLibrary(libName, timeoutMs)) {
                m_lastError = HookStatus::ERROR_TIMEOUT;
                FEORA_LOG_ERROR("Timeout waiting for library: %s", libName);
                return m_lastError;
            }

            // Library loaded, install hook
            return hookSymbol(libName, symbolName, hookFunc);
        }

        HookStatus unhook() {
            if (!m_isInstalled) {
                m_lastError = HookStatus::ERROR_NOT_HOOKED;
                return m_lastError;
            }

            m_lastError = m_backend->remove();

            if (m_lastError == HookStatus::SUCCESS) {
                m_isInstalled = false;
                m_stats.isActive = false;
            }

            return m_lastError;
        }

        void* getOriginalPointer() const {
            if (!m_backend) {
                return nullptr;
            }
            return reinterpret_cast<void*>(m_backend->getTrampolineAddress());
        }

        void* getSymbolAddress(const char* libName, const char* symbolName) {
            auto& resolver = SymbolResolver::getInstance();
            feora_addr_t addr = resolver.findSymbol(libName, symbolName);
            return reinterpret_cast<void*>(addr);
        }

        feora_addr_t getLibraryBase(const char* libName) {
            auto& resolver = SymbolResolver::getInstance();
            return resolver.getLibraryBase(libName);
        }

        bool isLibraryLoaded(const char* libName) {
            auto& resolver = SymbolResolver::getInstance();
            return resolver.isLibraryLoaded(libName);
        }

        HookStatus addChainedHook(void* hookFunc) {
#if FEORA_ENABLE_CHAIN
            if (!hookFunc) {
            return HookStatus::ERROR_INVALID_ADDRESS;
        }

        if (m_hookChain.size() >= FEORA_MAX_CHAIN_LENGTH) {
            FEORA_LOG_ERROR("Hook chain limit reached");
            return HookStatus::ERROR_UNKNOWN;
        }

        m_hookChain.emplace_back(hookFunc, nullptr);
        FEORA_LOG_INFO("Added hook to chain (length: %zu)", m_hookChain.size());

        return HookStatus::SUCCESS;
#else
            FEORA_UNUSED(hookFunc);
            FEORA_LOG_ERROR("Hook chaining is disabled");
            return HookStatus::ERROR_UNKNOWN;
#endif
        }

        HookStatus removeChainedHook(void* hookFunc) {
#if FEORA_ENABLE_CHAIN
            auto it = std::find_if(m_hookChain.begin(), m_hookChain.end(),
            [hookFunc](const HookChainEntry& entry) {
                return entry.hookFunction == hookFunc;
            }
        );

        if (it != m_hookChain.end()) {
            m_hookChain.erase(it);
            FEORA_LOG_INFO("Removed hook from chain (length: %zu)", m_hookChain.size());
            return HookStatus::SUCCESS;
        }

        return HookStatus::ERROR_NOT_HOOKED;
#else
            FEORA_UNUSED(hookFunc);
            return HookStatus::ERROR_UNKNOWN;
#endif
        }

        size_t getChainLength() const {
#if FEORA_ENABLE_CHAIN
            return m_hookChain.size();
#else
            return 0;
#endif
        }

        HookStatus setCondition(std::function<bool()> condition) {
            m_config.condition = condition;
            FEORA_LOG_INFO("Conditional hook enabled");
            return HookStatus::SUCCESS;
        }

        void clearCondition() {
            m_config.condition = nullptr;
            FEORA_LOG_INFO("Conditional hook disabled");
        }

        HookStats getStats() const {
            return m_stats;
        }

        void resetStats() {
            m_stats = HookStats();
            m_stats.isActive = m_isInstalled;
        }

        void setStatsEnabled(bool enabled) {
            m_statsEnabled = enabled;
            m_config.enableStats = enabled;
        }

        void setConfig(const HookConfig& config) {
            m_config = config;
        }

        HookConfig getConfig() const {
            return m_config;
        }

        bool isInstalled() const {
            return m_isInstalled;
        }

        feora_addr_t getTargetAddress() const {
            return m_targetAddress;
        }

        feora_addr_t getHookAddress() const {
            return m_hookAddress;
        }

        HookStatus getLastError() const {
            return m_lastError;
        }

    private:
#ifdef FEORA_ARCH_ARM64
        std::unique_ptr<Arm64HookBackend> m_backend;
#else
        std::unique_ptr<Arm32HookBackend> m_backend;
#endif

        feora_addr_t m_targetAddress;
        feora_addr_t m_hookAddress;
        bool m_isInstalled;
        HookStatus m_lastError;
        HookConfig m_config;
        HookStats m_stats;
        bool m_statsEnabled;

#if FEORA_ENABLE_CHAIN
        std::vector<HookChainEntry> m_hookChain;
#endif
    };

// ============================================================================
// Feora Public API Implementation
// ============================================================================

    Feora::Feora()
            : m_impl(std::make_unique<FeoraImpl>())
    {
    }

    Feora::~Feora() = default;

    Feora::Feora(Feora&&) noexcept = default;
    Feora& Feora::operator=(Feora&&) noexcept = default;

    HookStatus Feora::hookSymbol(const char* libName, const char* symbolName, void* hookFunction) {
        return m_impl->hookSymbol(libName, symbolName, hookFunction);
    }

    HookStatus Feora::hookAddress(void* targetAddress, void* hookFunction) {
        return m_impl->hookAddress(targetAddress, hookFunction);
    }

    HookStatus Feora::waitAndHookSymbol(
            const char* libName,
            const char* symbolName,
            void* hookFunction,
            int timeoutMs
    ) {
        return m_impl->waitAndHookSymbol(libName, symbolName, hookFunction, timeoutMs);
    }

    HookStatus Feora::unhook() {
        return m_impl->unhook();
    }

    void* Feora::getOriginalPointer() const {
        return m_impl->getOriginalPointer();
    }

    void* Feora::getSymbolAddress(const char* libName, const char* symbolName) {
        return m_impl->getSymbolAddress(libName, symbolName);
    }

    feora_addr_t Feora::getLibraryBase(const char* libName) {
        return m_impl->getLibraryBase(libName);
    }

    bool Feora::isLibraryLoaded(const char* libName) {
        return m_impl->isLibraryLoaded(libName);
    }

    HookStatus Feora::addChainedHook(void* hookFunction) {
        return m_impl->addChainedHook(hookFunction);
    }

    HookStatus Feora::removeChainedHook(void* hookFunction) {
        return m_impl->removeChainedHook(hookFunction);
    }

    size_t Feora::getChainLength() const {
        return m_impl->getChainLength();
    }

    HookStatus Feora::setCondition(std::function<bool()> condition) {
        return m_impl->setCondition(condition);
    }

    void Feora::clearCondition() {
        m_impl->clearCondition();
    }

    HookStats Feora::getStats() const {
        return m_impl->getStats();
    }

    void Feora::resetStats() {
        m_impl->resetStats();
    }

    void Feora::setStatsEnabled(bool enabled) {
        m_impl->setStatsEnabled(enabled);
    }

    void Feora::setConfig(const HookConfig& config) {
        m_impl->setConfig(config);
    }

    HookConfig Feora::getConfig() const {
        return m_impl->getConfig();
    }

    bool Feora::isInstalled() const {
        return m_impl->isInstalled();
    }

    feora_addr_t Feora::getTargetAddress() const {
        return m_impl->getTargetAddress();
    }

    feora_addr_t Feora::getHookAddress() const {
        return m_impl->getHookAddress();
    }

    HookStatus Feora::getLastError() const {
        return m_impl->getLastError();
    }

    const char* Feora::getErrorMessage(HookStatus status) {
        return statusToString(status);
    }

// ============================================================================
// Global Utility Functions
// ============================================================================

    const char* getVersion() {
        return FEORA_VERSION;
    }

    const char* getArchitecture() {
        return FEORA_ARCH_NAME;
    }

    void initialize() {
        FEORA_LOG_INFO("Feora v%s initialized (%s)", FEORA_VERSION, FEORA_ARCH_NAME);
    }

    void cleanup() {
        TrampolineManager::getInstance().cleanup();
        SymbolResolver::getInstance().clearCache();
        FEORA_LOG_INFO("Feora cleanup complete");
    }

    void setLogLevel(LogLevel level) {
        Logger::getInstance().setLogLevel(level);
    }

    void setFileLogging(bool enabled, const char* path) {
        Logger::getInstance().setFileLogging(enabled, path);
    }

} // namespace feora