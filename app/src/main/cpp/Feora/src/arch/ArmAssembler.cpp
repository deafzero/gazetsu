/**
 * Feora - Advanced Android Native Hooking Library
 *
 * ArmAssembler.cpp - ARM instruction utilities implementation
 *
 * Copyright (c) 2025 Feora Project
 * This is free and unencumbered software released into the public domain.
 */

#include "Config.h"   // ← TAMBAHKAN INI
#include "Types.h"    // ← TAMBAHKAN INI
#include "ArmAssembler.h"
#include "Logger.h"
// ... rest of includess
#include <cstring>
#include <sstream>
#include <iomanip>

namespace feora {

// ============================================================================
// ARM32 Implementation
// ============================================================================

    namespace Arm32 {

        InstructionSet detectInstructionSet(feora_addr_t address) {
            // Check LSB untuk Thumb mode
            if (isThumbAddress(address)) {
                return InstructionSet::THUMB;
            }
            return InstructionSet::ARM;
        }

        size_t getInstructionSize(feora_addr_t address) {
            address = clearThumbBit(address);

            if (isThumbAddress(address)) {
                // Read first 16 bits
                uint16_t firstHalf = *reinterpret_cast<uint16_t*>(address);

                // Check if 32-bit Thumb instruction
                if (Predicates::isThumb32(firstHalf)) {
                    return 4;
                }
                return 2;
            }

            // ARM mode always 4 bytes
            return 4;
        }

        bool decodeInstruction(feora_addr_t address, InstructionInfo* info) {
            if (!info) {
                return false;
            }

            info->address = address;
            info->type = detectInstructionSet(address);

            address = clearThumbBit(address);

            if (info->type == InstructionSet::THUMB) {
                uint16_t firstHalf = *reinterpret_cast<uint16_t*>(address);

                if (Predicates::isThumb32(firstHalf)) {
                    // 32-bit Thumb
                    uint16_t secondHalf = *reinterpret_cast<uint16_t*>(address + 2);
                    info->encoding = (static_cast<uint32_t>(firstHalf) << 16) | secondHalf;
                    info->size = 4;
                } else {
                    // 16-bit Thumb
                    info->encoding = firstHalf;
                    info->size = 2;
                }
            } else {
                // ARM mode
                info->encoding = *reinterpret_cast<uint32_t*>(address);
                info->size = 4;
            }

            info->isPcRelative = isPcRelative(info->encoding, info->type);

            return true;
        }

        bool isPcRelative(uint32_t encoding, InstructionSet type) {
            if (type == InstructionSet::THUMB) {
                return Predicates::isThumbBranch(encoding) ||
                       Predicates::isThumbLoadPc(encoding);
            } else {
                return Predicates::isArmBranch(encoding) ||
                       Predicates::isArmLoadPc(encoding);
            }
        }

        size_t calculateHookSize(feora_addr_t address) {
            #ifdef FEORA_ARCH_ARM32
                    InstructionSet type = detectInstructionSet(address);

                    if (type == InstructionSet::THUMB) {
                        return FEORA_MIN_HOOK_SIZE_THUMB;
                    } else {
                        return FEORA_MIN_HOOK_SIZE_ARM;
                    }
            #else
                    // ARM64 or other architectures - return default
                    FEORA_UNUSED(address);
                    return 16;  // Default minimum hook size
            #endif
        }

        uint32_t encodeThumbBranch(int32_t offset) {
            // Thumb B instruction format (T4 encoding)
            // 1111 0Sii iiii iiii 10J1 Jiii iiii iiii
            // S = sign, J1/J2 = offset bits

            // Offset is in bytes, need to divide by 2 for instruction offset
            int32_t insnOffset = offset / 2;

            uint32_t S = (insnOffset >> 24) & 1;
            uint32_t I1 = (insnOffset >> 23) & 1;
            uint32_t I2 = (insnOffset >> 22) & 1;
            uint32_t imm10 = (insnOffset >> 12) & 0x3FF;
            uint32_t imm11 = (insnOffset >> 1) & 0x7FF;

            uint32_t J1 = (!(I1 ^ S)) & 1;
            uint32_t J2 = (!(I2 ^ S)) & 1;

            uint16_t firstHalf = 0xF000 | (S << 10) | imm10;
            uint16_t secondHalf = 0x9000 | (J1 << 13) | (J2 << 11) | imm11;

            return (static_cast<uint32_t>(firstHalf) << 16) | secondHalf;
        }

