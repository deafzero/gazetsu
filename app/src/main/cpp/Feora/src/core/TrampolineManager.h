/**
 * Feora - Advanced Android Native Hooking Library
 *
 * TrampolineManager.h - Trampoline memory allocation and management
 *
 * Copyright (c) 2025 Feora Project
 * This is free and unencumbered software released into the public domain.
 */

#ifndef FEORA_TRAMPOLINE_MANAGER_H
#define FEORA_TRAMPOLINE_MANAGER_H

#include "Types.h"
#include "Config.h"
#include <vector>
#include <memory>
#include <mutex>
#include <map>

namespace feora {

/**
 * Memory block untuk trampoline storage
 */
    struct MemoryBlock {
        feora_addr_t address;           // Base address
        size_t size;                     // Total size
        size_t used;                     // Used bytes
        bool isNearby;                   // Allocated near target?
        std::vector<byte_t> data;       // Actual memory content

        MemoryBlock(feora_addr_t addr, size_t sz)
                : address(addr)
                , size(sz)
                , used(0)
                , isNearby(false)
                , data(sz, 0)
        {}

        // Check if block has enough free space
        bool hasSpace(size_t required) const {
            return (size - used) >= required;
        }

        // Get next free address
        feora_addr_t getFreeAddress() const {
            return address + used;
        }
    };

/**
 * Allocated trampoline info
 */
    struct AllocatedTrampoline {
        feora_addr_t address;           // Trampoline address
        size_t size;                     // Trampoline size
        MemoryBlock* ownerBlock;        // Which block owns this
        feora_addr_t targetAddress;     // Original function address

        AllocatedTrampoline()
                : address(0)
                , size(0)
                , ownerBlock(nullptr)
                , targetAddress(0)
        {}
    };

/**
 * TrampolineManager - Manages trampoline memory allocation
 *
 * Features:
 * - Allocates memory near target functions (±128MB for ARM64)
 * - Memory pooling untuk reuse
 * - Thread-safe operations
 * - Automatic cleanup
 */
    class TrampolineManager {
    public:
        /**
         * Get singleton instance
         */
        static TrampolineManager& getInstance();

        /**
         * Allocate trampoline near target address
         *
         * @param targetAddr Target function address
         * @param size Required size
         * @param preferNearby Try to allocate near target (within branch range)
         * @return Allocated trampoline info, or nullptr on failure
         */
        std::unique_ptr<AllocatedTrampoline> allocate(
                feora_addr_t targetAddr,
                size_t size,
                bool preferNearby = true
        );

        /**
         * Free allocated trampoline
         *
         * @param trampoline Trampoline to free
         * @return true on success
         */
        bool free(AllocatedTrampoline* trampoline);

        /**
         * Write code to trampoline
         *
         * @param trampoline Target trampoline
         * @param code Code bytes
         * @param size Code size
         * @return true on success
         */
        bool writeCode(
                AllocatedTrampoline* trampoline,
                const byte_t* code,
                size_t size
        );

        /**
         * Read code from trampoline
         *
         * @param trampoline Source trampoline
         * @param buffer Output buffer
         * @param size Bytes to read
         * @return Number of bytes read
         */
        size_t readCode(
                AllocatedTrampoline* trampoline,
                byte_t* buffer,
                size_t size
        );

        /**
         * Make trampoline executable
         *
         * @param trampoline Target trampoline
         * @return true on success
         */
        bool makeExecutable(AllocatedTrampoline* trampoline);

        /**
         * Clear instruction cache untuk trampoline
         *
         * @param trampoline Target trampoline
         */
        void clearCache(AllocatedTrampoline* trampoline);

        /**
         * Get total allocated memory
         */
        size_t getTotalAllocated() const;

        /**
         * Get number of active trampolines
         */
        size_t getActiveCount() const;

        /**
         * Cleanup all allocations
         */
        void cleanup();

    private:
        TrampolineManager();
        ~TrampolineManager();

        // Prevent copy
        TrampolineManager(const TrampolineManager&) = delete;
        TrampolineManager& operator=(const TrampolineManager&) = delete;

        /**
         * Find or create memory block near target
         */
        MemoryBlock* findNearbyBlock(feora_addr_t targetAddr, size_t size);

        /**
         * Create new memory block
         */
        MemoryBlock* createBlock(feora_addr_t preferredAddr, size_t size);

        /**
         * Try to allocate memory at specific address
         */
        void* allocateAt(feora_addr_t address, size_t size);

        /**
         * Try to allocate memory near target
         */
        void* allocateNearby(feora_addr_t targetAddr, size_t size, feora_addr_t* outAddr);

        /**
         * Change memory protection
         */
        bool setProtection(feora_addr_t address, size_t size, int prot);

        /**
         * Get memory protection flags
         */
        int getProtection(feora_addr_t address);

        /**
         * Check if address is in executable range
         */
        bool isExecutableRange(feora_addr_t address);

        /**
         * Find best allocation address near target
         */
        feora_addr_t findBestAllocationAddress(
                feora_addr_t targetAddr,
                size_t size
        );

        /**
         * Parse /proc/self/maps to find free regions
         */
        std::vector<MemoryRegion> parseMemoryMaps();

        /**
         * Find free region near target
         */
        bool findFreeRegion(
                feora_addr_t targetAddr,
                size_t size,
                feora_addr_t* outAddr
        );

    private:
        std::vector<std::unique_ptr<MemoryBlock>> m_blocks;
        std::map<feora_addr_t, AllocatedTrampoline*> m_trampolines;
        mutable std::mutex m_mutex;
        size_t m_totalAllocated;

#if FEORA_USE_MEMORY_POOL
        // Pre-allocated memory pool
    std::vector<std::unique_ptr<MemoryBlock>> m_pool;
    void initializePool();
    MemoryBlock* getFromPool(size_t size);
#endif
    };

/**
 * RAII wrapper untuk automatic trampoline cleanup
 */
    class ScopedTrampoline {
    public:
        explicit ScopedTrampoline(std::unique_ptr<AllocatedTrampoline> trampoline)
                : m_trampoline(std::move(trampoline))
        {}

        ~ScopedTrampoline() {
            if (m_trampoline) {
                TrampolineManager::getInstance().free(m_trampoline.get());
            }
        }

        // Move semantics
        ScopedTrampoline(ScopedTrampoline&& other) noexcept
                : m_trampoline(std::move(other.m_trampoline))
        {}

        ScopedTrampoline& operator=(ScopedTrampoline&& other) noexcept {
            if (this != &other) {
                if (m_trampoline) {
                    TrampolineManager::getInstance().free(m_trampoline.get());
                }
                m_trampoline = std::move(other.m_trampoline);
            }
            return *this;
        }

        // Prevent copy
        ScopedTrampoline(const ScopedTrampoline&) = delete;
        ScopedTrampoline& operator=(const ScopedTrampoline&) = delete;

        AllocatedTrampoline* get() { return m_trampoline.get(); }
        const AllocatedTrampoline* get() const { return m_trampoline.get(); }

        AllocatedTrampoline* operator->() { return m_trampoline.get(); }
        const AllocatedTrampoline* operator->() const { return m_trampoline.get(); }

        explicit operator bool() const { return m_trampoline != nullptr; }

    private:
        std::unique_ptr<AllocatedTrampoline> m_trampoline;
    };

} // namespace feora

#endif // FEORA_TRAMPOLINE_MANAGER_H