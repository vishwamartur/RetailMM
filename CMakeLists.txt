cmake_minimum_required(VERSION 3.20)
project(RetailMM VERSION 0.1.0 LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(json URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz)
FetchContent_MakeAvailable(json)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(retailmm_core
    src/risk_manager.cpp
    src/quote_engine.cpp
    src/order_book.cpp
    src/delta_book_decoder.cpp
    src/delta_checksum.cpp
    src/delta_raw_order_book.cpp
    src/delta_book_pipeline.cpp
)
target_include_directories(retailmm_core PUBLIC include)
target_link_libraries(retailmm_core PUBLIC nlohmann_json::nlohmann_json)
if(MSVC)
    target_compile_options(retailmm_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(retailmm_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(retailmm src/main.cpp)
target_link_libraries(retailmm PRIVATE retailmm_core)

enable_testing()
add_executable(retailmm_tests tests/risk_manager_tests.cpp)
target_link_libraries(retailmm_tests PRIVATE retailmm_core)
add_test(NAME retailmm_tests COMMAND retailmm_tests)

add_executable(retailmm_quote_tests tests/quote_engine_tests.cpp)
target_link_libraries(retailmm_quote_tests PRIVATE retailmm_core)
add_test(NAME retailmm_quote_tests COMMAND retailmm_quote_tests)

add_executable(retailmm_order_book_tests tests/order_book_tests.cpp)
target_link_libraries(retailmm_order_book_tests PRIVATE retailmm_core)
add_test(NAME retailmm_order_book_tests COMMAND retailmm_order_book_tests)

add_executable(retailmm_delta_decoder_tests tests/delta_book_decoder_tests.cpp)
target_link_libraries(retailmm_delta_decoder_tests PRIVATE retailmm_core)
add_test(NAME retailmm_delta_decoder_tests COMMAND retailmm_delta_decoder_tests)

add_executable(retailmm_delta_checksum_tests tests/delta_checksum_tests.cpp)
target_link_libraries(retailmm_delta_checksum_tests PRIVATE retailmm_core)
add_test(NAME retailmm_delta_checksum_tests COMMAND retailmm_delta_checksum_tests)

add_executable(retailmm_delta_raw_book_tests tests/delta_raw_order_book_tests.cpp)
target_link_libraries(retailmm_delta_raw_book_tests PRIVATE retailmm_core)
add_test(NAME retailmm_delta_raw_book_tests COMMAND retailmm_delta_raw_book_tests)

add_executable(retailmm_delta_pipeline_tests tests/delta_book_pipeline_tests.cpp)
target_link_libraries(retailmm_delta_pipeline_tests PRIVATE retailmm_core)
add_test(NAME retailmm_delta_pipeline_tests COMMAND retailmm_delta_pipeline_tests)