        uint32_t encodeThumbLdrPc(int32_t offset) {
            // Thumb LDR PC, [PC, #imm] - T1 encoding
            // 0100 1ddd iiii iiii
            // d = destination register (PC = 15), i = offset

            offset = offset / 4; // Word offset

            return 0x4F00 | (offset & 0xFF);
        }

        uint32_t encodeArmBranch(int32_t offset) {
            // ARM B instruction format
            // 1110 1010 iiii iiii iiii iiii iiii iiii
            // Condition = 0xE (always), offset in instructions

            int32_t insnOffset = (offset - 8) / 4; // PC+8, instruction offset

            return 0xEA000000 | (insnOffset & 0xFFFFFF);
        }

        uint32_t encodeArmLdrPc(int32_t offset) {
            // ARM LDR PC, [PC, #imm]
            // cccc 0101 1001 1111 1111 iiii iiii iiii
            // c = condition (0xE = always)

            return 0xE59FF000 | (offset & 0xFFF);
        }

        std::vector<byte_t> buildThumbTrampoline(
                feora_addr_t hookAddr,
                const std::vector<byte_t>& originalInstructions,
                feora_addr_t returnAddr
        ) {
            std::vector<byte_t> trampoline;

            // Copy original instructions
            trampoline.insert(trampoline.end(),
                              originalInstructions.begin(),
                              originalInstructions.end());

            // Add jump back to return address
            // Use LDR PC, [PC, #0] + address
            uint16_t ldrPc = 0x4F00; // LDR PC, [PC]
            trampoline.push_back(ldrPc & 0xFF);
            trampoline.push_back((ldrPc >> 8) & 0xFF);

            // Add return address (aligned)
            uint32_t retAddr = static_cast<uint32_t>(returnAddr);
            trampoline.push_back(retAddr & 0xFF);
            trampoline.push_back((retAddr >> 8) & 0xFF);
            trampoline.push_back((retAddr >> 16) & 0xFF);
            trampoline.push_back((retAddr >> 24) & 0xFF);

            return trampoline;
        }

        std::vector<byte_t> buildArmTrampoline(
                feora_addr_t hookAddr,
                const std::vector<byte_t>& originalInstructions,
                feora_addr_t returnAddr
        ) {
            std::vector<byte_t> trampoline;

            // Copy original instructions
            trampoline.insert(trampoline.end(),
                              originalInstructions.begin(),
                              originalInstructions.end());

            // Add jump back: LDR PC, [PC, #-4]
            uint32_t ldrPc = 0xE51FF004;
            trampoline.push_back(ldrPc & 0xFF);
            trampoline.push_back((ldrPc >> 8) & 0xFF);
            trampoline.push_back((ldrPc >> 16) & 0xFF);
            trampoline.push_back((ldrPc >> 24) & 0xFF);

            // Add return address
            uint32_t retAddr = static_cast<uint32_t>(returnAddr);
            trampoline.push_back(retAddr & 0xFF);
            trampoline.push_back((retAddr >> 8) & 0xFF);
            trampoline.push_back((retAddr >> 16) & 0xFF);
            trampoline.push_back((retAddr >> 24) & 0xFF);

            return trampoline;
        }

        bool relocateInstruction(
                const InstructionInfo& insn,
                feora_addr_t newAddress,
                std::vector<byte_t>* output
        ) {
            // For now, just copy instruction as-is
            // Full relocation is complex and would need proper ARM disassembler
            // Most game hooking doesn't need this

            if (insn.size == 2) {
                output->push_back(insn.encoding & 0xFF);
                output->push_back((insn.encoding >> 8) & 0xFF);
            } else {
                output->push_back(insn.encoding & 0xFF);
                output->push_back((insn.encoding >> 8) & 0xFF);
                output->push_back((insn.encoding >> 16) & 0xFF);
                output->push_back((insn.encoding >> 24) & 0xFF);
            }

            return true;
        }

    } // namespace Arm32

// ============================================================================
// ARM64 Implementation
// ============================================================================

