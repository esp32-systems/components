# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      library.cmake
#       Purpose :   An emulator's library, as an ESP-IDF component, for the board.
#       Date :      1st January 2027
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       An emulator's source/components/CMakeLists.txt sets LIBDIR (where it is) and includes this. It can set,
#       before that, LIBRARY_EXTRA_SOURCES, and LIBRARY_REQUIRES if it needs other parts of ESP-IDF. What is for
#       some of its own files, such as compiler options, goes after it.
#
set(CPU_DEBUGGER "$ENV{CPU_DEBUGGER}")                                              # From board.make : ON or OFF.
include(${LIBDIR}/parts.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/parts.cmake)
#
#       TinyUSB's USB host, built with our tusb_config.h (usb/include).
#
set(TINYUSB_VERSION 32aa284d645c0ec6645e3f3f4d79d47fbe5e1e45)
include(${CMAKE_CURRENT_LIST_DIR}/download.cmake)
repository_download(TINYUSB_DIR tinyusb https://github.com/hathach/tinyusb.git ${TINYUSB_VERSION})
set(TINYUSB_SRC ${TINYUSB_DIR}/src)
list(APPEND LIBRARY_SOURCES ${LIBRARY_EXTRA_SOURCES}
    ${TINYUSB_SRC}/tusb.c
    ${TINYUSB_SRC}/common/tusb_fifo.c
    ${TINYUSB_SRC}/host/usbh.c
    ${TINYUSB_SRC}/host/hub.c
    ${TINYUSB_SRC}/class/hid/hid_host.c
    ${TINYUSB_SRC}/class/msc/msc_host.c
    ${TINYUSB_SRC}/portable/synopsys/dwc2/hcd_dwc2.c
    ${TINYUSB_SRC}/portable/synopsys/dwc2/dwc2_common.c
)

if (NOT DEFINED LIBRARY_REQUIRES)
    set(LIBRARY_REQUIRES pthread lwip esp_eth esp_netif esp_event esp_http_client mbedtls esp_timer esp_driver_usb_serial_jtag
        esp_driver_i2c esp_driver_gpio esp_lcd esp_hw_support esp_mm heap usb esp_driver_i2s esp_driver_gptimer esp_codec_dev
        fatfs sdmmc esp_driver_sdmmc esp_driver_ppa)
endif()
idf_component_register(
    SRCS ${LIBRARY_SOURCES}
    INCLUDE_DIRS ${LIBDIR}/include ${LIBRARY_PART_INCLUDES} ${LIBRARY_DEBUGGER_DIR} ${TINYUSB_SRC}
    LDFRAGMENTS ${LIBDIR}/linker.lf                                                 # (See there : the CPU clock switch.)
    REQUIRES ${LIBRARY_REQUIRES}
)

target_compile_definitions(${COMPONENT_LIB} PUBLIC DEBUG ${LIBRARY_DEFINITIONS})
if (CPU_DEBUGGER STREQUAL "ON")
    target_compile_definitions(${COMPONENT_LIB} PUBLIC CPU_DEBUGGER)
endif()
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wno-unused-variable -Wno-unused-function -Wno-char-subscripts)
#
#       commit.h (BUILD_COMMIT, the git commit), written at every build : see commit.cmake.
#
set(COMMIT_HEADER ${CMAKE_BINARY_DIR}/generated/commit.h)
set(COMMIT_COMMAND ${CMAKE_COMMAND} -DSOURCE=${LIBDIR}/../..
                   -DOUTPUT=${COMMIT_HEADER} -P ${CMAKE_CURRENT_LIST_DIR}/commit.cmake)
execute_process(COMMAND ${COMMIT_COMMAND})
add_custom_target(build_commit ALL COMMAND ${COMMIT_COMMAND} BYPRODUCTS ${COMMIT_HEADER})
add_dependencies(${COMPONENT_LIB} build_commit)
target_include_directories(${COMPONENT_LIB} PRIVATE ${CMAKE_BINARY_DIR}/generated)
