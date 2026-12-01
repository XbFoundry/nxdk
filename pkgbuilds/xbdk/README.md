# XBDK SDK

## Build a CMake project

Install the SDK and any Xbox libraries required by your project into the same
Pacman root. Follow the [installer instructions](../../README.md#install-and-use-the-sdk)
to set up the package repository and host build tools.

Use CMake 3.24 or newer. For example, from an activated Bash shell:

```sh
cmake -S . -B cmake-build-xbox -G 'Unix Makefiles' \
  --toolchain "$XBOX_PACKAGE_PREFIX/share/xbdk/cmake/toolchain.cmake"
cmake --build cmake-build-xbox
```

An IDE or CMake preset can point to the same toolchain with an absolute path
to the installed file. On Windows, use a Windows path in the IDE. The
toolchain looks for MSYS2 in the active shell and at `C:/msys64`. Set
`XBDK_MSYS2_ROOT` in the CMake cache for a different installation.

The toolchain prepares and builds the SDK runtime in a writable workspace
under the build directory. Set `XBDK_BUILD_ROOT` to a short absolute path
outside the package prefix if the default workspace path is too long or
contains spaces. Keep the host build and Xbox cross-build in separate CMake
build directories.

`nxdk-cmake` selects the installed toolchain automatically when
`XBOX_PACKAGE_PREFIX` is set. The [setup action](../../README.md#set-up-github-actions)
also exports this prefix.

### Link SDK and Xbox package libraries

Use CMake package discovery for the SDK targets in your Xbox build:

~~~cmake
find_package(XBDK CONFIG REQUIRED)
add_executable(game main.cpp)
target_link_libraries(game PRIVATE XBDK::Runtime XBDK::Pbkit)

# Install zlib in the Xbox Pacman root before configuring.
xbdk_import_pkgconfig(Game::Zlib zlib)
target_link_libraries(game PRIVATE Game::Zlib)
~~~

- **XBDK::Runtime** tracks the SDK runtime archives added by the toolchain.
- **XBDK::Pbkit** links the Xbox GPU library.
- **XBDK::WinMM** links the Windows multimedia compatibility functions.
- **XBDK::AutomountD** mounts the D drive at startup.

Pass multiple module names to the import function when a target uses
several libraries. The function uses the Xbox pkg-config search path and
adds static archives as link dependencies.
