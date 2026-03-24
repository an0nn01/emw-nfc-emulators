cmake_minimum_required(VERSION 3.16)
project(emv_nfc C)

add_library(emv_nfc INTERFACE)

target_sources(emv_nfc INTERFACE
    emw-nfc.c
)

target_include_directories(emv_nfc INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)