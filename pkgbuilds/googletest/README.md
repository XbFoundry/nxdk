# GoogleTest package

This recipe builds GoogleTest and GoogleMock as static libraries for the
original Xbox. It installs headers and pkg-config metadata for `gtest`,
`gtest_main`, `gmock`, and `gmock_main`.

See the [xemu guest smoke test](../../tests/googletest/README.md) for
instructions on using the installed package.

## TODO

- [ ] Update the SDK's libc++ fork to enable `std::cout`, then remove the
  `std::cout`-to-`std::cerr` redirects from
  [`0001-nxdk-platform.patch`](0001-nxdk-platform.patch). Remove the full patch
  once GoogleTest builds and passes the xemu smoke test without the remaining
  Xbox platform compatibility changes.
