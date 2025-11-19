/**
 * Feora - Advanced Android Native Hooking Library
 *
 * SymbolResolver.cpp - Symbol resolution implementation
 *
 * Copyright (c) 2025 Feora Project
 * This is free and unencumbered software released into the public domain.
 */

#include "Config.h"   // ← TAMBAHKAN INI
#include "SymbolResolver.h"
#include "Logger.h"
// ... rest of includes
#include <fstream>
#include <sstream>
#include <algorithm>
#include <chrono>
#include <thread>
#include <dlfcn.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>

namespace feora {

// ============================================================================
// Singleton Implementation
// ============================================================================

    SymbolResolver& SymbolResolver::getInstance() {
        static SymbolResolver instance;
        return instance;
    }

// ============================================================================
// Constructor / Destructor
// ============================================================================

    SymbolResolver::SymbolResolver()
            : m_cachingEnabled(FEORA_ENABLE_SYMBOL_CACHE)
            , m_cacheTimestamp(0)
            , m_cacheHits(0)
            , m_cacheMisses(0)
    {
        FEORA_LOG_INFO("SymbolResolver initialized");
        refreshLibraries();
    }

    SymbolResolver::~SymbolResolver() {
        FEORA_LOG_INFO("SymbolResolver destroyed (cache hits: %zu, misses: %zu)",
                       m_cacheHits, m_cacheMisses);
    }

// ============================================================================
// Public API - Symbol Finding
// ============================================================================

    feora_addr_t SymbolResolver::findSymbol(const char* libName, const char* symbolName) {
        if (!libName || !symbolName) {
            return 0;
        }

        std::lock_guard<std::mutex> lock(m_mutex);

        FEORA_LOG_DEBUG("Finding symbol: %s in %s", symbolName, libName);

        // Check cache first
        if (m_cachingEnabled) {
            std::string cacheKey = makeCacheKey(libName, symbolName);
            feora_addr_t cached = checkCache(cacheKey);
            if (cached != 0) {
                m_cacheHits++;
                FEORA_LOG_TRACE("Cache hit for %s::%s", libName, symbolName);
                return cached;
            }
            m_cacheMisses++;
        }

        // Get library info
        auto it = m_libraries.find(libName);
        if (it == m_libraries.end()) {
            // Try to refresh and find again
            parseMemoryMaps();
            it = m_libraries.find(libName);

            if (it == m_libraries.end()) {
                FEORA_LOG_ERROR("Library not found: %s", libName);
                return 0;
            }
        }

        auto& lib = it->second;

        if (!lib->isLoaded) {
            FEORA_LOG_ERROR("Library not loaded: %s", libName);
            return 0;
        }

        feora_addr_t address = 0;

        // Try ELF symbol table
        if (lib->hasSymbols) {
            address = findSymbolInElf(lib->path, symbolName, lib->baseAddress);
        }

        // Fallback: dlsym
        if (address == 0) {
            FEORA_LOG_DEBUG("Symbol not found in ELF, trying dlsym...");
            address = findSymbolViaDlsym(libName, symbolName);
        }

        // Add to cache
        if (address != 0 && m_cachingEnabled) {
            std::string cacheKey = makeCacheKey(libName, symbolName);
            addToCache(cacheKey, address);
            FEORA_LOG_INFO("Symbol found: %s::%s = 0x%lx",
                           libName, symbolName, (unsigned long)address);
        } else {
            FEORA_LOG_WARNING("Symbol not found: %s::%s", libName, symbolName);
        }

        return address;
    }

    feora_addr_t SymbolResolver::getLibraryBase(const char* libName) {
        if (!libName) {
            return 0;
        }

        std::lock_guard<std::mutex> lock(m_mutex);

        auto it = m_libraries.find(libName);
        if (it != m_libraries.end()) {
            return it->second->baseAddress;
        }

        return 0;
    }

    std::shared_ptr<LibraryInfo> SymbolResolver::getLibraryInfo(const char* libName) {
        if (!libName) {
            return nullptr;
        }

        std::lock_guard<std::mutex> lock(m_mutex);

        auto it = m_libraries.find(libName);
        if (it != m_libraries.end()) {
            return it->second;
        }

        return nullptr;
    }

