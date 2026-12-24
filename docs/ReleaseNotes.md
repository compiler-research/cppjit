# cppjit 0.1.0b1 Release Notes

This document contains the release notes for cppjit 0.1.0b1, an
automatic Python-C++ interoperability layer and bindings generator
built on CppInterOp and the LLVM compiler infrastructure. If you are
reading this file from a git checkout, it describes the *next* release,
not the current one. The notes of previously released versions are
archived on the
[releases page](https://github.com/compiler-research/cppjit/releases).

This release supports Python 3.12-3.14 and LLVM 21-22.

## Highlights

- ...

## New features

- An ordered comparison that is not a call of an operator function is
  compiled for the operand types, as a built-in one after a conversion or one
  that C++20 rewrites through `<=>`, such as `v.begin() < v.end()` for a
  `std::vector`.

## Deprecated features

- ...

## Backwards incompatible changes

- Wheels for Intel (x86_64) macOS are no longer built. Homebrew has dropped
  the platform and no longer ships prebuilt packages for it. Intel Macs
  install from the sdist.
- An operator is selected for the C++ types of its operands, as in C++. A
  Python `float` operand is a `double`, so an operator template that deduces
  `float` from it no longer applies. For example,
  `std::complex<float>(1, 2) * 2.0` raises `NotImplementedError`, while
  `std::complex<double>(1, 2) * 2.0` now works. An operator is found for a
  Python value as the left operand, as `int operator*(int, const X&)` for
  `3 * X()`. If its parameter does not take the value, as for `1.5 * X()`, it
  raises `TypeError` or `ValueError`, as a call does, instead of
  `NotImplementedError`. As before, a class keeps the operator first selected
  for a symbol, also for operands of other types: after
  `seconds(1) < seconds(2)`, `seconds(1) < milliseconds(5)` raises
  `TypeError`.

## Other changes

- `import cppjit` raises a `RuntimeError` when the C++ standard headers do
  not parse, for example on a host without a C++ toolchain.
- Passing a non-contiguous numpy array where a pointer is expected raises a
  `TypeError` instead of possibly crashing.

## Contributors

Special thanks to everyone who contributed to this release:

- ...

<!-- Contributors since the previous release, with commit counts, in
alphabetical order:
 git log --pretty='%an' v0.1.0a1..HEAD | sort | uniq -c
-->
