/**
 * Feora - Advanced Android Native Hooking Library
 *
 * SymbolResolver.h - ELF parsing and symbol resolution
 *
 * Copyright (c) 2025 Feora Project
 * This is free and unencumbered software released into the public domain.
 */

#ifndef FEORA_SYMBOL_RESOLVER_H
#define FEORA_SYMBOL_RESOLVER_H

#include "Types.h"
#include "Config.h"
#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <memory>
#include <elf.h>
#include <link.h>

namespace feora {

/**
 * Library information
 */
    struct LibraryInfo {
        std::string name;               // Library name (e.g., "libil2cpp.so")
        std::string path;               // Full path
        feora_addr_t baseAddress;       // Load address
        size_t size;                    // Library size
        bool isLoaded;                  // Is currently loaded?
        bool hasSymbols;                // Has symbol table?

        LibraryInfo()
                : baseAddress(0)
                , size(0)
                , isLoaded(false)
                , hasSymbols(false)
        {}
    };

/**
 * Symbol cache entry
 */
    struct SymbolCacheEntry {
        std::string symbolName;
        feora_addr_t address;
        uint64_t timestamp;             // For LRU eviction

        SymbolCacheEntry()
                : address(0)
                , timestamp(0)
        {}
    };

/**
 * ELF section info
 */
    struct ElfSection {
        std::string name;
        feora_addr_t address;
        size_t size;
        uint32_t type;

        ElfSection()
                : address(0)
                , size(0)
                , type(0)
        {}
    };

/**
 * SymbolResolver - Resolves symbols from ELF libraries
 *
 * Features:
 * - Parse ELF headers and symbol tables
 * - Support for stripped libraries (pattern scanning fallback)
 * - Symbol caching untuk performance
 * - Library loading detection
 * - Thread-safe operations
 */
    class SymbolResolver {
    public:
        /**
         * Get singleton instance
         */
        static SymbolResolver& getInstance();

        /**
         * Find symbol address in library
         *
         * @param libName Library name (e.g., "libil2cpp.so")
         * @param symbolName Symbol name
         * @return Symbol address or 0 if not found
         */
        feora_addr_t findSymbol(const char* libName, const char* symbolName);

        /**
         * Get library base address
         *
         * @param libName Library name
         * @return Base address or 0 if not loaded
         */
        feora_addr_t getLibraryBase(const char* libName);

        /**
         * Get library info
         *
         * @param libName Library name
         * @return Library info or nullptr if not found
         */
        std::shared_ptr<LibraryInfo> getLibraryInfo(const char* libName);

        /**
         * Check if library is loaded
         *
         * @param libName Library name
         * @return true if loaded
         */
        bool isLibraryLoaded(const char* libName);

        /**
         * Wait for library to load
         *
         * @param libName Library name
         * @param timeoutMs Timeout in milliseconds
         * @return true if library loaded within timeout
         */
        bool waitForLibrary(const char* libName, int timeoutMs = FEORA_DEFAULT_TIMEOUT_MS);

        /**
         * Refresh library list (re-parse /proc/self/maps)
         */
        void refreshLibraries();

        /**
         * Get all loaded libraries
         */
        std::vector<std::shared_ptr<LibraryInfo>> getLoadedLibraries();

        /**
         * Clear symbol cache
         */
        void clearCache();

        /**
         * Enable/disable symbol caching
         */
        void setCachingEnabled(bool enabled);

    private:
        SymbolResolver();
        ~SymbolResolver();

        // Prevent copy
        SymbolResolver(const SymbolResolver&) = delete;
        SymbolResolver& operator=(const SymbolResolver&) = delete;

        /**
         * Parse /proc/self/maps to get loaded libraries
         */
        void parseMemoryMaps();

        /**
         * Parse ELF file
         */
        bool parseElfFile(const std::string& path, LibraryInfo* info);

        /**
         * Find symbol in ELF symbol table
         */
        feora_addr_t findSymbolInElf(
                const std::string& path,
                const char* symbolName,
                feora_addr_t baseAddress
        );

        /**
         * Parse ELF symbol table (.symtab)
         */
        feora_addr_t parseSymbolTable(
                const uint8_t* elfData,
                size_t elfSize,
                const char* symbolName,
                feora_addr_t baseAddress
        );

        /**
         * Parse dynamic symbol table (.dynsym)
         */
        feora_addr_t parseDynamicSymbols(
                const uint8_t* elfData,
                size_t elfSize,
                const char* symbolName,
                feora_addr_t baseAddress
        );

        /**
         * Get section by name
         */
        bool getSection(
                const uint8_t* elfData,
                size_t elfSize,
                const char* sectionName,
                ElfSection* outSection
        );

        /**
         * Get string from string table
         */
        const char* getStringFromTable(
                const uint8_t* elfData,
                size_t strTabOffset,
                size_t strOffset
        );

        /**
         * Check symbol cache
         */
        feora_addr_t checkCache(const std::string& key);

        /**
         * Add to symbol cache
         */
        void addToCache(const std::string& key, feora_addr_t address);

        /**
         * Generate cache key
         */
        std::string makeCacheKey(const char* libName, const char* symbolName) const;

        /**
         * dlopen/dlsym fallback
         */
        feora_addr_t findSymbolViaDlsym(const char* libName, const char* symbolName);

        /**
         * Pattern scanning fallback (untuk stripped libraries)
         */
        feora_addr_t findSymbolByPattern(
                const char* libName,
                const uint8_t* pattern,
                size_t patternSize
        );

    private:
        std::map<std::string, std::shared_ptr<LibraryInfo>> m_libraries;
        std::map<std::string, SymbolCacheEntry> m_symbolCache;
        mutable std::mutex m_mutex;
        bool m_cachingEnabled;
        uint64_t m_cacheTimestamp;

        // Cache statistics
        size_t m_cacheHits;
        size_t m_cacheMisses;
    };

/**
 * Helper functions untuk ELF parsing
 */
    namespace ElfHelper {
        /**
         * Validate ELF header
         */
        bool isValidElfHeader(const uint8_t* data, size_t size);

        /**
         * Get ELF class (32-bit or 64-bit)
         */
        int getElfClass(const uint8_t* data);

        /**
         * Check if ELF is for current architecture
         */
        bool isCompatibleArch(const uint8_t* data);

        /**
         * Read file into memory
         */
        std::vector<uint8_t> readFile(const std::string& path);

        /**
         * Map file into memory (mmap)
         */
        void* mapFile(const std::string& path, size_t* outSize);

        /**
         * Unmap file
         */
        void unmapFile(void* addr, size_t size);
    }

/**
 * Library loader callback - untuk detect saat library loaded
 */
    class LibraryLoadCallback {
    public:
        using CallbackFunc = std::function<void(const char* libName)>;

        /**
         * Register callback
         */
        static void registerCallback(const char* libName, CallbackFunc callback);

        /**
         * Unregister callback
         */
        static void unregisterCallback(const char* libName);

        /**
         * Notify library loaded
         */
        static void notifyLoaded(const char* libName);

    private:
        static std::map<std::string, std::vector<CallbackFunc>> s_callbacks;
        static std::mutex s_mutex;
    };

} // namespace feora

#endif // FEORA_SYMBOL_RESOLVER_H