    bool SymbolResolver::isLibraryLoaded(const char* libName) {
        return getLibraryBase(libName) != 0;
    }

// ============================================================================
// Public API - Wait for Library
// ============================================================================

    bool SymbolResolver::waitForLibrary(const char* libName, int timeoutMs) {
        if (!libName) {
            return false;
        }

        FEORA_LOG_INFO("Waiting for library: %s (timeout: %dms)", libName, timeoutMs);

        auto startTime = std::chrono::steady_clock::now();
        int iterations = 0;

        while (iterations < FEORA_MAX_WAIT_ITERATIONS) {
            // Check if library is loaded
            refreshLibraries();

            if (isLibraryLoaded(libName)) {
                FEORA_LOG_INFO("Library loaded: %s (waited %d iterations)",
                               libName, iterations);
                return true;
            }

            // Check timeout
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - startTime
            ).count();

            if (elapsed >= timeoutMs) {
                FEORA_LOG_ERROR("Timeout waiting for library: %s", libName);
                return false;
            }

            // Sleep and retry
            std::this_thread::sleep_for(std::chrono::milliseconds(FEORA_WAIT_SLEEP_MS));
            iterations++;
        }

        FEORA_LOG_ERROR("Max iterations reached waiting for library: %s", libName);
        return false;
    }

// ============================================================================
// Public API - Library Management
// ============================================================================

    void SymbolResolver::refreshLibraries() {
        std::lock_guard<std::mutex> lock(m_mutex);
        parseMemoryMaps();
    }

    std::vector<std::shared_ptr<LibraryInfo>> SymbolResolver::getLoadedLibraries() {
        std::lock_guard<std::mutex> lock(m_mutex);

        std::vector<std::shared_ptr<LibraryInfo>> result;
        result.reserve(m_libraries.size());

        for (auto& pair : m_libraries) {
            result.push_back(pair.second);
        }

        return result;
    }

// ============================================================================
// Public API - Cache Management
// ============================================================================

    void SymbolResolver::clearCache() {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_symbolCache.clear();
        FEORA_LOG_INFO("Symbol cache cleared");
    }

    void SymbolResolver::setCachingEnabled(bool enabled) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_cachingEnabled = enabled;
        FEORA_LOG_INFO("Symbol caching %s", enabled ? "enabled" : "disabled");
    }

// ============================================================================
// Private - Memory Maps Parsing
// ============================================================================

    void SymbolResolver::parseMemoryMaps() {
        std::ifstream maps("/proc/self/maps");
        if (!maps.is_open()) {
            FEORA_LOG_ERROR("Failed to open /proc/self/maps");
            return;
        }

        std::string line;
        while (std::getline(maps, line)) {
            // Parse: address perms offset dev inode pathname
            std::istringstream iss(line);

            std::string addrRange, perms, offset, dev, inode, pathname;
            iss >> addrRange >> perms >> offset >> dev >> inode;
            std::getline(iss, pathname);

            // Trim pathname
            pathname.erase(0, pathname.find_first_not_of(" \t"));

            if (pathname.empty() || pathname[0] != '/') {
                continue; // Skip non-file mappings
            }

            // Only process executable segments
            if (perms.find('x') == std::string::npos) {
                continue;
            }

            // Parse address range
            size_t dashPos = addrRange.find('-');
            if (dashPos == std::string::npos) {
                continue;
            }

            feora_addr_t start = std::stoull(addrRange.substr(0, dashPos), nullptr, 16);
            feora_addr_t end = std::stoull(addrRange.substr(dashPos + 1), nullptr, 16);

            // Extract library name
            size_t lastSlash = pathname.find_last_of('/');
            std::string libName = (lastSlash != std::string::npos)
                                  ? pathname.substr(lastSlash + 1)
                                  : pathname;

            // Check if already tracked
            auto it = m_libraries.find(libName);
            if (it == m_libraries.end()) {
                // New library
                auto info = std::make_shared<LibraryInfo>();
                info->name = libName;
                info->path = pathname;
                info->baseAddress = start;
                info->size = end - start;
                info->isLoaded = true;

                // Check if has symbols
                parseElfFile(pathname, info.get());

                m_libraries[libName] = info;

                FEORA_LOG_DEBUG("Found library: %s at 0x%lx (size=%zu, symbols=%d)",
                                libName.c_str(), (unsigned long)start, info->size, info->hasSymbols);

                // Notify callbacks
                LibraryLoadCallback::notifyLoaded(libName.c_str());
            }
        }
    }

