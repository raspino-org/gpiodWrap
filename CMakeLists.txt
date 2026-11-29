cmake_minimum_required(VERSION 3.25)

project(gpiodWrap VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -march=native -Wno-psabi -pthread")


find_library(GPIOD_LIBRARY gpiod)

if(NOT GPIOD_LIBRARY)
    message(FATAL_ERROR "libgpiod v2 not found! Please install it with:\n sudo apt install libgpiod-dev")
else()

    set(GPIODWRAP "${PROJECT_SOURCE_DIR}")
    set(GPIODWRAP_BIN "${GPIODWRAP}/bin")

    option(GPIODWRAP_DISABLE_SIGNALS "Disable built-in signal handling and watchdog thread" OFF)

    add_library(gpiodWrap INTERFACE)

    target_sources(gpiodWrap
        INTERFACE
        FILE_SET HEADERS
        TYPE HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
        FILES gpiodWrap.hpp
    )

    target_link_libraries(gpiodWrap INTERFACE ${GPIOD_LIBRARY})

    if(GPIODWRAP_DISABLE_SIGNALS)
        message(STATUS "gpiodWrap V2: SIGNAL-HANDLING DISABLED")
        target_compile_definitions(gpiodWrap INTERFACE NO_SIGNAL_HANDLING)
    else()
        message(STATUS "gpiodWrap V2: SIGNAL-HANDLING ENABLED")
    endif()

    #add_subdirectory(tests)
    add_subdirectory(examples)

endif()
