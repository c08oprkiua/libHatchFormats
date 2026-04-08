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

set(LHF_C_INCLUDES
    "include/hatch_formats/anim.h"
    "include/hatch_formats/archive.h"
    "include/hatch_formats/bytecode.h"
    "include/hatch_formats/hashes.h"
    "include/hatch_formats/scene.h"
)

set(LHF_C_SOURCES
    "src/anim.c"
    "src/archive.c"
    "src/bytecode.c"
    "src/hashes.c"
    "src/scene.c"
    "src/utils.c"
)

set(LHF_CXX_SOURCES
    "src/archive.cpp"
)

add_library(HatchFormats ${LHF_C_SOURCES} ${LHF_CXX_SOURCES})

#TODO: other-than-GCC options
target_link_options(HatchFormats PRIVATE "-nostdlib++")
target_compile_options(HatchFormats PRIVATE "-fno-unwind-tables" "-fno-rtti")

if(${CMAKE_BUILD_TYPE} STREQUAL "Debug")
    target_compile_definitions(HatchFormats PRIVATE "LIBHFMTS_DEBUG" "LIBHFMTS_VERBOSE" "LIBHFMTS_ERROR")
    target_link_options(HatchFormats PRIVATE "-fsanitize=address" "-static-asan")
    target_compile_options(HatchFormats PRIVATE "-fsanitize=address")
    target_link_libraries(HatchFormats PRIVATE asan)
endif()

find_package(ZLIB)
if(${ZLIB_FOUND})
    target_link_libraries(HatchFormats PRIVATE ZLIB::ZLIB)
    target_compile_definitions(HatchFormats PRIVATE "LIBHFMTS_HAS_ZLIB")
else()
    message(WARNING "Zlib not found, some features of libHatchFormats will be disabled")
endif()


target_include_directories(HatchFormats PUBLIC "include/")

install(TARGETS HatchFormats DESTINATION "lib")
install(FILES ${LHF_C_INCLUDES} DESTINATION "include/hatch_formats/")

if(COMPILE_DEMOS)
    add_executable(HatchExtractor "demos/extractor.cpp")
    target_link_libraries(HatchExtractor HatchFormats)
    add_executable(RSDKv4ToHSCN "demos/rsdkv4_to_hscn.c")
    target_link_libraries(RSDKv4ToHSCN HatchFormats)
    add_executable(RSDKv5ToHSCN "demos/rsdkv5_to_hscn.c")
    target_link_libraries(RSDKv5ToHSCN HatchFormats)
endif()
