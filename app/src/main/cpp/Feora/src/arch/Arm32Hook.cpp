/**
 * Feora - Advanced Android Native Hooking Library
 *
 * Arm32Hook.cpp - ARM32 (Thumb/ARM) hooking implementation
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

#ifdef FEORA_ARCH_ARM32

namespace feora {

/**
 * ARM32 Hook Backend
 */
class Arm32HookBackend {
public:
    Arm32HookBackend()
        : m_targetAddress(0)
        , m_hookAddress(0)
        , m_trampoline(nullptr)
        , m_isThumbMode(false)
        , m_isInstalled(false)
    {}

    ~Arm32HookBackend() {
        if (m_isInstalled) {
            remove();
        }
    }

    HookStatus install(feora_addr_t targetAddr, feora_addr_t hookAddr) {
        FEORA_LOG_INFO("Installing ARM32 hook: target=0x%lx, hook=0x%lx",
            (unsigned long)targetAddr, (unsigned long)hookAddr);

        m_targetAddress = clearThumbBit(targetAddr);
        m_hookAddress = hookAddr;
        m_isThumbMode = isThumbAddress(targetAddr);

        // Detect instruction set
        InstructionSet instructionSet = Arm32::detectInstructionSet(targetAddr);

        FEORA_LOG_DEBUG("Instruction set: %s",
            instructionSet == InstructionSet::THUMB ? "Thumb" : "ARM");

        // Calculate hook size
        size_t hookSize = m_isThumbMode
            ? FEORA_MIN_HOOK_SIZE_THUMB
            : FEORA_MIN_HOOK_SIZE_ARM;

        // Backup original instructions
        size_t backupSize = AsmUtils::calculateBackupSize(m_targetAddress, hookSize);
        m_originalBytes = AsmUtils::backupInstructions(m_targetAddress, backupSize);

        FEORA_LOG_DEBUG("Backing up %zu bytes from 0x%lx",
            backupSize, (unsigned long)m_targetAddress);

        // Allocate trampoline
        auto& trampolineMgr = TrampolineManager::getInstance();
        m_trampoline = trampolineMgr.allocate(m_targetAddress, 32, true);

        if (!m_trampoline) {
            FEORA_LOG_ERROR("Failed to allocate trampoline");
            return HookStatus::ERROR_ALLOCATION_FAILED;
        }

        // Build trampoline
        feora_addr_t returnAddr = m_targetAddress + backupSize;
        std::vector<byte_t> trampolineCode;

        if (m_isThumbMode) {
            trampolineCode = Arm32::buildThumbTrampoline(
                m_hookAddress,
                m_originalBytes,
                returnAddr | 1 // Set Thumb bit
            );
        } else {
            trampolineCode = Arm32::buildArmTrampoline(
                m_hookAddress,
                m_originalBytes,
                returnAddr
            );
        }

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

        // Install hook at target
        HookStatus status = installHookCode();
        if (status != HookStatus::SUCCESS) {
            return status;
        }

        m_isInstalled = true;

        FEORA_LOG_INFO("ARM32 hook installed successfully at 0x%lx",
            (unsigned long)m_targetAddress);

        return HookStatus::SUCCESS;
    }

    HookStatus remove() {
        if (!m_isInstalled) {
            return HookStatus::ERROR_NOT_HOOKED;
        }

        FEORA_LOG_INFO("Removing ARM32 hook at 0x%lx",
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

        FEORA_LOG_INFO("ARM32 hook removed successfully");

        return HookStatus::SUCCESS;
    }

    feora_addr_t getTrampolineAddress() const {
        if (m_trampoline) {
            feora_addr_t addr = m_trampoline->address;
            // Set Thumb bit if in Thumb mode
            return m_isThumbMode ? (addr | 1) : addr;
        }
        return 0;
    }

private:
    HookStatus installHookCode() {
        // Make target writable
        size_t hookSize = m_isThumbMode
            ? FEORA_MIN_HOOK_SIZE_THUMB
            : FEORA_MIN_HOOK_SIZE_ARM;

        if (!setMemoryProtection(m_targetAddress, hookSize,
                                 PROT_READ | PROT_WRITE | PROT_EXEC)) {
            FEORA_LOG_ERROR("Failed to change memory protection");
            return HookStatus::ERROR_MEMORY_PROTECTION;
        }

        if (m_isThumbMode) {
            return installThumbHook();
        } else {
            return installArmHook();
        }
    }

    HookStatus installThumbHook() {
        FEORA_LOG_DEBUG("Installing Thumb hook");

        // Calculate offset to hook function
        int32_t offset = calculateDistance(m_targetAddress + 4, m_hookAddress);

        // Check if we can use direct branch
        if (std::abs(offset) < (16 * 1024 * 1024)) { // ±16MB range
            // Direct branch
            uint32_t branch = Arm32::encodeThumbBranch(offset);

            // Write branch instruction (32-bit Thumb)
            uint16_t firstHalf = (branch >> 16) & 0xFFFF;
            uint16_t secondHalf = branch & 0xFFFF;

            *reinterpret_cast<uint16_t*>(m_targetAddress) = firstHalf;
            *reinterpret_cast<uint16_t*>(m_targetAddress + 2) = secondHalf;

            FEORA_LOG_TRACE("Installed Thumb branch: 0x%08x", branch);
        } else {
            // Use LDR PC, [PC, #0] + address
            uint16_t ldrPc = 0x4F00; // LDR PC, [PC]
            uint16_t nop = 0xBF00;   // NOP

            *reinterpret_cast<uint16_t*>(m_targetAddress) = ldrPc;
            *reinterpret_cast<uint16_t*>(m_targetAddress + 2) = nop;
            *reinterpret_cast<uint32_t*>(m_targetAddress + 4) =
                static_cast<uint32_t>(m_hookAddress);

            FEORA_LOG_TRACE("Installed Thumb LDR PC: hook=0x%lx",
                (unsigned long)m_hookAddress);
        }

        // Clear cache
        FEORA_CLEAR_CACHE(
            reinterpret_cast<void*>(m_targetAddress),
            reinterpret_cast<void*>(m_targetAddress + 8)
        );
        FEORA_MEMORY_BARRIER();

        return HookStatus::SUCCESS;
    }

    HookStatus installArmHook() {
        FEORA_LOG_DEBUG("Installing ARM hook");

        // Calculate offset
        int32_t offset = calculateDistance(m_targetAddress + 8, m_hookAddress);

        // Check if we can use direct branch
        if (std::abs(offset) < (32 * 1024 * 1024)) { // ±32MB range
            // Direct branch
            uint32_t branch = Arm32::encodeArmBranch(offset);

            *reinterpret_cast<uint32_t*>(m_targetAddress) = branch;

            FEORA_LOG_TRACE("Installed ARM branch: 0x%08x", branch);
        } else {
            // Use LDR PC, [PC, #-4] + address
            uint32_t ldrPc = 0xE51FF004; // LDR PC, [PC, #-4]

            *reinterpret_cast<uint32_t*>(m_targetAddress) = ldrPc;
            *reinterpret_cast<uint32_t*>(m_targetAddress + 4) =
                static_cast<uint32_t>(m_hookAddress);

            FEORA_LOG_TRACE("Installed ARM LDR PC: hook=0x%lx",
                (unsigned long)m_hookAddress);
        }

        // Clear cache
        FEORA_CLEAR_CACHE(
            reinterpret_cast<void*>(m_targetAddress),
            reinterpret_cast<void*>(m_targetAddress + 12)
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
    bool m_isThumbMode;
    bool m_isInstalled;
};

} // namespace feora

#endif // FEORA_ARCH_ARM32