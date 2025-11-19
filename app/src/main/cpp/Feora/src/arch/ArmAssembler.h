/**
 * Feora - Advanced Android Native Hooking Library
 *
 * ArmAssembler.h - ARM instruction encoding/decoding utilities
 *
 * Copyright (c) 2025 Feora Project
 * This is free and unencumbered software released into the public domain.
 */

#ifndef FEORA_ARM_ASSEMBLER_H
#define FEORA_ARM_ASSEMBLER_H

#include "Types.h"
#include "Config.h"
#include <vector>
#include <cstdint>

namespace feora {

/**
 * Instruction info
 */
    struct InstructionInfo {
        feora_addr_t address;           // Instruction address
        uint32_t encoding;              // Raw encoding
        size_t size;                    // Instruction size (2/4 bytes)
        InstructionSet type;            // ARM/Thumb/AArch64
        bool isPcRelative;              // Uses PC-relative addressing
        int64_t pcOffset;               // PC offset if PC-relative

        InstructionInfo()
                : address(0)
                , encoding(0)
                , size(0)
                , type(InstructionSet::UNKNOWN)
                , isPcRelative(false)
                , pcOffset(0)
        {}
    };

/**
 * ARM32 utilities
 */
    namespace Arm32 {
        /**
         * Detect instruction set (ARM or Thumb)
         */
        InstructionSet detectInstructionSet(feora_addr_t address);

        /**
         * Get instruction size at address
         */
        size_t getInstructionSize(feora_addr_t address);

        /**
         * Decode instruction
         */
        bool decodeInstruction(feora_addr_t address, InstructionInfo* info);

        /**
         * Check if instruction is PC-relative
         */
        bool isPcRelative(uint32_t encoding, InstructionSet type);

        /**
         * Calculate minimum bytes needed for hook
         */
        size_t calculateHookSize(feora_addr_t address);

        /**
         * Encode Thumb branch (B instruction)
         * Format: B <offset>
         */
        uint32_t encodeThumbBranch(int32_t offset);

        /**
         * Encode Thumb LDR PC
         * Format: LDR PC, [PC, #offset]
         */
        uint32_t encodeThumbLdrPc(int32_t offset);

        /**
         * Encode ARM branch (B instruction)
         * Format: B <offset>
         */
        uint32_t encodeArmBranch(int32_t offset);

        /**
         * Encode ARM LDR PC
         * Format: LDR PC, [PC, #offset]
         */
        uint32_t encodeArmLdrPc(int32_t offset);

        /**
         * Build trampoline for Thumb mode
         */
        std::vector<byte_t> buildThumbTrampoline(
                feora_addr_t hookAddr,
                const std::vector<byte_t>& originalInstructions,
                feora_addr_t returnAddr
        );

        /**
         * Build trampoline for ARM mode
         */
        std::vector<byte_t> buildArmTrampoline(
                feora_addr_t hookAddr,
                const std::vector<byte_t>& originalInstructions,
                feora_addr_t returnAddr
        );

        /**
         * Relocate PC-relative instructions
         */
        bool relocateInstruction(
                const InstructionInfo& insn,
                feora_addr_t newAddress,
                std::vector<byte_t>* output
        );
    }

/**
 * ARM64 utilities
 */
    namespace Arm64 {
        /**
         * Get instruction size (always 4 for ARM64)
         */
        inline size_t getInstructionSize(feora_addr_t address) {
            FEORA_UNUSED(address);
            return 4;
        }

        /**
         * Decode instruction
         */
        bool decodeInstruction(feora_addr_t address, InstructionInfo* info);

        /**
         * Check if instruction is PC-relative
         */
        bool isPcRelative(uint32_t encoding);

        /**
         * Calculate minimum bytes needed for hook
         */
        size_t calculateHookSize(feora_addr_t address);

        /**
         * Encode branch (B instruction)
         * Format: B <offset>
         */
        uint32_t encodeBranch(int32_t offset);

        /**
         * Encode branch register (BR instruction)
         * Format: BR Xn
         */
        uint32_t encodeBranchRegister(uint8_t reg);

        /**
         * Encode LDR literal
         * Format: LDR Xn, #offset
         */
        uint32_t encodeLdrLiteral(uint8_t reg, int32_t offset);

        /**
         * Build trampoline
         */
        std::vector<byte_t> buildTrampoline(
                feora_addr_t hookAddr,
                const std::vector<byte_t>& originalInstructions,
                feora_addr_t returnAddr
        );

        /**
         * Relocate PC-relative instructions
         */
        bool relocateInstruction(
                const InstructionInfo& insn,
                feora_addr_t newAddress,
                std::vector<byte_t>* output
        );

        /**
         * Check if branch is in range (±128MB)
         */
        inline bool isBranchInRange(feora_addr_t from, feora_addr_t to) {
            return isInBranchRange(from, to);
        }
    }

/**
 * Common utilities
 */
    namespace AsmUtils {
        /**
         * Read instruction at address
         */
        uint32_t readInstruction(feora_addr_t address, size_t size);

        /**
         * Write instruction at address
         */
        bool writeInstruction(feora_addr_t address, uint32_t encoding, size_t size);

        /**
         * Backup instructions
         */
        std::vector<byte_t> backupInstructions(feora_addr_t address, size_t count);

        /**
         * Restore instructions
         */
        bool restoreInstructions(feora_addr_t address, const std::vector<byte_t>& data);

        /**
         * Calculate required bytes to backup
         */
        size_t calculateBackupSize(feora_addr_t address, size_t minSize);

        /**
         * Disassemble instructions (for debugging)
         */
        std::string disassemble(feora_addr_t address, size_t count);
    }

/**
 * Instruction predicates
 */
    namespace Predicates {
        // ARM32 Thumb predicates
        bool isThumb16(uint16_t encoding);
        bool isThumb32(uint16_t firstHalf);
        bool isThumbBranch(uint32_t encoding);
        bool isThumbConditionalBranch(uint32_t encoding);
        bool isThumbLoadPc(uint32_t encoding);

        // ARM32 ARM predicates
        bool isArmBranch(uint32_t encoding);
        bool isArmConditionalBranch(uint32_t encoding);
        bool isArmLoadPc(uint32_t encoding);

        // ARM64 predicates
        bool isArm64Branch(uint32_t encoding);
        bool isArm64BranchLink(uint32_t encoding);
        bool isArm64ConditionalBranch(uint32_t encoding);
        bool isArm64Adrp(uint32_t encoding);
        bool isArm64Ldr(uint32_t encoding);
    }

} // namespace feora

#endif // FEORA_ARM_ASSEMBLER_H