    namespace Arm64 {

        bool decodeInstruction(feora_addr_t address, InstructionInfo* info) {
            if (!info) {
                return false;
            }

            info->address = address;
            info->type = InstructionSet::AARCH64;
            info->size = 4;
            info->encoding = *reinterpret_cast<uint32_t*>(address);
            info->isPcRelative = isPcRelative(info->encoding);

            return true;
        }

        bool isPcRelative(uint32_t encoding) {
            return Predicates::isArm64Branch(encoding) ||
                   Predicates::isArm64Adrp(encoding) ||
                   Predicates::isArm64Ldr(encoding);
        }

        size_t calculateHookSize(feora_addr_t address) {
            return FEORA_MIN_HOOK_SIZE;
        }

        uint32_t encodeBranch(int32_t offset) {
            // ARM64 B instruction format
            // 000101 iiii iiii iiii iiii iiii iiii iiii
            // Offset in instructions (divide by 4)

            int32_t insnOffset = offset / 4;

            return 0x14000000 | (insnOffset & 0x3FFFFFF);
        }

        uint32_t encodeBranchRegister(uint8_t reg) {
            // BR Xn instruction format
            // 1101 0110 0001 1111 0000 00nn nnn0 0000

            return 0xD61F0000 | ((reg & 0x1F) << 5);
        }

        uint32_t encodeLdrLiteral(uint8_t reg, int32_t offset) {
            // LDR Xn, #offset instruction format
            // 0101 1000 iiii iiii iiii iiii iiit tttt
            // t = target register, i = offset (word aligned)

            int32_t wordOffset = offset / 4;

            return 0x58000000 | ((wordOffset & 0x7FFFF) << 5) | (reg & 0x1F);
        }

        std::vector<byte_t> buildTrampoline(
                feora_addr_t hookAddr,
                const std::vector<byte_t>& originalInstructions,
                feora_addr_t returnAddr
        ) {
            std::vector<byte_t> trampoline;

            // Copy original instructions
            trampoline.insert(trampoline.end(),
                              originalInstructions.begin(),
                              originalInstructions.end());

            // Jump back to return address
            // LDR X16, #8
            uint32_t ldr = encodeLdrLiteral(16, 8);
            trampoline.push_back(ldr & 0xFF);
            trampoline.push_back((ldr >> 8) & 0xFF);
            trampoline.push_back((ldr >> 16) & 0xFF);
            trampoline.push_back((ldr >> 24) & 0xFF);

            // BR X16
            uint32_t br = encodeBranchRegister(16);
            trampoline.push_back(br & 0xFF);
            trampoline.push_back((br >> 8) & 0xFF);
            trampoline.push_back((br >> 16) & 0xFF);
            trampoline.push_back((br >> 24) & 0xFF);

            // Return address (8 bytes)
            uint64_t retAddr = static_cast<uint64_t>(returnAddr);
            for (int i = 0; i < 8; i++) {
                trampoline.push_back((retAddr >> (i * 8)) & 0xFF);
            }

            return trampoline;
        }

        bool relocateInstruction(
                const InstructionInfo& insn,
                feora_addr_t newAddress,
                std::vector<byte_t>* output
        ) {
            // Simple copy for now
            output->push_back(insn.encoding & 0xFF);
            output->push_back((insn.encoding >> 8) & 0xFF);
            output->push_back((insn.encoding >> 16) & 0xFF);
            output->push_back((insn.encoding >> 24) & 0xFF);

            return true;
        }

    } // namespace Arm64

// ============================================================================
// Common Utilities
// ============================================================================

    namespace AsmUtils {

        uint32_t readInstruction(feora_addr_t address, size_t size) {
            if (size == 2) {
                return *reinterpret_cast<uint16_t*>(address);
            } else {
                return *reinterpret_cast<uint32_t*>(address);
            }
        }

        bool writeInstruction(feora_addr_t address, uint32_t encoding, size_t size) {
            if (size == 2) {
                *reinterpret_cast<uint16_t*>(address) = static_cast<uint16_t>(encoding);
            } else {
                *reinterpret_cast<uint32_t*>(address) = encoding;
            }
            return true;
        }

