cmake_minimum_required(VERSION 3.22.1)

project(APK2PSP)

add_library(
    apk2psp
    SHARED
    ../../../../../native/apk_reader.cpp
    ../../../../../native/pbp_writer.cpp
)

target_compile_features(apk2psp PRIVATE cxx_std_17)

find_library(
    log-lib
    log
)

find_library(
    z-lib
    z
)

target_link_libraries(
    apk2psp
    ${log-lib}
    ${z-lib}
)
