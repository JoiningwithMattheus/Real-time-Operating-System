cmake_minimum_required(VERSION 3.13)

# TODO: Set your project name here:
set(PROJECT rtos-project)

if (NOT DEFINED ENV{PICO_SDK_PATH})
    message("PICO_SDK_PATH not set, looking for alternative paths")
    if (EXISTS $ENV{HOME}/Pico/pico-sdk)
        set(PICO_SDK_PATH $ENV{HOME}/Pico/pico-sdk)
    elseif(EXISTS $ENV{HOME}/pico/pico-sdk)
        set(PICO_SDK_PATH $ENV{HOME}/pico/pico-sdk)
    elseif (EXISTS $ENV{HOME}/pico-sdk)
        set(PICO_SDK_PATH $ENV{HOME}/pico-sdk)
    else()
        message(FATAL_ERROR "PICO_SDK_PATH not set and SDK not found in default locations")
    endif()
    message("PICO_SDK_PATH set to ${PICO_SDK_PATH}")
else()
    set(PICO_SDK_PATH $ENV{PICO_SDK_PATH})
    message("PICO_SDK_PATH found in ENV and set to ${PICO_SDK_PATH}")
endif()

set(PICO_BOARD "pico_w")
set(ENABLE_WIFI off)

set(PICO_SDK_FETCH_FROM_GIT off)
include(pico_sdk_import.cmake)

project(${PROJECT})

pico_sdk_init()

# If the path to FreeRTOS is not provided, check it out from Git
if(NOT ENV{FREERTOS_KERNEL_PATH} AND NOT FREERTOS_KERNEL_PATH)
    set(FREERTOS_KERNEL_PATH ${CMAKE_CURRENT_SOURCE_DIR}/FreeRTOS-Kernel)
    include(FetchContent)
    FetchContent_Declare(freertos_kernel
        GIT_REPOSITORY https://github.com/FreeRTOS/FreeRTOS-Kernel.git
        GIT_TAG V11.2.0     # Use 'main' to check out the most current version
        SOURCE_DIR ${FREERTOS_KERNEL_PATH}
    )
    FetchContent_Populate(freertos_kernel)
endif()

include(FreeRTOS_Kernel_import.cmake)

add_library(freertos_config INTERFACE)
target_include_directories(freertos_config SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

add_compile_options(-Wall -Wno-format -Wno-unused-function -Wno-maybe-uninitialized)

set(COMMON_LIBS
    pico_stdlib
    pico_rand
    hardware_gpio
    pico_multicore
    freertos_config
    FreeRTOS-Kernel
    FreeRTOS-Kernel-Heap3
)

file(GLOB TEMPLATE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/templates/*.c")

foreach(TEMPLATE_SOURCE IN LISTS TEMPLATE_SOURCES)
    get_filename_component(TEMPLATE_TARGET "${TEMPLATE_SOURCE}" NAME_WE)

    add_executable(${TEMPLATE_TARGET} ${TEMPLATE_SOURCE})
    target_link_libraries(${TEMPLATE_TARGET} PRIVATE ${COMMON_LIBS})

    pico_add_extra_outputs(${TEMPLATE_TARGET})
    pico_enable_stdio_usb(${TEMPLATE_TARGET} 1)
    pico_enable_stdio_uart(${TEMPLATE_TARGET} 0)

    if (${ENABLE_WIFI} AND PICO_CYW43_SUPPORTED)
        target_compile_definitions(${TEMPLATE_TARGET} PRIVATE WIFI)
        target_link_libraries(${TEMPLATE_TARGET} PRIVATE pico_cyw43_arch_none)
    endif ()
endforeach()

# Optional philosophers mode override for the app4-philosophers target.
# set(PHILO_MODE "PHILO_MODE_ASYMMETRIC" CACHE STRING "Dining philosophers mode")
# target_compile_definitions(app4-philosophers PRIVATE PHILO_MODE=${PHILO_MODE})