// ============================================================================
// Private - ELF Parsing
// ============================================================================

    bool SymbolResolver::parseElfFile(const std::string& path, LibraryInfo* info) {
        auto elfData = ElfHelper::readFile(path);
        if (elfData.empty()) {
            return false;
        }

        if (!ElfHelper::isValidElfHeader(elfData.data(), elfData.size())) {
            return false;
        }

        if (!ElfHelper::isCompatibleArch(elfData.data())) {
            FEORA_LOG_WARNING("Incompatible architecture: %s", path.c_str());
            return false;
        }

        // Check for symbol tables
        ElfSection symtabSection, dynsymSection;
        bool hasSymtab = getSection(elfData.data(), elfData.size(), ".symtab", &symtabSection);
        bool hasDynsym = getSection(elfData.data(), elfData.size(), ".dynsym", &dynsymSection);

        info->hasSymbols = hasSymtab || hasDynsym;

        return true;
    }

    feora_addr_t SymbolResolver::findSymbolInElf(
            const std::string& path,
            const char* symbolName,
            feora_addr_t baseAddress
    ) {
        auto elfData = ElfHelper::readFile(path);
        if (elfData.empty()) {
            return 0;
        }

        // Try .dynsym first (usually available in stripped binaries)
        feora_addr_t addr = parseDynamicSymbols(
                elfData.data(),
                elfData.size(),
                symbolName,
                baseAddress
        );

        if (addr != 0) {
            return addr;
        }

        // Try .symtab (only in non-stripped binaries)
        addr = parseSymbolTable(
                elfData.data(),
                elfData.size(),
                symbolName,
                baseAddress
        );

        return addr;
    }

    feora_addr_t SymbolResolver::parseSymbolTable(
            const uint8_t* elfData,
            size_t elfSize,
            const char* symbolName,
            feora_addr_t baseAddress
    ) {
        ElfSection symtabSection, strtabSection;

        if (!getSection(elfData, elfSize, ".symtab", &symtabSection)) {
            return 0;
        }

        if (!getSection(elfData, elfSize, ".strtab", &strtabSection)) {
            return 0;
        }

#ifdef FEORA_ARCH_ARM64
        const Elf64_Sym* symbols = reinterpret_cast<const Elf64_Sym*>(
        elfData + symtabSection.address
    );
    size_t numSymbols = symtabSection.size / sizeof(Elf64_Sym);
#else
        const Elf32_Sym* symbols = reinterpret_cast<const Elf32_Sym*>(
                elfData + symtabSection.address
        );
        size_t numSymbols = symtabSection.size / sizeof(Elf32_Sym);
#endif

        for (size_t i = 0; i < numSymbols; i++) {
            const char* name = getStringFromTable(
                    elfData,
                    strtabSection.address,
                    symbols[i].st_name
            );

            if (name && strcmp(name, symbolName) == 0) {
                feora_addr_t addr = baseAddress + symbols[i].st_value;
                FEORA_LOG_TRACE("Found in .symtab: %s = 0x%lx",
                                symbolName, (unsigned long)addr);
                return addr;
            }
        }

        return 0;
    }

    feora_addr_t SymbolResolver::parseDynamicSymbols(
            const uint8_t* elfData,
            size_t elfSize,
            const char* symbolName,
            feora_addr_t baseAddress
    ) {
        ElfSection dynsymSection, dynstrSection;

        if (!getSection(elfData, elfSize, ".dynsym", &dynsymSection)) {
            return 0;
        }

        if (!getSection(elfData, elfSize, ".dynstr", &dynstrSection)) {
            return 0;
        }

#ifdef FEORA_ARCH_ARM64
        const Elf64_Sym* symbols = reinterpret_cast<const Elf64_Sym*>(
        elfData + dynsymSection.address
    );
    size_t numSymbols = dynsymSection.size / sizeof(Elf64_Sym);
#else
        const Elf32_Sym* symbols = reinterpret_cast<const Elf32_Sym*>(
                elfData + dynsymSection.address
        );
        size_t numSymbols = dynsymSection.size / sizeof(Elf32_Sym);
#endif

        for (size_t i = 0; i < numSymbols; i++) {
            const char* name = getStringFromTable(
                    elfData,
                    dynstrSection.address,
                    symbols[i].st_name
            );

            if (name && strcmp(name, symbolName) == 0) {
                feora_addr_t addr = baseAddress + symbols[i].st_value;
                FEORA_LOG_TRACE("Found in .dynsym: %s = 0x%lx",
                                symbolName, (unsigned long)addr);
                return addr;
            }
        }

        return 0;
    }

    bool SymbolResolver::getSection(
            const uint8_t* elfData,
            size_t elfSize,
            const char* sectionName,
            ElfSection* outSection
    ) {
#ifdef FEORA_ARCH_ARM64
        const Elf64_Ehdr* ehdr = reinterpret_cast<const Elf64_Ehdr*>(elfData);
    const Elf64_Shdr* shdr = reinterpret_cast<const Elf64_Shdr*>(
        elfData + ehdr->e_shoff
    );

    // Get section header string table
    const Elf64_Shdr* shstrtab = &shdr[ehdr->e_shstrndx];
    const char* shstrtabData = reinterpret_cast<const char*>(
        elfData + shstrtab->sh_offset
    );

    // Find section
    for (int i = 0; i < ehdr->e_shnum; i++) {
        const char* name = shstrtabData + shdr[i].sh_name;

        if (strcmp(name, sectionName) == 0) {
            outSection->name = name;
            outSection->address = shdr[i].sh_offset;
            outSection->size = shdr[i].sh_size;
            outSection->type = shdr[i].sh_type;
            return true;
        }
    }
#else
        const Elf32_Ehdr* ehdr = reinterpret_cast<const Elf32_Ehdr*>(elfData);
        const Elf32_Shdr* shdr = reinterpret_cast<const Elf32_Shdr*>(
                elfData + ehdr->e_shoff
        );

        const Elf32_Shdr* shstrtab = &shdr[ehdr->e_shstrndx];
        const char* shstrtabData = reinterpret_cast<const char*>(
                elfData + shstrtab->sh_offset
        );

        for (int i = 0; i < ehdr->e_shnum; i++) {
            const char* name = shstrtabData + shdr[i].sh_name;

            if (strcmp(name, sectionName) == 0) {
                outSection->name = name;
                outSection->address = shdr[i].sh_offset;
                outSection->size = shdr[i].sh_size;
                outSection->type = shdr[i].sh_type;
                return true;
            }
        }
#endif

        return false;
    }

    const char* SymbolResolver::getStringFromTable(
            const uint8_t* elfData,
            size_t strTabOffset,
            size_t strOffset
    ) {
        return reinterpret_cast<const char*>(elfData + strTabOffset + strOffset);
    }

