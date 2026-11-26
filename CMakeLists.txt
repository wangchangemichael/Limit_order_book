cmake_minimum_required(VERSION 3.21)

project(llme LANGUAGES CXX)


option(LLME_ENABLE_ASAN_UBSAN "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(LLME_ENABLE_TSAN "Enable ThreadSanitizer" OFF)

add_library(llme_build_options INTERFACE)

target_compile_features(llme_build_options INTERFACE cxx_std_20)
target_compile_options(llme_build_options INTERFACE 
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
)

if (LLME_ENABLE_ASAN_UBSAN)
    target_compile_options(llme_build_options INTERFACE 
        -fsanitize=address,undefined
        -fno-omit-frame-pointer 
    )

    target_link_options(llme_build_options INTERFACE 
        -fsanitize=address,undefined 
    )
endif()

if (LLME_ENABLE_TSAN)
    target_compile_options(llme_build_options INTERFACE
        -fsanitize=thread
        -fno-omit-frame-pointer
    ) 

    target_link_options(llme_build_options INTERFACE
        -fsanitize=thread
    )  
endif()

if (LLME_ENABLE_ASAN_UBSAN AND LLME_ENABLE_TSAN)
    message(FATAL_ERROR "ASan/UBSan and TSan must use separate builds")
endif()

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)

FetchContent_MakeAvailable(googletest)

add_library(llme_core STATIC)
target_sources(llme_core PRIVATE
    src/order_id.cpp
    src/price.cpp
    src/quantity.cpp
    src/order.cpp
    src/price_level.cpp
    src/order_command.cpp
    src/command_processing.cpp
    src/order_book.cpp
)
target_include_directories(llme_core PUBLIC include)
target_link_libraries(llme_core PRIVATE llme_build_options)

add_executable(llme_demo src/main.cpp)
target_link_libraries(llme_demo PRIVATE llme_build_options)
target_link_libraries(llme_demo PRIVATE llme_core)





enable_testing()
add_executable(llme_tests tests/smoke_test.cpp)

target_link_libraries(llme_tests PRIVATE llme_build_options)
target_link_libraries(llme_tests PRIVATE llme_core)

target_link_libraries(llme_tests PRIVATE GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(llme_tests)

