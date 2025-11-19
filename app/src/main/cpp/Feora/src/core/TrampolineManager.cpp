/**
 * Feora - Advanced Android Native Hooking Library
 *
 * TrampolineManager.cpp - Trampoline memory allocation implementation
 *
 * Copyright (c) 2025 Feora Project
 * This is free and unencumbered software released into the public domain.
 */

#include "TrampolineManager.h"
#include "Logger.h"
#include <sys/mman.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstring>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <random>

//using std::max;

namespace feora {

// ============================================================================
// Singleton Implementation
// ============================================================================

    TrampolineManager& TrampolineManager::getInstance() {
        static TrampolineManager instance;
        return instance;
    }

// ============================================================================
// Constructor / Destructor
// ============================================================================

    TrampolineManager::TrampolineManager()
            : m_totalAllocated(0)
    {
        FEORA_LOG_INFO("TrampolineManager initialized");

#if FEORA_USE_MEMORY_POOL
        initializePool();
#endif
    }

    TrampolineManager::~TrampolineManager() {
        cleanup();
        FEORA_LOG_INFO("TrampolineManager destroyed");
    }

// ============================================================================
// Public API - Allocation
// ============================================================================

    std::unique_ptr<AllocatedTrampoline> TrampolineManager::allocate(
            feora_addr_t targetAddr,
            size_t size,
            bool preferNearby
    ) {
        std::lock_guard<std::mutex> lock(m_mutex);

        FEORA_LOG_DEBUG("Allocating trampoline: target=0x%lx, size=%zu, nearby=%d",
                        (unsigned long)targetAddr, size, preferNearby);

        // Align size to 16 bytes
        size = alignUp(size, 16);

        MemoryBlock* block = nullptr;

        if (preferNearby) {
            // Try to find existing nearby block
            block = findNearbyBlock(targetAddr, size);

            if (!block) {
                // Create new nearby block
                feora_addr_t preferredAddr = findBestAllocationAddress(targetAddr, size);
                block = createBlock(preferredAddr, std::max<size_t>(size, FEORA_PAGE_SIZE));

                if (block) {
                    block->isNearby = true;
                    FEORA_LOG_DEBUG("Created nearby block at 0x%lx",
                                    (unsigned long)block->address);
                }
            }
        }

        // Fallback: allocate anywhere
        if (!block) {
            FEORA_LOG_WARNING("Nearby allocation failed, falling back to any location");
            block = createBlock(0, std::max<size_t>(size, FEORA_PAGE_SIZE));
        }

        if (!block) {
            FEORA_LOG_ERROR("Failed to allocate memory block");
            return nullptr;
        }

        // Allocate from block
        auto trampoline = std::make_unique<AllocatedTrampoline>();
        trampoline->address = block->getFreeAddress();
        trampoline->size = size;
        trampoline->ownerBlock = block;
        trampoline->targetAddress = targetAddr;

        block->used += size;
        m_totalAllocated += size;

        // Track trampoline
        m_trampolines[trampoline->address] = trampoline.get();

        FEORA_LOG_INFO("Trampoline allocated at 0x%lx (size=%zu, nearby=%d)",
                       (unsigned long)trampoline->address, size, block->isNearby);

        return trampoline;
    }

    bool TrampolineManager::free(AllocatedTrampoline* trampoline) {
        if (!trampoline) {
            return false;
        }

        std::lock_guard<std::mutex> lock(m_mutex);

        FEORA_LOG_DEBUG("Freeing trampoline at 0x%lx",
                        (unsigned long)trampoline->address);

        // Remove from tracking
        m_trampolines.erase(trampoline->address);
        m_totalAllocated -= trampoline->size;

        // Note: We don't actually munmap here untuk memory reuse
        // Block akan di-cleanup saat manager destroyed

        return true;
    }

// ============================================================================
// Public API - Code Management
// ============================================================================

    bool TrampolineManager::writeCode(
            AllocatedTrampoline* trampoline,
            const byte_t* code,
            size_t size
    ) {
        if (!trampoline || !code || size == 0) {
            return false;
        }

        if (size > trampoline->size) {
            FEORA_LOG_ERROR("Code size (%zu) exceeds trampoline size (%zu)",
                            size, trampoline->size);
            return false;
        }

        FEORA_LOG_TRACE("Writing %zu bytes to trampoline at 0x%lx",
                        size, (unsigned long)trampoline->address);

        // Make writable
        if (!setProtection(trampoline->address, trampoline->size,
                           PROT_READ | PROT_WRITE)) {
            FEORA_LOG_ERROR("Failed to make trampoline writable");
            return false;
        }

        // Write code
        std::memcpy(reinterpret_cast<void*>(trampoline->address), code, size);

        // Update block data
        MemoryBlock* block = trampoline->ownerBlock;
        size_t offset = trampoline->address - block->address;
        std::memcpy(block->data.data() + offset, code, size);

        return true;
    }

