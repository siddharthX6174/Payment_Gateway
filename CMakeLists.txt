cmake_minimum_required(VERSION 3.12)
project(PaymentGateway CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# ============================================================================
# SOURCE FILES
# ============================================================================

set(PAYMENT_SOURCES
    src/card.cpp
    src/transaction.cpp
    src/fraud_detector.cpp
    src/processor.cpp
    src/gateway.cpp
)

set(PAYMENT_HEADERS
    include/payment/types.hpp
    include/payment/card.hpp
    include/payment/transaction.hpp
    include/payment/fraud_detector.hpp
    include/payment/processor.hpp
    include/payment/gateway.hpp
)

# ============================================================================
# LIBRARY
# ============================================================================

add_library(payment_gateway STATIC
    ${PAYMENT_SOURCES}
    ${PAYMENT_HEADERS}
)

target_include_directories(payment_gateway PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# ============================================================================
# TESTING
# ============================================================================

enable_testing()

# Google Test framework
find_package(GTest QUIET)

if(GTEST_FOUND)
    message(STATUS "Found Google Test")
    
    # Test executable
    add_executable(payment_tests
        tests/test_card.cpp
        tests/test_transaction.cpp
        tests/test_fraud_detector.cpp
        tests/test_processor.cpp
        tests/test_gateway.cpp
    )

    target_include_directories(payment_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    target_link_libraries(payment_tests
        payment_gateway
        GTest::gtest
        GTest::gtest_main
    )

    # Add tests to CTest
    gtest_discover_tests(payment_tests WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
else()
    message(WARNING "Google Test not found. Tests will not be built.")
    message(STATUS "To install GTest: sudo apt-get install libgtest-dev (Linux)")
endif()

# ============================================================================
# DEMO/EXAMPLE
# ============================================================================

add_executable(payment_demo
    examples/main.cpp
)

target_include_directories(payment_demo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(payment_demo
    payment_gateway
)

# ============================================================================
# COMPILER FLAGS
# ============================================================================

if(MSVC)
    target_compile_options(payment_gateway PRIVATE /W4)
    target_compile_options(payment_gateway PRIVATE /permissive-)
    target_compile_options(payment_demo PRIVATE /W4)
else()
    target_compile_options(payment_gateway PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(payment_demo PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ============================================================================
# SUMMARY
# ============================================================================

message(STATUS "Build Configuration:")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  Testing: ${GTEST_FOUND}")
