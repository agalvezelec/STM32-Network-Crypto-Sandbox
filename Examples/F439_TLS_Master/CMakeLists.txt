cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME F439_TLS_Master)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Network configuration (see README.md). Override from the command line, e.g.:
#   cmake --preset Debug -DMB_USE_DHCP=OFF -DMB_SERVER_IP=10.0.0.5
option(MB_USE_DHCP "Obtain the IPv4 address from a DHCP server" ON)
set(MB_STATIC_IP "192.168.7.2" CACHE STRING "Static IPv4 address (used with MB_USE_DHCP=OFF)")
set(MB_STATIC_NETMASK "255.255.255.0" CACHE STRING "Static IPv4 netmask")
set(MB_STATIC_GATEWAY "192.168.7.1" CACHE STRING "Static IPv4 gateway")
set(MB_SERVER_IP "192.168.7.1" CACHE STRING "IPv4 address of the PC TLS server (Modbus slave)")
set(MB_SERVER_PORT "5000" CACHE STRING "TCP port of the PC TLS server")

# Applied to every target, the LwIP library also selects DHCP from these
add_compile_definitions(
    MB_USE_DHCP=$<BOOL:${MB_USE_DHCP}>
    MB_STATIC_IP="${MB_STATIC_IP}"
    MB_STATIC_NETMASK="${MB_STATIC_NETMASK}"
    MB_STATIC_GATEWAY="${MB_STATIC_GATEWAY}"
    MB_SERVER_IP="${MB_SERVER_IP}"
    MB_SERVER_PORT=${MB_SERVER_PORT}
)

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
    
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
${CMAKE_CURRENT_SOURCE_DIR}/MBEDTLS/Target/netconn_bio.c
${CMAKE_CURRENT_SOURCE_DIR}/MBEDTLS/Target/tls_client.c
${CMAKE_CURRENT_SOURCE_DIR}/../../MODBUS-LIB/Src/Modbus.c
${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/FreeRTOS-openocd.c
)

target_link_options(${CMAKE_PROJECT_NAME} PRIVATE
    -Wl,--undefined=uxTopUsedPriority
)



# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
        ${CMAKE_CURRENT_SOURCE_DIR}/MBEDTLS/Target
        ${CMAKE_CURRENT_SOURCE_DIR}/../../MODBUS-LIB/Inc
        ${CMAKE_CURRENT_SOURCE_DIR}/../../MODBUS-LIB/Config
    
)

# Network configuration (see README.md). Override from the command line, e.g.:
#   cmake --preset Debug -DMB_USE_DHCP=OFF -DMB_SERVER_IP=10.0.0.5
option(MB_USE_DHCP "Obtain the IPv4 address from a DHCP server" ON)
set(MB_STATIC_IP "192.168.7.2" CACHE STRING "Static IPv4 address (used with MB_USE_DHCP=OFF)")
set(MB_STATIC_NETMASK "255.255.255.0" CACHE STRING "Static IPv4 netmask")
set(MB_STATIC_GATEWAY "192.168.7.1" CACHE STRING "Static IPv4 gateway")
set(MB_SERVER_IP "192.168.7.1" CACHE STRING "IPv4 address of the PC TLS server (Modbus slave)")
set(MB_SERVER_PORT "5000" CACHE STRING "TCP port of the PC TLS server")

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)
