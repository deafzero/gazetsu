cmake_minimum_required(VERSION 4.0)


project(Saka)

# Include directories
include_directories(
        ${CMAKE_SOURCE_DIR}/Feora/include
        ${CMAKE_SOURCE_DIR}/Feora/src/arch
        ${CMAKE_SOURCE_DIR}/Feora/src/core
        ${CMAKE_SOURCE_DIR}/Feora/src/utils
)

# Feora source files
set(FEORA_SOURCES
        Feora/src/core/Feora.cpp
        Feora/src/core/SymbolResolver.cpp
        Feora/src/core/TrampolineManager.cpp
        Feora/src/arch/ArmAssembler.cpp
        Feora/src/utils/Logger.cpp
        # Arm32Hook.cpp dan Arm64Hook.cpp sudah di-include di Feora.cpp
)
# Detect Android ABI and force define architecture
if(ANDROID_ABI STREQUAL "arm64-v8a")
    add_definitions(-DFEORA_ARCH_ARM64)
    message(STATUS "Forcing ARM64 architecture")
elseif(ANDROID_ABI STREQUAL "armeabi-v7a")
    add_definitions(-DFEORA_ARCH_ARM32)
    message(STATUS "Forcing ARM32 architecture")
else()
    message(FATAL_ERROR "Unsupported Android ABI: ${ANDROID_ABI}")
endif()

add_library(gazetsu SHARED main.cpp ${FEORA_SOURCES})

target_link_libraries(gazetsu log)

