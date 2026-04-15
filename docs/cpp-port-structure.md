# C++ Port Structure and Boundaries

## Goal

Keep the C++ implementation independent and production-ready while retaining
the Python library's high-level behavior.

## Ownership

- C++ production code:
  - `include/`
  - `src/`
  - `examples/`
  - `tests/`

## Rules

1. C++ code must not import, execute, or depend on Python modules at build or runtime.
2. Linux I2C access must stay behind the hardware abstraction in `scd4x/hardware.hpp`.
