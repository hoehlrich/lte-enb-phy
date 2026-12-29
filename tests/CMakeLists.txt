include(FetchContent)
FetchContent_Declare(googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.18.0
  GIT_SHALLOW    TRUE
  SYSTEM         # GoogleTest headers don't trip our warnings
)
FetchContent_Declare(json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG        v3.12.0
  GIT_SHALLOW    TRUE
  SYSTEM
)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK   OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest json)

include(GoogleTest)

# Golden-vector loader: test-only
add_library(golden STATIC golden/golden.cpp golden/compare.cpp)
target_include_directories(golden PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(golden PUBLIC ltephy nlohmann_json::nlohmann_json GTest::gtest)
target_compile_definitions(golden PRIVATE LTE_VECTOR_DIR="${PROJECT_SOURCE_DIR}/vectors")
lte_enable_warnings(golden)

# lte_add_test(<name> <sources...>): one test executable, linked to the library.
function(lte_add_test name)
  add_executable(${name} ${ARGN})
  target_link_libraries(${name} PRIVATE ltephy golden GTest::gtest_main)
  lte_enable_warnings(${name})
  # PRE_TEST: list tests when ctest runs, not at build time. Required once we
  # cross-compile for the ARM board, where the build host can't run the binary.
  gtest_discover_tests(${name} DISCOVERY_MODE PRE_TEST)
endfunction()

lte_add_test(smoke_test smoke_test.cpp)
lte_add_test(golden_test golden/golden_test.cpp)
lte_add_test(compare_test golden/compare_test.cpp)
lte_add_test(qpsk_map_test mod/qpsk_map_test.cpp)
lte_add_test(qam16_map_test mod/qam16_map_test.cpp)
lte_add_test(resource_grid_test common/resource_grid_test.cpp)
lte_add_test(ofdm_modulator_test ofdm/ofdm_modulator_test.cpp)
lte_add_test(db_test common/db_test.cpp)
lte_add_test(ofdm_demodulator_test ofdm/ofdm_demodulator_test.cpp)
lte_add_test(qpsk_demap_test mod/qpsk_demap_test.cpp)
lte_add_test(crc_test coding/crc_test.cpp)
lte_add_test(segment_plan_test coding/segment_plan_test.cpp)
lte_add_test(segment_test coding/segment_test.cpp)
lte_add_test(turbo_encode_test coding/turbo_encode_test.cpp)
lte_add_test(rate_match_test coding/rate_match_test.cpp)
lte_add_test(gold_test seq/gold_test.cpp)
lte_add_test(scrambling_test ul/scrambling_test.cpp)

lte_add_test(awgn_test sim/awgn_test.cpp)
lte_add_test(measure_ber_test sim/measure_ber_test.cpp)
lte_add_test(carrier_frequency_offset_test sim/carrier_frequency_offset_test.cpp)
lte_add_test(integer_delay_test sim/integer_delay_test.cpp)

target_link_libraries(awgn_test PRIVATE ltesim)
target_link_libraries(measure_ber_test PRIVATE ltesim)
target_link_libraries(carrier_frequency_offset_test PRIVATE ltesim)
target_link_libraries(integer_delay_test PRIVATE ltesim)
