cmake_minimum_required(VERSION 3.10)

project(HatchFormats
    LANGUAGES C CXX
)

set(CMAKE_C_STANDARD 23)
set(CMAKE_CXX_STANDARD 20)

set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS 1) #For IDEs

option(COMPILE_DEMOS "Compile demos for libHatchFormats" 1)
option(LIBHFMTS_DEBUG "Compile libHatchFormats with debug outputs" 1)
option(LIBHFMTS_VERBOSE "Compile libHatchFormats with verbose information outputs" 1)
option(LIBHFMTS_ASAN "Compile libHatchFormats with aSan, for debugging" 0)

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
    "src/anim.cpp"
    "src/archive.cpp"
    "src/bytecode.cpp"
    "src/model.cpp"
    "src/scene.cpp"
)

add_library(HatchFormats ${LHF_C_SOURCES} ${LHF_CXX_SOURCES})

find_package(ZLIB)

if(${CMAKE_BUILD_TYPE} STREQUAL "Debug")
    set(LIBHFMTS_DEBUG ON)
    set(LIBHFMTS_VERBOSE ON)
    set(LIBHFMTS_ERROR ON)
endif()

#TODO: other-than-GCC options

target_compile_definitions(HatchFormats PRIVATE
    $<IF:$<BOOL:LIBHFMTS_DEBUG>, "LIBHFMTS_DEBUG", " ">
    $<IF:$<BOOL:LIBHFMTS_VERBOSE>, "LIBHFMTS_VERBOSE", " ">
    $<IF:$<BOOL:LIBHFMTS_ERROR>, "LIBHFMTS_ERROR", " ">
    $<IF:$<BOOL:ZLIB_FOUND>, "LIBHFMTS_HAS_ZLIB", " ">
)

target_link_options(HatchFormats PRIVATE
    "-nostdlib++"
    $<IF:$<BOOL:LIBHFMTS_ASAN>, "-fsanitize=address -static-asan", " ">
)

target_compile_options(HatchFormats PRIVATE
    "-fno-unwind-tables"
    $<IF:$<COMPILE_LANGUAGE:CXX>, "-fno-rtti", "">
    $<IF:$<BOOL:LIBHFMTS_ASAN>, "-fsanitize=address", " ">
)

target_link_libraries(HatchFormats PRIVATE
    $<IF:$<BOOL:LIBHFMTS_ASAN>, "asan", " ">
    $<IF:$<BOOL:ZLIB_FOUND>, "ZLIB::ZLIB", " ">
)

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
    add_executable(HatchAseToAnim "demos/aseprite_to_anim.cpp")
    target_link_libraries(HatchAseToAnim asan HatchFormats)
endif()
