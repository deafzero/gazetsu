/**
 * Feora - Advanced Android Native Hooking Library
 *
 * Arm64Hook.cpp - ARM64 (AArch64) hooking implementation
 *
 * Copyright (c) 2025 Feora Project
 * This is free and unencumbered software released into the public domain.
 */

#include "Config.h"   // ← TAMBAHKAN INI
#include "Types.h"    // ← TAMBAHKAN INI
#include "ArmAssembler.h"
#include "TrampolineManager.h"
#include "Logger.h"
// ... rest of includes
#include <sys/mman.h>
#include <unistd.h>
#include <cstring>

#ifdef FEORA_ARCH_ARM64

namespace feora {

/**
 * ARM64 Hook Backend
 */
class Arm64HookBackend {
public:
    Arm64HookBackend()
        : m_targetAddress(0)
        , m_hookAddress(0)
        , m_trampoline(nullptr)
        , m_isInstalled(false)
    {}

    ~Arm64HookBackend() {
        if (m_isInstalled) {
            remove();
        }
    }

    HookStatus install(feora_addr_t targetAddr, feora_addr_t hookAddr) {
        FEORA_LOG_INFO("Installing ARM64 hook: target=0x%lx, hook=0x%lx",
            (unsigned long)targetAddr, (unsigned long)hookAddr);

        m_targetAddress = targetAddr;
        m_hookAddress = hookAddr;

        // Calculate hook size (minimum 16 bytes)
        size_t hookSize = FEORA_MIN_HOOK_SIZE;

        // Backup original instructions
        size_t backupSize = AsmUtils::calculateBackupSize(m_targetAddress, hookSize);
        m_originalBytes = AsmUtils::backupInstructions(m_targetAddress, backupSize);

        FEORA_LOG_DEBUG("Backing up %zu bytes from 0x%lx",
            backupSize, (unsigned long)m_targetAddress);

        // Allocate trampoline
        auto& trampolineMgr = TrampolineManager::getInstance();
        m_trampoline = trampolineMgr.allocate(m_targetAddress, 64, true);

        if (!m_trampoline) {
            FEORA_LOG_ERROR("Failed to allocate trampoline");
            return HookStatus::ERROR_ALLOCATION_FAILED;
        }

        // Build trampoline
        feora_addr_t returnAddr = m_targetAddress + backupSize;
        std::vector<byte_t> trampolineCode = Arm64::buildTrampoline(
            m_hookAddress,
            m_originalBytes,
            returnAddr
        );

        // Write trampoline code
        if (!trampolineMgr.writeCode(m_trampoline.get(),
                                      trampolineCode.data(),
                                      trampolineCode.size())) {
            FEORA_LOG_ERROR("Failed to write trampoline code");
            return HookStatus::ERROR_ALLOCATION_FAILED;
        }

        // Make trampoline executable
        if (!trampolineMgr.makeExecutable(m_trampoline.get())) {
            FEORA_LOG_ERROR("Failed to make trampoline executable");
            return HookStatus::ERROR_MEMORY_PROTECTION;
        }

        FEORA_LOG_DEBUG("Trampoline built at 0x%lx (size=%zu)",
            (unsigned long)m_trampoline->address, trampolineCode.size());

        // Install hook at target
        HookStatus status = installHookCode();
        if (status != HookStatus::SUCCESS) {
            return status;
        }

        m_isInstalled = true;

        FEORA_LOG_INFO("ARM64 hook installed successfully at 0x%lx",
            (unsigned long)m_targetAddress);

        return HookStatus::SUCCESS;
    }

    HookStatus remove() {
        if (!m_isInstalled) {
            return HookStatus::ERROR_NOT_HOOKED;
        }

        FEORA_LOG_INFO("Removing ARM64 hook at 0x%lx",
            (unsigned long)m_targetAddress);

        // Make target writable
        if (!setMemoryProtection(m_targetAddress, m_originalBytes.size(),
                                 PROT_READ | PROT_WRITE | PROT_EXEC)) {
            FEORA_LOG_ERROR("Failed to change memory protection");
            return HookStatus::ERROR_MEMORY_PROTECTION;
        }

        // Restore original bytes
        AsmUtils::restoreInstructions(m_targetAddress, m_originalBytes);

        // Clear cache
        FEORA_CLEAR_CACHE(
            reinterpret_cast<void*>(m_targetAddress),
            reinterpret_cast<void*>(m_targetAddress + m_originalBytes.size())
        );
        FEORA_MEMORY_BARRIER();

        m_isInstalled = false;

        FEORA_LOG_INFO("ARM64 hook removed successfully");

        return HookStatus::SUCCESS;
    }