    size_t TrampolineManager::readCode(
            AllocatedTrampoline* trampoline,
            byte_t* buffer,
            size_t size
    ) {
        if (!trampoline || !buffer || size == 0) {
            return 0;
        }

        size_t toRead = std::min(size, trampoline->size);

        MemoryBlock* block = trampoline->ownerBlock;
        size_t offset = trampoline->address - block->address;

        std::memcpy(buffer, block->data.data() + offset, toRead);

        return toRead;
    }

    bool TrampolineManager::makeExecutable(AllocatedTrampoline* trampoline) {
        if (!trampoline) {
            return false;
        }

        FEORA_LOG_TRACE("Making trampoline executable at 0x%lx",
                        (unsigned long)trampoline->address);

        // Set RX protection
        if (!setProtection(trampoline->address, trampoline->size,
                           PROT_READ | PROT_EXEC)) {
            FEORA_LOG_ERROR("Failed to make trampoline executable");
            return false;
        }

        // Clear caches
        clearCache(trampoline);

        return true;
    }

    void TrampolineManager::clearCache(AllocatedTrampoline* trampoline) {
        if (!trampoline) {
            return;
        }

        FEORA_LOG_TRACE("Clearing cache for trampoline at 0x%lx",
                        (unsigned long)trampoline->address);

        void* start = reinterpret_cast<void*>(trampoline->address);
        void* end = reinterpret_cast<void*>(trampoline->address + trampoline->size);

        FEORA_CLEAR_CACHE(start, end);
        FEORA_MEMORY_BARRIER();
    }

// ============================================================================
// Public API - Info
// ============================================================================

    size_t TrampolineManager::getTotalAllocated() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_totalAllocated;
    }

    size_t TrampolineManager::getActiveCount() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_trampolines.size();
    }

    void TrampolineManager::cleanup() {
        std::lock_guard<std::mutex> lock(m_mutex);

        FEORA_LOG_INFO("Cleaning up %zu trampolines", m_trampolines.size());

        // Munmap all blocks
        for (auto& block : m_blocks) {
            munmap(reinterpret_cast<void*>(block->address), block->size);
        }

        m_blocks.clear();
        m_trampolines.clear();
        m_totalAllocated = 0;

#if FEORA_USE_MEMORY_POOL
        m_pool.clear();
#endif
    }

// ============================================================================
// Private - Block Management
// ============================================================================

    MemoryBlock* TrampolineManager::findNearbyBlock(
            feora_addr_t targetAddr,
            size_t size
    ) {
        for (auto& block : m_blocks) {
            if (!block->hasSpace(size)) {
                continue;
            }

            // Check if block is within branch range
            int64_t distance = calculateDistance(targetAddr, block->address);

#ifdef FEORA_ARCH_ARM64
            if (std::abs(distance) < FEORA_ARM64_BRANCH_RANGE) {
                FEORA_LOG_TRACE("Found nearby block at 0x%lx (distance=%ld)",
                                (unsigned long)block->address, (long)distance);
                return block.get();
            }
#else
            if (std::abs(distance) < FEORA_ARM32_BRANCH_RANGE) {
            FEORA_LOG_TRACE("Found nearby block at 0x%lx (distance=%ld)",
                (unsigned long)block->address, (long)distance);
            return block.get();
        }
#endif
        }

        return nullptr;
    }

    MemoryBlock* TrampolineManager::createBlock(
            feora_addr_t preferredAddr,
            size_t size
    ) {
        // Align size to page boundary
        size = alignUp(size, FEORA_PAGE_SIZE);

        void* addr = nullptr;

        if (preferredAddr != 0) {
            // Try nearby allocation
            feora_addr_t allocatedAddr;
            addr = allocateNearby(preferredAddr, size, &allocatedAddr);

            if (addr) {
                preferredAddr = allocatedAddr;
            }
        }

        // Fallback to any location
        if (!addr) {
            addr = mmap(nullptr, size,
                        PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS,
                        -1, 0);

            if (addr == MAP_FAILED) {
                FEORA_LOG_ERROR("mmap failed: %s", strerror(errno));
                return nullptr;
            }

            preferredAddr = reinterpret_cast<feora_addr_t>(addr);
        }

        FEORA_LOG_DEBUG("Created memory block at 0x%lx (size=%zu)",
                        (unsigned long)preferredAddr, size);

        auto block = std::make_unique<MemoryBlock>(preferredAddr, size);
        MemoryBlock* result = block.get();
        m_blocks.push_back(std::move(block));

        return result;
    }

    void* TrampolineManager::allocateNearby(
            feora_addr_t targetAddr,
            size_t size,
            feora_addr_t* outAddr
    ) {
        // Find free region near target
        feora_addr_t freeAddr;
        if (!findFreeRegion(targetAddr, size, &freeAddr)) {
            return nullptr;
        }

        // Try to allocate at that address
        void* addr = allocateAt(freeAddr, size);
        if (addr) {
            *outAddr = reinterpret_cast<feora_addr_t>(addr);
            return addr;
        }

        return nullptr;
    }

    void* TrampolineManager::allocateAt(feora_addr_t address, size_t size) {
        void* addr = mmap(
                reinterpret_cast<void*>(address),
                size,
                PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED,
                -1, 0
        );

        if (addr == MAP_FAILED) {
            return nullptr;
        }

        return addr;
    }

