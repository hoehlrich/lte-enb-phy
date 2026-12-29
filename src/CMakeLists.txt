add_library(ltephy STATIC
    lte/common/fft.cpp
    lte/mod/qpsk.cpp
    lte/mod/qam16.cpp
    lte/ofdm/ofdm_modulator.cpp
    lte/ofdm/ofdm_demodulator.cpp
    lte/coding/crc.cpp
    lte/coding/segment.cpp
    lte/coding/turbo_encode.cpp
    lte/coding/rate_match.cpp
    lte/seq/gold.cpp
    lte/ul/scrambling.cpp
)

target_include_directories(ltephy PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ltephy PUBLIC PkgConfig::FFTW3F)
lte_enable_warnings(ltephy)
