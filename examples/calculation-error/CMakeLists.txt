cmake_minimum_required(VERSION 3.20)
if(POLICY CMP0141)
    cmake_policy(SET CMP0141 NEW)
endif()
if(NOT DEFINED CMAKE_MSVC_DEBUG_INFORMATION_FORMAT)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "Embedded" CACHE STRING "")
endif()
project(billing_example LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(billing_lib STATIC src/billing.cpp)
target_include_directories(billing_lib PUBLIC include)

add_executable(billing_tests tests/billing_test.cpp)
target_link_libraries(billing_tests PRIVATE billing_lib)

enable_testing()
add_test(NAME BillingTest.TaxRate COMMAND billing_tests tax)
add_test(NAME BillingTest.DiscountRounding COMMAND billing_tests discount)