// ============================================================================
// Private - Memory Protection
// ============================================================================

    bool TrampolineManager::setProtection(
            feora_addr_t address,
            size_t size,
            int prot
    ) {
        // Align to page boundary
        feora_addr_t pageStart = alignDown(address, FEORA_PAGE_SIZE);
        size_t pageSize = alignUp(size + (address - pageStart), FEORA_PAGE_SIZE);

        if (mprotect(reinterpret_cast<void*>(pageStart), pageSize, prot) != 0) {
            FEORA_LOG_ERROR("mprotect failed: %s", strerror(errno));
            return false;
        }

        return true;
    }

// ============================================================================
// Private - Address Finding
// ============================================================================

    feora_addr_t TrampolineManager::findBestAllocationAddress(
            feora_addr_t targetAddr,
            size_t size
    ) {
        // Parse memory maps
        auto regions = parseMemoryMaps();

        // Find gaps near target
        feora_addr_t bestAddr = 0;
        int64_t minDistance = INT64_MAX;

#ifdef FEORA_ARCH_ARM64
        const int64_t maxRange = FEORA_ARM64_BRANCH_RANGE;
#else
        const int64_t maxRange = FEORA_ARM32_BRANCH_RANGE;
#endif

        for (size_t i = 0; i < regions.size() - 1; i++) {
            feora_addr_t gapStart = regions[i].end;
            feora_addr_t gapEnd = regions[i + 1].start;
            size_t gapSize = gapEnd - gapStart;

            if (gapSize < size) {
                continue;
            }

            // Check if gap is within range
            int64_t distance = calculateDistance(targetAddr, gapStart);

            if (std::abs(distance) < maxRange && std::abs(distance) < minDistance) {
                bestAddr = gapStart;
                minDistance = std::abs(distance);
            }
        }

        return bestAddr;
    }

    bool TrampolineManager::findFreeRegion(
            feora_addr_t targetAddr,
            size_t size,
            feora_addr_t* outAddr
    ) {
        feora_addr_t best = findBestAllocationAddress(targetAddr, size);

        if (best != 0) {
            *outAddr = best;
            return true;
        }

        return false;
    }

    std::vector<MemoryRegion> TrampolineManager::parseMemoryMaps() {
        std::vector<MemoryRegion> regions;

        std::ifstream maps("/proc/self/maps");
        if (!maps.is_open()) {
            FEORA_LOG_ERROR("Failed to open /proc/self/maps");
            return regions;
        }

        std::string line;
        while (std::getline(maps, line)) {
            // Parse: address perms offset dev inode pathname
            std::istringstream iss(line);

            std::string addrRange, perms;
            iss >> addrRange >> perms;

            // Parse address range
            size_t dashPos = addrRange.find('-');
            if (dashPos == std::string::npos) {
                continue;
            }

            feora_addr_t start = std::stoull(addrRange.substr(0, dashPos), nullptr, 16);
            feora_addr_t end = std::stoull(addrRange.substr(dashPos + 1), nullptr, 16);

            MemoryRegion region;
            region.start = start;
            region.end = end;
            region.size = end - start;

            // Parse permissions
            region.protection = 0;
            if (perms[0] == 'r') region.protection |= PROT_READ;
            if (perms[1] == 'w') region.protection |= PROT_WRITE;
            if (perms[2] == 'x') region.protection |= PROT_EXEC;

            regions.push_back(region);
        }

        return regions;
    }

// ============================================================================
// Memory Pool (Optional)
// ============================================================================

#if FEORA_USE_MEMORY_POOL

    void TrampolineManager::initializePool() {
        FEORA_LOG_DEBUG("Initializing memory pool (%d blocks)",
                        FEORA_MEMORY_POOL_SIZE);

        for (int i = 0; i < FEORA_MEMORY_POOL_SIZE; i++) {
            auto block = std::make_unique<MemoryBlock>(0, FEORA_PAGE_SIZE);
            m_pool.push_back(std::move(block));
        }
    }

    MemoryBlock* TrampolineManager::getFromPool(size_t size) {
        for (auto& block : m_pool) {
            if (block->hasSpace(size)) {
                return block.get();
            }
        }
        return nullptr;
    }

#endif // FEORA_USE_MEMORY_POOL

} // namespace feora