        std::vector<byte_t> backupInstructions(feora_addr_t address, size_t count) {
            std::vector<byte_t> backup(count);
            std::memcpy(backup.data(), reinterpret_cast<void*>(address), count);
            return backup;
        }

        bool restoreInstructions(feora_addr_t address, const std::vector<byte_t>& data) {
            std::memcpy(reinterpret_cast<void*>(address), data.data(), data.size());
            return true;
        }

        size_t calculateBackupSize(feora_addr_t address, size_t minSize) {
            size_t totalSize = 0;
            feora_addr_t currentAddr = address;

#ifdef FEORA_ARCH_ARM64
            // ARM64: always 4-byte instructions
    while (totalSize < minSize) {
        totalSize += 4;
        currentAddr += 4;
    }
#else
            // ARM32: variable size
            while (totalSize < minSize) {
                size_t insnSize = Arm32::getInstructionSize(currentAddr);
                totalSize += insnSize;
                currentAddr += insnSize;
            }
#endif

            return totalSize;
        }

        std::string disassemble(feora_addr_t address, size_t count) {
            std::stringstream ss;

            for (size_t i = 0; i < count; i++) {
#ifdef FEORA_ARCH_ARM64
                uint32_t insn = *reinterpret_cast<uint32_t*>(address);
        ss << std::hex << std::setw(8) << std::setfill('0') << insn;
        address += 4;
#else
                size_t size = Arm32::getInstructionSize(address);
                if (size == 2) {
                    uint16_t insn = *reinterpret_cast<uint16_t*>(address);
                    ss << std::hex << std::setw(4) << std::setfill('0') << insn;
                } else {
                    uint32_t insn = *reinterpret_cast<uint32_t*>(address);
                    ss << std::hex << std::setw(8) << std::setfill('0') << insn;
                }
                address += size;
#endif
                if (i < count - 1) ss << " ";
            }

            return ss.str();
        }

    } // namespace AsmUtils

// ============================================================================
// Instruction Predicates
// ============================================================================

    namespace Predicates {

// ARM32 Thumb
        bool isThumb16(uint16_t encoding) {
            return (encoding & 0xE000) != 0xE000 || (encoding & 0xF800) == 0xE000;
        }

        bool isThumb32(uint16_t firstHalf) {
            return (firstHalf & 0xE000) == 0xE000 && (firstHalf & 0xF800) != 0xE000;
        }

        bool isThumbBranch(uint32_t encoding) {
            // B.W or BL
            uint16_t firstHalf = (encoding >> 16) & 0xFFFF;
            return (firstHalf & 0xF800) == 0xF000;
        }

        bool isThumbConditionalBranch(uint32_t encoding) {
            return (encoding & 0xF000) == 0xD000 && (encoding & 0x0F00) != 0x0F00;
        }

        bool isThumbLoadPc(uint32_t encoding) {
            return (encoding & 0xF800) == 0x4800; // LDR Rd, [PC, #imm]
        }

// ARM32 ARM mode
        bool isArmBranch(uint32_t encoding) {
            return (encoding & 0x0F000000) == 0x0A000000; // B or BL
        }

        bool isArmConditionalBranch(uint32_t encoding) {
            return (encoding & 0xF0000000) != 0xE0000000 && isArmBranch(encoding);
        }

        bool isArmLoadPc(uint32_t encoding) {
            return (encoding & 0x0FFF0000) == 0x059F0000; // LDR PC, [PC, #imm]
        }

// ARM64
        bool isArm64Branch(uint32_t encoding) {
            return (encoding & 0xFC000000) == 0x14000000 || // B
                   (encoding & 0xFC000000) == 0x94000000;   // BL
        }

        bool isArm64BranchLink(uint32_t encoding) {
            return (encoding & 0xFC000000) == 0x94000000;
        }

        bool isArm64ConditionalBranch(uint32_t encoding) {
            return (encoding & 0xFF000010) == 0x54000000; // B.cond
        }

        bool isArm64Adrp(uint32_t encoding) {
            return (encoding & 0x9F000000) == 0x90000000;
        }

        bool isArm64Ldr(uint32_t encoding) {
            return (encoding & 0x3B000000) == 0x18000000; // LDR (literal)
        }

    } // namespace Predicates

} // namespace feora