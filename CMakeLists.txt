cmake_minimum_required(VERSION 3.16)
project(scd4x_cpp VERSION 0.1.0 LANGUAGES CXX)

option(SCD4X_ENABLE_LINUX_I2C "Enable the Linux i2c-dev backend" ON)
option(SCD4X_REQUIRE_LINUX_I2C "Fail configure if the Linux i2c-dev backend is requested but unavailable" OFF)
option(SCD4X_BUILD_EXAMPLES "Build example programs" ON)
option(SCD4X_BUILD_TESTS "Build test programs" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

add_library(scd4x
    src/scd4x.cpp
    src/hardware.cpp
)
add_library(scd4x::scd4x ALIAS scd4x)

target_include_directories(scd4x
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(scd4x PUBLIC cxx_std_20)

if(SCD4X_ENABLE_LINUX_I2C)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        target_compile_definitions(scd4x PUBLIC SCD4X_ENABLE_LINUX_I2C)
        message(STATUS "Linux i2c-dev backend enabled")
    else()
        if(SCD4X_REQUIRE_LINUX_I2C)
            message(FATAL_ERROR "SCD4X_REQUIRE_LINUX_I2C is ON, but the target system is not Linux.")
        else()
            message(WARNING "Linux i2c-dev backend disabled because the target system is not Linux")
        endif()
    endif()
endif()

if(SCD4X_BUILD_EXAMPLES)
    add_executable(scd4x_basic examples/basic.cpp)
    target_link_libraries(scd4x_basic PRIVATE scd4x)

    add_executable(scd4x_serial_self_test examples/serial_self_test.cpp)
    target_link_libraries(scd4x_serial_self_test PRIVATE scd4x)

    add_executable(scd4x_configure examples/configure.cpp)
    target_link_libraries(scd4x_configure PRIVATE scd4x)
endif()

if(SCD4X_BUILD_TESTS)
    include(CTest)
    enable_testing()

    add_executable(scd4x_tests tests/test_main.cpp)
    target_link_libraries(scd4x_tests PRIVATE scd4x)
    add_test(NAME scd4x_tests COMMAND scd4x_tests)
endif()

include(GNUInstallDirs)

install(TARGETS scd4x
    EXPORT scd4xTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

if(SCD4X_BUILD_EXAMPLES)
    install(TARGETS
        scd4x_basic
        scd4x_serial_self_test
        scd4x_configure
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()