// ============================================================================
// Private - Cache Management
// ============================================================================

    feora_addr_t SymbolResolver::checkCache(const std::string& key) {
        auto it = m_symbolCache.find(key);
        if (it != m_symbolCache.end()) {
            // Update timestamp (LRU)
            it->second.timestamp = ++m_cacheTimestamp;
            return it->second.address;
        }
        return 0;
    }

    void SymbolResolver::addToCache(const std::string& key, feora_addr_t address) {
        // Check cache size limit
        if (m_symbolCache.size() >= FEORA_SYMBOL_CACHE_SIZE) {
            // Evict oldest entry (LRU)
            auto oldest = m_symbolCache.begin();
            for (auto it = m_symbolCache.begin(); it != m_symbolCache.end(); ++it) {
                if (it->second.timestamp < oldest->second.timestamp) {
                    oldest = it;
                }
            }
            m_symbolCache.erase(oldest);
        }

        SymbolCacheEntry entry;
        entry.symbolName = key;
        entry.address = address;
        entry.timestamp = ++m_cacheTimestamp;

        m_symbolCache[key] = entry;
    }

    std::string SymbolResolver::makeCacheKey(
            const char* libName,
            const char* symbolName
    ) const {
        return std::string(libName) + "::" + std::string(symbolName);
    }

