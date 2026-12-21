cmake_minimum_required(VERSION 3.24)
project(SuikLogger VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_CONFIGURATION_TYPES "Debug;Release" CACHE STRING "" FORCE)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    set(SUIK_LOG_DEFAULT OFF)
else()
    set(SUIK_LOG_DEFAULT ON)
endif()
option(SUIK_LOG_ENABLED "Enable game logic logger and tracing" ${SUIK_LOG_DEFAULT})

find_package(Boost REQUIRED)
find_package(GTest REQUIRED)

add_library(Suik SHARED
    src/Logger.cpp
)

target_include_directories(Suik
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(Suik
    PRIVATE SUIK_EXPORTS
    PUBLIC $<$<BOOL:${SUIK_LOG_ENABLED}>:SUIK_LOG_ENABLED>
)

if(MSVC)
    target_compile_options(Suik PRIVATE /W4 /permissive- /utf-8 /Zc:__cplusplus /WX)
else()
    target_compile_options(Suik PRIVATE -Wall -Wextra -Wpedantic -Werror -fvisibility=hidden)
endif()

target_link_libraries(Suik PRIVATE boost::boost)

enable_testing()
add_executable(SuikTests tests/test_logger.cpp
    tests/test_containers.cpp)
target_link_libraries(SuikTests PRIVATE Suik GTest::gtest_main boost::boost)

if(WIN32)
    add_custom_command(TARGET SuikTests POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:Suik>
        $<TARGET_FILE_DIR:SuikTests>
    )
endif()

add_test(NAME SuikUnitTests COMMAND SuikTests)

add_executable(SuikGameDemo examples/game_demo.cpp)
target_link_libraries(SuikGameDemo PRIVATE Suik)

if(WIN32)
    add_custom_command(TARGET SuikGameDemo POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:Suik>
        $<TARGET_FILE_DIR:SuikGameDemo>
    )
endif()