    feora_addr_t getTrampolineAddress() const {
        return m_trampoline ? m_trampoline->address : 0;
    }

private:
    HookStatus installHookCode() {
        // Make target writable
        if (!setMemoryProtection(m_targetAddress, FEORA_MIN_HOOK_SIZE,
                                 PROT_READ | PROT_WRITE | PROT_EXEC)) {
            FEORA_LOG_ERROR("Failed to change memory protection");
            return HookStatus::ERROR_MEMORY_PROTECTION;
        }

        // Calculate offset to hook
        int64_t offset = calculateDistance(m_targetAddress, m_hookAddress);

        FEORA_LOG_DEBUG("Hook offset: %ld bytes (0x%lx)",
            (long)offset, (unsigned long)offset);

        // Check if we can use direct branch (±128MB)
        if (Arm64::isBranchInRange(m_targetAddress, m_hookAddress)) {
            FEORA_LOG_DEBUG("Using direct branch (within ±128MB)");
            return installDirectBranch();
        } else {
            FEORA_LOG_DEBUG("Using indirect branch (out of range)");
            return installIndirectBranch();
        }
    }

    HookStatus installDirectBranch() {
        // Calculate branch offset
        int32_t offset = static_cast<int32_t>(
            calculateDistance(m_targetAddress, m_hookAddress)
        );

        // Encode B instruction
        uint32_t branch = Arm64::encodeBranch(offset);

        // Write branch
        *reinterpret_cast<uint32_t*>(m_targetAddress) = branch;

        // Fill rest with NOPs
        for (size_t i = 4; i < FEORA_MIN_HOOK_SIZE; i += 4) {
            *reinterpret_cast<uint32_t*>(m_targetAddress + i) = 0xD503201F; // NOP
        }

        FEORA_LOG_TRACE("Installed direct branch: 0x%08x", branch);

        // Clear cache
        FEORA_CLEAR_CACHE(
            reinterpret_cast<void*>(m_targetAddress),
            reinterpret_cast<void*>(m_targetAddress + FEORA_MIN_HOOK_SIZE)
        );
        FEORA_MEMORY_BARRIER();

        return HookStatus::SUCCESS;
    }

    HookStatus installIndirectBranch() {
        // Use LDR X16, #8 + BR X16 + address

        // LDR X16, #8
        uint32_t ldr = Arm64::encodeLdrLiteral(16, 8);
        *reinterpret_cast<uint32_t*>(m_targetAddress) = ldr;

        // BR X16
        uint32_t br = Arm64::encodeBranchRegister(16);
        *reinterpret_cast<uint32_t*>(m_targetAddress + 4) = br;

        // Hook address (8 bytes)
        *reinterpret_cast<uint64_t*>(m_targetAddress + 8) =
            static_cast<uint64_t>(m_hookAddress);

        FEORA_LOG_TRACE("Installed indirect branch: LDR=0x%08x, BR=0x%08x, addr=0x%lx",
            ldr, br, (unsigned long)m_hookAddress);

        // Clear cache
        FEORA_CLEAR_CACHE(
            reinterpret_cast<void*>(m_targetAddress),
            reinterpret_cast<void*>(m_targetAddress + 16)
        );
        FEORA_MEMORY_BARRIER();

        return HookStatus::SUCCESS;
    }

    bool setMemoryProtection(feora_addr_t address, size_t size, int prot) {
        // Align to page boundary
        feora_addr_t pageStart = alignDown(address, FEORA_PAGE_SIZE);
        size_t pageSize = alignUp(size + (address - pageStart), FEORA_PAGE_SIZE);

        if (mprotect(reinterpret_cast<void*>(pageStart), pageSize, prot) != 0) {
            FEORA_LOG_ERROR("mprotect failed: %s", strerror(errno));
            return false;
        }

        return true;
    }

private:
    feora_addr_t m_targetAddress;
    feora_addr_t m_hookAddress;
    std::unique_ptr<AllocatedTrampoline> m_trampoline;
    std::vector<byte_t> m_originalBytes;
    bool m_isInstalled;
};

} // namespace feora

#endif // FEORA_ARCH_ARM64