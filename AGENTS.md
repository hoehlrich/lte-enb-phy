# lte-enb-phy

A tower-side (eNodeB) LTE PHY slice in C++20, verified against MATLAB LTE Toolbox.

## Build and test

```sh
cmake --workflow --preset debug     # ASan, UBSan and bounds checks
cmake --workflow --preset release   # optimized, for sweeps
```

Warnings are errors. CI runs both presets with GCC and Clang.

## Layout

| Path | Contents |
| --- | --- |
| `src/lte/` | The PHY library, `ltephy` |
| `sim/lte/sim/` | Test-bench channels, links and BER measurement, `ltesim` |
| `apps/` | Executables such as `ber_sweep` |
| `tests/` | GoogleTest, in the same module folders as the code |
| `matlab/` | `gen_<block>.m` golden-vector scripts and plots |
| `vectors/` | Golden vectors, by module |

`ltesim` links `ltephy`, never the other way around: the receiver must not see what the channel did.

`build/`, `results/` and `resources/` are git-ignored.

## Fixed configuration

3GPP Release 10: 36.211 v10.7.0, 36.212 v10.9.0, 36.213 v10.13.0. 1.4 MHz (6 resource blocks, 128-point FFT, 1.92 MS/s), FDD, normal cyclic prefix, single antenna, QPSK and 16QAM.

- The resource grid is always 72 × 14 per subframe.
- SNR is per resource element (Es/N0 after the receiver's FFT), not per time-domain sample.

## Code

- Format with `.clang-format`: Google style, 4-space indents, 100 columns, `Type *name`.
- PHY code is in namespace `lte`, simulation code in `lte::sim`.
- A block is a free function that takes `std::span`s, writes into the caller's buffer and doesn't allocate. Use a class only when there is state to keep, such as an FFT plan.
- Bits are `std::uint8_t`, one per byte, 0 or 1. Complex samples are `lte::cf32`.
- Check preconditions with `LTE_EXPECTS`. It stays on in release builds and aborts. Never return a contract violation as an error.
- In new headers, cite the spec section and list the preconditions.

## Tests

Add each test in `tests/CMakeLists.txt` with `lte_add_test`. A block's tests cover:

1. **Golden vectors** from LTE Toolbox. Bits use `golden::exact`; complex samples use `golden::near` at 1e-5.
2. **Properties**, such as round trips, bounds and all-zeros input.
3. **Contract death tests** for each precondition.

Fill output buffers of bits with `0xAA` first, so a bit that is never written shows up.

## Golden vectors

- Each array is a `.bin` and `.json` pair written by `vec.write`: little-endian, column-major, type `u8`, `i32`, `f32` or `cf32`.
- Names carry their parameters, such as `coding/segment_b6145_r0`.
- Tests read their parameters from the `.json` or check against it, so the two can't drift apart.
- Scripts that use random data start with `rng(1)`.
- Don't edit vectors by hand. Change the script and run it again.
