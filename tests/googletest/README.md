# GoogleTest guest smoke test

Install the `googletest` package in an isolated SDK root as described in the
[repository README](../../README.md). Run these commands from the repository
root with `sdk_root` set to the absolute path of that package root.

```bash
export NXDK_DIR="$PWD"
export PATH="$NXDK_DIR/bin:$PATH"
export PKG_CONFIG_PATH=
export XBOX_PACKAGE_PREFIX="$sdk_root/opt/xbfoundry/xbox"
export PKG_CONFIG_LIBDIR="$XBOX_PACKAGE_PREFIX/lib/pkgconfig"
pkg-config --exists gmock
mkdir -p .work/googletest
cp tests/googletest/{Makefile,main.cpp,console-serial.c} .work/googletest/
make -C .work/googletest
```

Run the generated ISO with your xemu BIOS and disk image. The runner
streams the GoogleTest console through xemu and saves the serial log and JUnit
XML to the output directory.

```bash
python tests/run-xemu-tests.py \
    --iso .work/googletest/googletest.iso \
    --bios "$XBOX_BIOS" \
    --disk "$XBOX_DISK" \
    --output .work/googletest/results
```

Pass `--boot-rom "$MCPX_BOOT_ROM"` for firmware that requires a separate
MCPX boot ROM.

## Run the guest in GitHub Actions

CI builds the latest published [OXOS](https://github.com/kooscode/oxos) release
with serial logging and uses the [xemu dashboard disk](https://github.com/xemu-project/xemu-dashboard).

The guest job runs the GoogleTest smoke test alongside any package tests under
`tests/<package>/`. Each package supplies `smoke.cpp` and a `guest.mk` that adds
its Xbox pkg-config modules to `PACKAGE_MODULES`. The job streams colored GoogleTest
output and uploads the build log, emulator logs, and JUnit report as
`xemu-package-results`.
A guest test failure blocks package publication for that run.
