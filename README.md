nxdk - *the new open source xdk*
================================
nxdk is a software development kit for the original Xbox. nxdk is a revitalization of [OpenXDK](https://web.archive.org/web/20170624051336/http://openxdk.sourceforge.net:80/).
It is maintained by the [XboxDev](https://github.com/XboxDev/XboxDev) community.

Notable features:
- Portable toolchain that works on modern versions of Windows, macOS and Linux.
- No complicated cross-compiling or big library dependencies! Builds with `make` and just needs standard tools and llvm.
- Modern C / C++ standards and compiler features.
- Supports popular APIs like Windows API and BSD sockets.
- SDL2 support for input, audio and 2D graphics.
- Custom API for 3D graphics using NVIDIA-designed shader-languages (with additional Xbox extensions).
- Open-Source drivers which can be modified to get the most out of the hardware.
- Modifiable startup code, for as much system control as necessary.
- Supported by an active community that can help with problems and responds to bug reports.

Build Status
------
![CI Status for "Build Samples"](https://github.com/XboxDev/nxdk/actions/workflows/build_samples.yml/badge.svg)

Status
------
While nxdk still is in early stages of development, it can already be used in many projects.
Take a look at the [list of projects](https://github.com/XboxDev/nxdk/wiki/Projects-using-nxdk) that are build on top of nxdk. Additionally, the [provided samples](https://github.com/XboxDev/nxdk/tree/master/samples) show how to use common features.

Getting Started
---------------
### Prerequisites
You will need the following tools:
- GNU make
- [clang](http://clang.llvm.org/)
- [GNU bison](https://www.gnu.org/software/bison/) and [flex](http://flex.sourceforge.net/)
- [lld](http://lld.llvm.org/)
- [Git](http://git-scm.com/)
- [CMake](https://cmake.org/)

OS-specific instructions for installing these prerequisites can be found in the [Wiki](https://github.com/XboxDev/nxdk/wiki/Install-the-Prerequisites)

### Download nxdk
    git clone --recursive https://github.com/XbFoundry/nxdk.git

### Build Samples
Samples are easily built by running the activation script `bin/activate`, which will spawn a shell that is fully set up to start using nxdk, and then running the Makefile in one of the sample directories. Details can be found in the [Wiki](https://github.com/XboxDev/nxdk/wiki/Build-a-Sample). nxdk also supports automatic [creation of ISO files](https://github.com/XboxDev/nxdk/wiki/Create-an-XISO).

Next Steps
----------
Copy one of the sample directories to get started. You can copy it anywhere you like. Run nxdk's activation script `bin/activate`, then, in the directory of your program, you can simply run `make`.

Pacman Packages
---------------
The package workflow uses [LizardByte's Pacman Repo Builder](https://github.com/LizardByte/pacman-repo-builder)
to build recipes from `pkgbuilds/<package>/PKGBUILD` against this SDK checkout.
Recipes declare the console architecture with `arch=('xbox')` and stage files
under `$pkgdir$XBOX_PREFIX`. The original Xbox package prefix is `/opt/xbfoundry/xbox`.

### Build a local repository

On Arch Linux, install the SDK build prerequisites and put
`build-pacman-repo` on `PATH`. Initialize the SDK submodules and build as an
unprivileged user.

```sh
git submodule update --init --recursive
bash scripts/build-repo.sh xbox "$PWD/.work/repository"
```

Pass a previous repository directory for the same console as the third
argument to reuse unchanged packages. Use a checkout of the SDK commit you
want the packages to target.

### Publish and install

Each console has its own Pacman index and GitHub release tag named
`<arch>-packages`. Successful default-branch builds with package changes
publish `xbox.db` and its packages to `xbox-packages`. Publication uses the
`GH_BOT_TOKEN` secret. Releases are unsigned by default. To enable signing,
set the `PACMAN_SIGNING_PRIVATE_KEY` secret and the
`PACMAN_SIGNING_FINGERPRINT` variable. Set the
`PACMAN_SIGNING_PASSPHRASE` secret if the key requires a passphrase.

When the SDK source or a submodule pin changes, run the package workflow
manually to rebuild and publish the entire repository. Bump the affected
recipes' `pkgrel` when installed copies should upgrade to the rebuild.

For the unsigned release, save the following as `.work/xbox.conf`.

```ini
[options]
Architecture = xbox
SigLevel = Never

[xbox]
Server = https://github.com/XbFoundry/nxdk/releases/download/xbox-packages
```

Use the wrapper to install a package in a dedicated root.

```sh
bash scripts/nxdk-pacman.sh "$PWD/.work/packages" "$PWD/.work/xbox.conf" -Syu PACKAGE_NAME
```

### Run guest tests

Build the local xemu image with `docker buildx bake --load nxdk`.
See the [GoogleTest guest smoke test](tests/googletest/README.md) for instructions
on building the guest ISO, running it locally, and finding the CI reports.

Credits
-------
- [OpenXDK](https://web.archive.org/web/20170624051336/http://openxdk.sourceforge.net:80/) is the inspiration for nxdk, and large parts of it have been reused. (License: MIT)
- Large parts of [pbkit](https://web.archive.org/web/20141024145308/http://forums.xbox-scene.com/index.php?/topic/573524-pbkit/), by openxdkman, are included, with modifications. (License: MIT)
- A network stack is included based on [lwIP](http://savannah.nongnu.org/projects/lwip/) (License: Modified BSD)
- A libc is included based on [PDCLib](https://github.com/DevSolar/pdclib) (License: CC0)
- Large parts of the runtime library are derived from LLVM's [compiler-rt](https://compiler-rt.llvm.org/) library (License: MIT)
- vp20compiler is based on nvvertparse.c from [Mesa](http://www.mesa3d.org/) (License: MIT)
- fp20compiler is based on nvparse from the [NVIDIA SDK 9.52](https://www.nvidia.com/object/sdk-9.html).
- The [NVIDIA Cg compiler](https://developer.nvidia.com/cg-toolkit) is bundled.
- extract-xiso developed by in et al. (License: BSD)

Code Overview
-------------
* `lib/hal` - Barebones Hardware Abstraction Layer for the Xbox, from OpenXDK.
* `lib/net` - Network stack for the Xbox based on lwIP.
* `lib/pdclib` - Xbox port of PDCLib, a CC0-licensed C standard library.
* `lib/pbkit` - A low level library for interfacing with the Xbox GPU.
* `lib/sdl` - Xbox ports of SDL2 and SDL_ttf.
* `lib/usb` - USB support from OpenXDK. Hacked together parts of an old Linux OHCI stack.
* `lib/winapi` - Xbox specific implementations of common useful WinAPI-functions.
* `lib/xboxkrnl` - Header and import library for interfacing with the Xbox kernel.
* `lib/xboxrt` - Miscellaneous functionality for debugging etc.
* `tools/cxbe` - Simple converter for PE executables to the Xbox executable format, from OpenXDK.
* `tools/fp20compiler` - Translates register combiner descriptions to Xbox pushbuffer commands.
* `tools/vp20compiler` - Translates vertex program assembly to Xbox microcode.
* `tools/extract-xiso` - Generates and extracts ISO images compatible with the Xbox (and XQEMU).
* `samples/` - Sample applications to get started.