// ============================================================================
// Private - Fallback Methods
// ============================================================================

    feora_addr_t SymbolResolver::findSymbolViaDlsym(
            const char* libName,
            const char* symbolName
    ) {
        void* handle = dlopen(libName, RTLD_NOW);
        if (!handle) {
            FEORA_LOG_DEBUG("dlopen failed: %s", dlerror());
            return 0;
        }

        void* symbol = dlsym(handle, symbolName);
        dlclose(handle);

        if (!symbol) {
            FEORA_LOG_DEBUG("dlsym failed: %s", dlerror());
            return 0;
        }

        return reinterpret_cast<feora_addr_t>(symbol);
    }

// ============================================================================
// ElfHelper Implementation
// ============================================================================

    namespace ElfHelper {

        bool isValidElfHeader(const uint8_t* data, size_t size) {
            if (size < sizeof(Elf32_Ehdr)) {
                return false;
            }

            const unsigned char* ident = data;
            return (ident[EI_MAG0] == ELFMAG0 &&
                    ident[EI_MAG1] == ELFMAG1 &&
                    ident[EI_MAG2] == ELFMAG2 &&
                    ident[EI_MAG3] == ELFMAG3);
        }

        int getElfClass(const uint8_t* data) {
            return data[EI_CLASS];
        }

        bool isCompatibleArch(const uint8_t* data) {
            int elfClass = getElfClass(data);

#ifdef FEORA_ARCH_ARM64
            if (elfClass != ELFCLASS64) {
        return false;
    }

    const Elf64_Ehdr* ehdr = reinterpret_cast<const Elf64_Ehdr*>(data);
    return ehdr->e_machine == EM_AARCH64;
#else
            if (elfClass != ELFCLASS32) {
                return false;
            }

            const Elf32_Ehdr* ehdr = reinterpret_cast<const Elf32_Ehdr*>(data);
            return ehdr->e_machine == EM_ARM;
#endif
        }

        std::vector<uint8_t> readFile(const std::string& path) {
            std::ifstream file(path, std::ios::binary | std::ios::ate);
            if (!file) {
                return {};
            }

            size_t size = file.tellg();
            file.seekg(0);

            std::vector<uint8_t> data(size);
            file.read(reinterpret_cast<char*>(data.data()), size);

            return data;
        }

    } // namespace ElfHelper

// ============================================================================
// LibraryLoadCallback Implementation
// ============================================================================

    std::map<std::string, std::vector<LibraryLoadCallback::CallbackFunc>>
            LibraryLoadCallback::s_callbacks;
    std::mutex LibraryLoadCallback::s_mutex;

    void LibraryLoadCallback::registerCallback(const char* libName, CallbackFunc callback) {
        std::lock_guard<std::mutex> lock(s_mutex);
        s_callbacks[libName].push_back(callback);
    }

    void LibraryLoadCallback::unregisterCallback(const char* libName) {
        std::lock_guard<std::mutex> lock(s_mutex);
        s_callbacks.erase(libName);
    }

    void LibraryLoadCallback::notifyLoaded(const char* libName) {
        std::lock_guard<std::mutex> lock(s_mutex);

        auto it = s_callbacks.find(libName);
        if (it != s_callbacks.end()) {
            for (auto& callback : it->second) {
                callback(libName);
            }
        }
    }

} // namespace feora