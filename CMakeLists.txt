cmake_minimum_required(VERSION 3.10)

project(HatchFormats
    LANGUAGES C CXX
)

set(CMAKE_C_STANDARD 23)
set(CMAKE_CPP_STANDARD 20)

set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS 1) #For IDEs

option(COMPILE_DEMOS "Compile demos for libHatchFormats" TRUE)
option(LIBHFMTS_DEBUG "Compile libHatchFormats with debug outputs" TRUE)
option(LIBHFMTS_VERBOSE "Compile libHatchFormats with verbose information outputs" TRUE)

set(LHF_INCLUDES
    "include/hatch_formats/anim.h"
    "include/hatch_formats/archive.h"
    "include/hatch_formats/bytecode.h"
    "include/hatch_formats/hashes.h"
    "include/hatch_formats/scene.h"
)

set(LHF_SOURCES
    "src/anim.c"
    "src/archive.c"
    "src/bytecode.c"
    "src/hashes.c"
    "src/scene.c"
    "src/utils.c"
)

add_library(HatchFormats ${LHF_SOURCES})

target_include_directories(HatchFormats PUBLIC "include/")

if(COMPILE_DEMOS)
    add_executable(HatchExtractor "demos/extractor.cpp")
    target_link_libraries(HatchExtractor HatchFormats)
    add_executable(RSDKv4ToHSCN "demos/rsdkv4_to_hscn.c")
    target_link_libraries(RSDKv4ToHSCN HatchFormats)
    add_executable(RSDKv5ToHSCN "demos/rsdkv5_to_hscn.c")
    target_link_libraries(RSDKv5ToHSCN HatchFormats)
endif()
